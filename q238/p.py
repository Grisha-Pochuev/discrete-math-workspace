import os,sys,json,time,hashlib,hmac,subprocess,base64,gzip,struct,resource
from pathlib import Path
import numpy as np
from scipy.optimize._highspy._core import _Highs, HighsLp, MatrixFormat, HighsVarType, HighsStatus
def load(raw):
 h,n,f,e,b=struct.unpack_from('<4Iq',raw)
 assert h==0x51323336 and 2<n<120000 and 0<f<n and 0<e<190000
 F=np.frombuffer(raw,'<u4',offset=24,count=2*f).reshape(-1,2).astype('i4')
 T=np.frombuffer(raw,dtype=[('a','<u4'),('b','<u4'),('w','<i4'),('t','u1')],offset=24+8*f,count=e)
 off=24+8*f+13*e
 s,=struct.unpack_from('<I',raw,off);assert off+4+4*s==len(raw)
 core=np.frombuffer(raw,'<u4',offset=off+4,count=s).astype('i4')
 u,v,w,t=[T[k].astype('i4') for k in ('a','b','w','t')]
 K=u.astype('i8')*n+v;FK=F[:,0].astype('i8')*n+F[:,1]
 assert (u<v).all() and (u>=0).all() and (v<n).all() and (K[1:]>K[:-1]).all() and not np.intersect1d(FK,K).size and len(np.unique(FK))==f
 assert (F[:,0]<F[:,1]).all() and (F>=0).all() and (F<n).all() and ((t==0)|(t==1)).all()
 need=2-np.bincount(F.ravel(),minlength=n)
 assert (need>=0).all() and int(w[core].sum())==b and np.array_equal(np.bincount(np.r_[u[core],v[core]],minlength=n),need)
 return n,F,u,v,w,t,K,core,b,need
def connected(n,F,u,v,S):
 aa=np.r_[F[:,0],u[S]];bb=np.r_[F[:,1],v[S]]
 P=np.r_[aa,bb];Q=np.r_[bb,aa];j=np.argsort(P,kind='stable')
 assert np.array_equal(P[j],np.repeat(np.arange(n),2))
 A=Q[j].reshape((n,2)).tolist();seen=bytearray(n);out=[]
 for p in range(n):
  if seen[p]:continue
  q=p;old=-1;T=[]
  while not seen[q]:
   seen[q]=1;T.append(q);a,b=A[q];old,q=q,b if a==old else a
  assert q==p;out.append(T)
 return out
def bounds(z,u,n,F,A,side):
 f=2-int(np.count_nonzero(side[F[:,0]]!=side[F[:,1]]))
 if f<=0:return None
 B=np.flatnonzero(side[u]!=side[A]).astype('i4')
 return B,f
def heavy(z,lane,seed,deadline,log,G=None):
 n,F,u,v,w,t,K,core,b,need=z;e=len(w);cut_data=Path(os.environ['Q238_MASKS']) if os.environ.get('Q238_MASKS') else None
 H=_Highs()
 def ok(x):assert x in (HighsStatus.kOk,HighsStatus.kWarning),x
 for o,x in [('output_flag',False),('threads',1),('random_seed',seed),('mip_rel_gap',0.),('mip_abs_gap',0.)]:ok(H.setOptionValue(o,x))
 p=HighsLp();p.num_col_=e;p.num_row_=n;p.col_cost_=w.astype('f8');p.col_lower_=np.zeros(e);p.col_upper_=np.ones(e);p.row_lower_=need.astype('f8');p.row_upper_=need.astype('f8')
 p.integrality_=[HighsVarType.kInteger]*e
 separate=G is not None
 if separate:
  allowed=(G[u]==lane)&(G[v]==lane)
  locked=core[~allowed[core]]
  lo=np.zeros(e);hi=allowed.astype(float);lo[locked]=1;hi[locked]=1
  p.col_lower_=lo;p.col_upper_=hi
 A=p.a_matrix_;A.format_=MatrixFormat.kColwise;A.start_=np.arange(0,2*e+1,2,dtype='i4');A.index_=np.column_stack((u,v)).ravel();A.value_=np.ones(2*e)
 ok(H.passModel(p))
 hist=[];best=(b,core.copy());rings=[];finger=set();keys=set();i=np.arange(e,dtype='i4');tag=np.flatnonzero(t).astype('i4')
 def cut(S):
  if S[0]:S=~S
  if not S.any():return
  ky=np.packbits(S).tobytes()
  if ky in keys:return
  q=bounds(z,u,n,F,v,S)
  if q is None:return
  B,f=q;ok(H.addRow(float(f),float('inf'),len(B),B,np.ones(len(B))));keys.add(ky)
 if cut_data:
  x=gzip.decompress(cut_data.read_bytes());block=(n+7)//8;assert len(x)%block==0
  for a in range(0,len(x),block):cut(np.unpackbits(np.frombuffer(x[a:a+block],dtype='u1'),count=n).astype(bool))
 ok(H.addRow(-float('inf'),float(b-(1 if separate else 73)),e,i,w.astype('f8')))
 if not separate and lane==1 and len(tag):ok(H.addRow(float(1+seed%5),float('inf'),len(tag),tag,np.ones(len(tag))))
 began=time.monotonic();total=max(1.,deadline-began)
 for stage,sl in enumerate((b-1,b,b+12) if separate else (b-73,b-1,b)):
  frac=([.23,.58,1.] if separate else [.33,.86,1.])[stage]
  limit=min(deadline,began+total*frac)
  # The first added non-cut row is stored by its original row index.
  if stage==0:cost_id=n+len(keys)
  ok(H.changeRowBounds(cost_id,-float('inf'),float(sl)))
  if stage==2:
   if not separate and lane==0:ok(H.setSolution(len(core),core,np.ones(len(core))))
   if separate:
    c0=core[allowed[core]]
    if len(c0):ok(H.addRow(-float('inf'),float(len(c0)-1),len(c0),c0,np.ones(len(c0))))
  while (left:=limit-time.monotonic())>.4:
   ok(H.setOptionValue('time_limit',left));ok(H.run())
   st=H.modelStatusToString(H.getModelStatus());q=H.getSolution();row={'step':stage,'state':st,'cuts':len(keys)}
   hist.append(row)
   if st not in ('Optimal','Time limit reached','Iteration limit reached','Solution limit reached') or not q.value_valid:break
   x=np.asarray(q.col_value)
   if np.max(abs(x-np.rint(x)))>1e-6:break
   S=np.flatnonzero(x>.5);val=int(w[S].sum())
   if val>sl or not np.array_equal(np.bincount(np.r_[u[S],v[S]],minlength=n),need):
    row['state']='RejectedPrimal';break
   cy=connected(n,F,u,v,S);row['parts']=len(cy)
   if separate and not np.isin(locked,S).all():raise RuntimeError('invalid boundary')
   if separate and val<=b+12 and len(rings)<5:
    D=np.setdiff1d(core,S,assume_unique=True);A=np.setdiff1d(S,core,assume_unique=True)
    pk=D.tobytes()+A.tobytes()
    if pk and pk not in finger:
     finger.add(pk);rings.append(dict(removed=D.tolist(),added=A.tolist(),delta=val-b,parts=len(cy)))
     log(hist,best,rings)
   if len(cy)==1:
    if val<=best[0]:best=(val,S)
    row['state']='Candidate';log(hist,best,rings)
    if val<b and not separate:return hist,best,rings
    if separate and stage==2 and len(rings)<5:
     q0=S[allowed[S]]
     if len(q0):
      ok(H.addRow(-float('inf'),float(len(q0)-1),len(q0),q0,np.ones(len(q0))))
      continue
    break
   was=len(keys)
   for Q in cy:
    side=np.zeros(n,'?');side[Q]=True;cut(side)
   if len(keys)==was:break
  log(hist,best,rings)
 return hist,best,rings
def tangent(z,lane,seed,deadline,log):
 n,F,u,v,w,t,K,core,b,need=z
 R=np.array(connected(n,F,u,v,core)[0],'i4');assert len(R)==n
 Q=R.copy();rng=np.random.default_rng(seed);now=b;best=(b,core.copy());hist=[];seen=set();steps=0;last=0.
 def ix(x,y):
  k=np.minimum(x,y).astype('i8')*n+np.maximum(x,y);j=np.searchsorted(K,k);j0=np.minimum(j,len(K)-1)
  return j0,K[j0]==k
 while time.monotonic()<deadline:
  if steps==0 or steps%96==0:
   R=Q.copy();now=best[0]
   if steps%192==96:R=R[::-1].copy()
  pos=np.empty(n,'i4');pos[R]=np.arange(n,dtype='i4')
  a0=pos[u];b0=pos[v];a=np.minimum(a0,b0);g=np.maximum(a0,b0);x=R[(a+1)%n];y=R[(g+1)%n]
  left,k0=ix(R[a],x);right,k1=ix(R[g],y);sp,kk=ix(x,y)
  dd=w+w[sp]-w[left]-w[right]
  good=(g-a>=2)&(g-a<=n-2)&k0&k1&kk
  if lane==3 and steps%4 in (0,1):good&=(t|t[sp])!=0
  good&=(now+dd<=b+min(44,8+steps%61))
  c=np.flatnonzero(good)
  if len(c):
   v0=int(dd[c].min());bound=v0 if v0<0 else min(v0+2,7)
   c=c[dd[c]<=bound]
   if len(c)>160: c=rng.choice(c,160,replace=False)
   z0=None
   for j in c[np.argsort(dd[c],kind='stable')]:
    key=tuple(sorted((int(j),int(sp[j]))))
    if key not in seen:z0=int(j);seen.add(key);break
   if z0 is not None:
    i,j=int(a[z0]),int(g[z0]);R[i+1:j+1]=R[i+1:j+1][::-1].copy()
    now+=int(dd[z0])
    if now<best[0] or now==best[0] and steps%17==0:
     inds,k=ix(R,np.roll(R,-1));S=np.sort(inds[k]);assert len(S)==len(core) and int(w[S].sum())==now and len(connected(n,F,u,v,S))==1
     best=(now,S);Q=R.copy()
     if now<b:
      hist.append({'step':steps,'state':'Candidate'});log(hist,best)
      if now<=b-73:return hist,best
  if len(seen)>64000:seen.clear()
  steps+=1
  if time.monotonic()-last>60:
   hist=[{'step':steps,'state':'Search'}];log(hist,best);last=time.monotonic()
 return hist,best
def three(z,lane,seed,deadline,log):
 import tempfile
 n,F,u,v,w,t,K,core,b,need=z
 best=(b,core.copy());hist=[];last=None
 with tempfile.TemporaryDirectory() as td:
  x=Path(td)/'input'; y=Path(td)/'latest'
  with open(x,'wb') as f:
   np.array([n,len(F),len(u),len(core),b],'<i8').tofile(f)
   F.astype('<i4').tofile(f);np.c_[u,v,w,t].astype('<i4').tofile(f);core.astype('<i4').tofile(f)
  rem=max(1,int(deadline-time.monotonic())-3)
  cmd=[os.environ.get('Q238_WALK','.p/w'),str(x),str(6*(seed%2001)+lane-1),str(rem),'-73',str(y)]
  p=subprocess.Popen(cmd,stdout=subprocess.DEVNULL)
  try:
   while True:
    status=p.poll()
    if y.exists() and (stamp:=y.stat().st_mtime_ns)!=last:
     d=json.loads(y.read_text());S=np.asarray(d['selected'],'i4')
     assert len(S)==len(core) and len(np.unique(S))==len(S) and (S>=0).all() and (S<len(u)).all()
     assert np.array_equal(np.bincount(np.r_[u[S],v[S]],minlength=n),need)
     assert int(w[S].sum())==b+d['best'] and len(connected(n,F,u,v,S))==1
     best=(b+d['best'],S);last=stamp
     hist=[{'step':d['iterations'],'state':'Candidate' if d['best']<0 else 'Search','two':d['tries2'],'three':d['tries3'],'four':d['tries4'],'five':d['tries5'],'coupled':d['valid45'],'uphill':d['positive_moves']}]
     log(hist,best)
    if status is not None:
     if status!=0:hist.append({'state':'ProcessError','code':status})
     break
    if time.monotonic()>=deadline:break
    time.sleep(min(25,max(.01,deadline-time.monotonic())))
  finally:
   if p.poll() is None:p.terminate();p.wait(timeout=5)
 return hist,best
def seal(payload,key):
 msg=gzip.compress(json.dumps(payload,separators=(',',':')).encode(),mtime=0)
 k=os.urandom(64);iv=os.urandom(16)
 enc=subprocess.run(['openssl','enc','-aes-256-ctr','-K',k[:32].hex(),'-iv',iv.hex()],input=msg,stdout=subprocess.PIPE,check=True).stdout
 tag=hmac.digest(k[32:],b'q238v1'+iv+enc,'sha256')
 wrap=subprocess.run(['openssl','pkeyutl','-encrypt','-pubin','-inkey',key,'-pkeyopt','rsa_padding_mode:oaep','-pkeyopt','rsa_oaep_md:sha256'],input=k,stdout=subprocess.PIPE,check=True).stdout
 return [base64.b64encode(x).decode() for x in (wrap,iv,enc,tag)]
def main():
 file,lane,budget,key,rep=sys.argv[1:];lane=int(lane);seed=23811+int(rep)*1351+lane
 raw=Path(file).read_bytes();sha=hashlib.sha256(raw).hexdigest();z=load(raw);deadline=time.monotonic()+float(budget)
 def result(h,b,rings=()):
  q=dict(history=h,input_sha256=sha,mode=lane,rss=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss)
  if b:
   v,S=b;a=S.tolist();p=dict(indices=a,cost=v,input_sha256=sha,mode=lane,check=hashlib.sha256(json.dumps(a,separators=(',',':')).encode()).hexdigest())
   if rings:p['proposals']=list(rings)
   q['sealed']=seal(p,key)
  return q
 def log(h,b,rings=()):
  if d:=os.environ.get('Q238_CHECKPOINT'):
   f=Path(d);tmp=f.with_suffix('.tmp');tmp.write_text(json.dumps(result(h,b,rings),separators=(',',':'))+'\n');tmp.replace(f)
 rings=[]
 mode=os.environ.get('Q238_MODE','main')
 try:
  if mode=='solo':
   G=np.fromfile(os.environ['Q238_GROUPS'],'u1');assert len(G)==z[0] and set(np.unique(G))<={0,1,2,3,255}
   h,b,rings=heavy(z,lane,seed,deadline,log,G)
  elif lane<2:h,b,rings=heavy(z,lane,seed,deadline,log)
  else:h,b=three(z,lane,seed,deadline,log)
 except MemoryError:
  h,b=[{'step':-1,'state':'MemoryError'}],None
 print(json.dumps(result(h,b,rings),separators=(',',':')),flush=True)
if __name__=='__main__':main()
