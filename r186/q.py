import json,sys,time
import numpy as np
from scipy.optimize._highspy._core import _Highs, HighsLp, MatrixFormat, HighsVarType, HighsStatus
def solve(z,mode,secs):
 n,b,F,E=z['n'],z['base'],z['fixed'],z['edges'];assert mode in range(4)
 F=[tuple(v) for v in F];need=np.full(n,2.)
 for i,j in F:need[i]-=1;need[j]-=1
 A,B,C,P,X,Y=np.asarray(E,dtype='int64').T;m=len(E)
 cp=np.column_stack((A,B)).ravel().astype('int32')
 idx=np.arange(m,dtype='int32');one=np.ones(m);zeros=np.zeros(m)
 orig=frozenset(np.flatnonzero(P).tolist());G=[frozenset(np.flatnonzero(f).tolist()) for f in (X,Y)]
 cap=b-1 if mode==0 else b+32
 ed={(int(i),int(j)):k for k,(i,j) in enumerate(zip(A,B))};near=[[]for _ in range(n)]
 for k,(i,j) in enumerate(zip(A,B)):near[i].append(int(j));near[j].append(int(i))
 def cycles(f):
  adj=[[]for _ in range(n)]
  for i,j in F:adj[i].append(j);adj[j].append(i)
  for k in f:
   i,j=int(A[k]),int(B[k]);adj[i].append(j);adj[j].append(i)
  assert all(len(s)==2 for s in adj)
  used=set();parts=[]
  for i in range(n):
   if i in used:continue
   p=[i];j=i;pr=-1
   while True:
    nex=next(v for v in adj[j] if v!=pr)
    if nex==i:break
    pr,j=j,nex;p.append(j)
   used.update(p);parts.append(p)
  return parts
 def tot(w):
  return int(sum(C[i] for i in w))
 def qualify(w,k,c):
  return c<=cap and all(bool(g-w)==bool(k&(1<<i)) for i,g in enumerate(G)) if k in (1,2) else c<=cap and all(not(k&(1<<i)) or bool(g-w) for i,g in enumerate(G))
 assert len(cycles(orig))==1 and tot(orig)==b and all(G[i]<=orig for i in range(2))
 def near_exchange(w,k,lim):
  p,=cycles(w);rank=np.argsort(p)
  edge=lambda a,b:ed.get((min(a,b),max(a,b)),-1)
  ct=[edge(p[i],p[(i+1)%n]) for i in range(n)]
  base=tot(w);hit=[];seen=set()
  for i,a in enumerate(p):
   x=ct[i]
   if x<0:continue
   v=p[(i+1)%n]
   for c in near[a]:
    j=int(rank[c])
    if j<=i or (j-i) in (1,n-1):continue
    y=ct[j]
    if y<0:continue
    d=p[(j+1)%n]
    u,l=edge(a,c),edge(v,d)
    if u<0 or l<0:continue
    s=int(base-C[x]-C[y]+C[u]+C[l])
    if s>cap:continue
    V=(w-{x,y})|{u,l}
    if not qualify(V,k,s) or V in seen:continue
    seen.add(V);hit.append((s,tuple(sorted(V))))
  return sorted(hit)[:lim]
 init=near_exchange(orig,mode,12)
 if mode==3:
  for a in range(2):
   for t,p in near_exchange(orig,1<<a,12):
    init.extend(near_exchange(frozenset(p),3,3))
 init.sort()
 best=frozenset(init[0][1]) if init else None
 warm=tot(best)-b if best is not None else None
 h=_Highs();ck=lambda a:a in (HighsStatus.kOk,HighsStatus.kWarning)
 assert ck(h.setOptionValue('output_flag',False));assert ck(h.setOptionValue('threads',1))
 assert ck(h.setOptionValue('random_seed',int(z['seed'])+mode));assert ck(h.setOptionValue('mip_rel_gap',0.))
 lp=HighsLp();lp.num_col_=m;lp.num_row_=n;lp.col_cost_=C.astype(float)
 lp.col_lower_=zeros;lp.col_upper_=one;lp.row_lower_=need;lp.row_upper_=need
 lp.integrality_=[HighsVarType.kInteger]*m
 K=lp.a_matrix_;K.format_=MatrixFormat.kColwise;K.start_=np.arange(0,2*m+1,2,dtype='int32')
 K.index_=cp;K.value_=np.ones(2*m)
 assert ck(h.passModel(lp))
 T=min(cap,tot(best)) if best is not None else cap
 ci=np.flatnonzero(C).astype('int32');assert ck(h.addRow(-float('inf'),float(T),len(ci),ci,C[ci].astype(float)))
 for i,G0 in enumerate(G):
  if mode&(1<<i):
   a=np.array(sorted(G0),dtype='int32');assert ck(h.addRow(-float('inf'),float(len(a)-1),len(a),a,np.ones(len(a))))
  elif mode in (1,2):
   a=np.array(sorted(G0),dtype='int32');assert ck(h.addRow(float(len(a)),float(len(a)),len(a),a,np.ones(len(a))))
 cut=0;step=0;t=time.monotonic();pool=set();state='Budget'
 while (left:=secs+t-time.monotonic())>0.1:
  assert ck(h.setOptionValue('time_limit',left))
  if best is not None:
   warm0=np.zeros(m);warm0[list(best)]=1
   assert ck(h.setSolution(m,idx,warm0))
  assert ck(h.run());step+=1
  state=h.modelStatusToString(h.getModelStatus())
  sol=h.getSolution()
  if not sol.value_valid:break
  vals=np.asarray(sol.col_value)
  if vals.shape!=(m,) or np.max(np.abs(vals-np.rint(vals)))>1e-5:break
  w=frozenset(np.flatnonzero(vals>0.5).tolist())
  parts=cycles(w)
  if len(parts)==1:
   assert qualify(w,mode,tot(w))
   if best is None or tot(w)<tot(best):best=w
   break
  added=0
  for ring in parts:
   if 0 in ring:ring=list(set(range(n))-set(ring))
   a=tuple(sorted(ring))
   if a in pool:continue
   pool.add(a)
   v=np.zeros(n,dtype='bool');v[ring]=True
   r=2-sum(v[i]!=v[j] for i,j in F)
   if r<=0:continue
   cc=np.flatnonzero(v[A]!=v[B]).astype('int32');assert len(cc)>=r
   assert ck(h.addRow(float(r),float('inf'),len(cc),cc,np.ones(len(cc))))
   added+=1
  if not added:break
  cut+=added
 d=dict(state=state,cuts=cut,steps=step,elapsed=round(time.monotonic()-t,2),warm_delta=warm)
 if best is not None:
  assert qualify(best,mode,tot(best))
  p,=cycles(best);d.update(connected=True,cost=tot(best),a_lost=len(G[0]-best),b_lost=len(G[1]-best),order=p)
 return d
if __name__=='__main__':
 p,mode,secs=sys.argv[1:];z=json.load(open(p)) if p.endswith('.json') else __import__('codec').unpack(open(p,'rb').read())
 print(json.dumps(solve(z,int(mode),float(secs)),separators=(',',':')),flush=True)
