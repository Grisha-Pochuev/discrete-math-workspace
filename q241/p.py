import os,sys,json,time,hashlib,hmac,subprocess,base64,gzip,struct,resource
from pathlib import Path
import numpy as np
def load(raw):
 h,n,f,e,b=struct.unpack_from('<4Iq',raw)
 assert h==0x51323336 and 2<n<120000 and 0<f<n and 0<e<350000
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
def seal(payload,key):
 msg=gzip.compress(json.dumps(payload,separators=(',',':')).encode(),mtime=0)
 k=os.urandom(64);iv=os.urandom(16)
 enc=subprocess.run(['openssl','enc','-aes-256-ctr','-K',k[:32].hex(),'-iv',iv.hex()],input=msg,stdout=subprocess.PIPE,check=True).stdout
 tag=hmac.digest(k[32:],b'q241v1'+iv+enc,'sha256')
 wrap=subprocess.run(['openssl','pkeyutl','-encrypt','-pubin','-inkey',key,'-pkeyopt','rsa_padding_mode:oaep','-pkeyopt','rsa_oaep_md:sha256'],input=k,stdout=subprocess.PIPE,check=True).stdout
 return [base64.b64encode(x).decode() for x in (wrap,iv,enc,tag)]
def search(z,lane,rep,deadline,log):
 import tempfile
 n,F,u,v,w,t,K,core,b,need=z
 best=(b,core.copy());hist=[];last=None
 with tempfile.TemporaryDirectory() as td:
  x=Path(td)/'input'; y=Path(td)/'latest'
  with open(x,'wb') as f:
   np.array([n,len(F),len(u),len(core),b],'<i8').tofile(f)
   F.astype('<i4').tofile(f);np.c_[u,v,w,t].astype('<i4').tofile(f);core.astype('<i4').tofile(f)
  rem=max(1,int(deadline-time.monotonic())-3);dt=float(os.environ.get('Q241_PERIOD','10'))
  cmd=[os.environ.get('Q241_CONTROL','.p/w0'),str(x),str(2+(int(rep)*6)%19999),str(rem),'-1000000000',str(y)] if lane==0 else [(os.environ.get('Q241_WORK','.p/w') if lane==2 else os.environ.get('Q241_V','.p/v')),str(x),str(lane),str(rem),str(rep),str(y)]
  if lane in (1,3):cmd=[sys.executable,str(Path(__file__).with_name('u.py')),str(x),str(lane),str(rem),str(rep),str(y)]
  p=subprocess.Popen(cmd,stdout=subprocess.DEVNULL)
  try:
   while True:
    status=p.poll()
    if y.exists() and (stamp:=y.stat().st_mtime_ns)!=last:
     d=json.loads(y.read_text());S=np.asarray(d.pop('selected'),'i4')
     assert len(S)==len(core) and len(np.unique(S))==len(S) and (S>=0).all() and (S<len(u)).all()
     assert np.array_equal(np.bincount(np.r_[u[S],v[S]],minlength=n),need)
     assert int(w[S].sum())==b+d['best'] and len(connected(n,F,u,v,S))==1 and d['best']<=0
     if b+d['best']<=best[0]:best=(b+d['best'],S)
     last=stamp
     hist=[{'step':d['iterations'],'state':'Candidate' if d['best']<0 else 'Search','work':d}]
     log(hist,best)
    if status is not None:
     if status!=0:hist.append({'state':'ProcessError','code':status})
     break
    if time.monotonic()>=deadline:
     hist.append({'state':'ProcessError','code':'deadline'})
     break
    time.sleep(min(dt,max(.01,deadline-time.monotonic())))
  finally:
   if p.poll() is None:p.terminate();p.wait(timeout=5)
 return hist,best

def main():
 file,lane,budget,key,rep=sys.argv[1:];lane=int(lane);rep=int(rep)
 raw=Path(file).read_bytes();sha=hashlib.sha256(raw).hexdigest();z=load(raw);deadline=time.monotonic()+float(budget)
 def result(h,b):
  q=dict(history=h,input_sha256=sha,mode=lane,rss=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss)
  v,S=b;a=S.tolist();p=dict(indices=a,cost=v,input_sha256=sha,mode=lane,check=hashlib.sha256(json.dumps(a,separators=(',',':')).encode()).hexdigest())
  q['sealed']=seal(p,key);return q
 def log(h,b):
  if d:=os.environ.get('Q241_CHECKPOINT'):
   f=Path(d);tmp=f.with_suffix('.tmp');tmp.write_text(json.dumps(result(h,b),separators=(',',':'))+'\n');tmp.replace(f)
 h,b=search(z,lane,rep,deadline,log)
 print(json.dumps(result(h,b),separators=(',',':')),flush=True)
 if any(row['state']=='ProcessError'for row in h):sys.exit(2)
if __name__=='__main__':main()
