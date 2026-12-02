import json,sys,time
import numpy as np
from scipy.optimize._highspy._core import _Highs, HighsLp, MatrixFormat, HighsVarType, HighsStatus
def solve(z,mode,secs):
 n,b,F,E=z['n'],z['base'],z['fixed'],z['edges'];assert mode in range(4)
 F=[tuple(v) for v in F];need=np.full(n,2.)
 for i,j in F:need[i]-=1;need[j]-=1
 A,B,C,P,W,X,Y=np.asarray(E,dtype='int64').T;m=len(E)
 cp=np.column_stack((A,B)).ravel().astype('int32')
 idx=np.arange(m,dtype='int32');one=np.ones(m);zeros=np.zeros(m)
 orig=frozenset(np.flatnonzero(P).tolist());warm=frozenset(np.flatnonzero(W).tolist())
 G=[frozenset(np.flatnonzero(f).tolist()) for f in (X,Y)]
 force=G[0] if mode==1 else G[1] if mode==2 else set()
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
 assert len(cycles(orig))==1 and tot(orig)==b and len(cycles(warm))==1 and tot(warm)<=b+32
 assert (G[0]|G[1])<=warm and not G[0]&G[1]
 cap=b-1 if mode==0 else tot(warm)
 best=None if mode==0 else warm
 if mode==3 and tot(orig)<tot(best):
  # Baseline is valid for this arm, but still submit the genuinely distinct
  # preexisting incumbent first. Only the better candidate is retained.
  best=orig
 h=_Highs();ck=lambda a:a in (HighsStatus.kOk,HighsStatus.kWarning)
 assert ck(h.setOptionValue('output_flag',False));assert ck(h.setOptionValue('threads',1))
 assert ck(h.setOptionValue('random_seed',int(z['seed'])+mode));assert ck(h.setOptionValue('mip_rel_gap',0.))
 assert ck(h.setOptionValue('mip_max_nodes',50000))
 lp=HighsLp();lp.num_col_=m;lp.num_row_=n;lp.col_cost_=C.astype(float)
 lo=zeros.copy();lo[list(force)]=1.
 lp.col_lower_=lo;lp.col_upper_=one;lp.row_lower_=need;lp.row_upper_=need
 lp.integrality_=[HighsVarType.kInteger]*m
 K=lp.a_matrix_;K.format_=MatrixFormat.kColwise;K.start_=np.arange(0,2*m+1,2,dtype='int32')
 K.index_=cp;K.value_=np.ones(2*m)
 assert ck(h.passModel(lp))
 ci=np.flatnonzero(C).astype('int32');assert ck(h.addRow(-float('inf'),float(cap),len(ci),ci,C[ci].astype(float)))
 cut=0;step=0;t=time.monotonic();pool=set();state='Budget';connected_opt=False
 keep=list(warm) if mode else []
 try:
  while (left:=secs+t-time.monotonic())>0.1:
   assert ck(h.setOptionValue('time_limit',left))
   if mode or best is not None:
    w0=np.zeros(m);w0[keep]=1
    assert ck(h.setSolution(m,idx,w0))
   s=h.run();step+=1
   state=h.modelStatusToString(h.getModelStatus())
   if not ck(s):state='Solver error: '+state;break
   sol=h.getSolution()
   if not sol.value_valid:break
   vals=np.asarray(sol.col_value)
   if vals.shape!=(m,) or np.max(np.abs(vals-np.rint(vals)))>1e-5:break
   w=frozenset(np.flatnonzero(vals>0.5).tolist())
   parts=cycles(w)
   if len(parts)==1:
    assert force<=w and tot(w)<=cap
    if best is None or tot(w)<tot(best):best=w
    connected_opt=(state=='Optimal')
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
   if best is not None and step>1:keep=list(best)
 except (MemoryError,RuntimeError) as e:
  state='Resource or solver error: '+str(e)[:160]
 if best is not None and state=='Infeasible':state='Inconsistent solver status; feasible start retained'
 d=dict(state=state,connected_opt=connected_opt,cuts=cut,steps=step,elapsed=round(time.monotonic()-t,2),warm_delta=tot(warm)-b)
 if best is not None:
  assert force<=best and tot(best)<=cap
  p,=cycles(best);d.update(connected=True,cost=tot(best),a_kept=len(G[0]&best),b_kept=len(G[1]&best),order=p)
 return d
if __name__=='__main__':
 p,mode,secs=sys.argv[1:];z=json.load(open(p)) if p.endswith('.json') else __import__('codec').unpack(open(p,'rb').read())
 print(json.dumps(solve(z,int(mode),float(secs)),separators=(',',':')),flush=True)
