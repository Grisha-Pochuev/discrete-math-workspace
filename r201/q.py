import json,sys,time
import numpy as np
from scipy.optimize._highspy._core import _Highs, HighsLp, MatrixFormat, HighsVarType, HighsStatus
def solve(z,mode,secs):
 n,b=z['n'],z['base'];assert mode in range(4)
 E=[[*e,0]for e in z['normal']]
 E.extend([*e,1]for k,e in enumerate(z['special']) if k%4==mode)
 if len(E)==len(z['normal']):return dict(state='Empty',steps=0,cuts=0)
 A,B,C,P=np.asarray(E,dtype='int64').T;m=len(E)
 ids={ (u,v,t):i for i,(u,v,c,t) in enumerate(E)}
 col=np.column_stack((A,B)).ravel().astype('int32')
 idx=np.arange(m,dtype='int32');one=np.ones(m);zeros=np.zeros(m)
 def cycles(f):
  adj=[[]for _ in range(n)]
  for i in f:
   a,b=int(A[i]),int(B[i]);adj[a].append((b,i));adj[b].append((a,i))
  assert all(len(s)==2 for s in adj)
  used=set();parts=[]
  for i in range(n):
   if i in used:continue
   p=[i];j=i;prev=-1
   while True:
    v,e=next(q for q in adj[j] if q[1]!=prev)
    if v==i:break
    prev,j=e,v;p.append(j)
   used.update(p);parts.append(p)
  return parts
 cap=b+16
 tot=lambda w:sum(int(C[i])for i in w)
 valid=lambda w:tot(w)<=cap and sum(int(P[i])for i in w)==1
 best=None
 if z.get('hint'):
  K=[ids.get(tuple(e))for e in z['hint']]
  if None not in K and valid(K):
   assert len(set(K))==n and len(cycles(K))==1
   best=frozenset(K)
 h=_Highs();ck=lambda a:a in (HighsStatus.kOk,HighsStatus.kWarning)
 assert ck(h.setOptionValue('output_flag',False)); assert ck(h.setOptionValue('threads',1))
 assert ck(h.setOptionValue('mip_rel_gap',0.)); assert ck(h.setOptionValue('mip_max_nodes',100000))
 lp=HighsLp();lp.num_col_=m;lp.num_row_=n;lp.col_cost_=C.astype(float)
 lp.col_lower_=zeros;lp.col_upper_=one;lp.row_lower_=np.full(n,2.);lp.row_upper_=np.full(n,2.)
 lp.integrality_=[HighsVarType.kInteger]*m
 K=lp.a_matrix_;K.format_=MatrixFormat.kColwise;K.start_=np.arange(0,2*m+1,2,dtype='int32')
 K.index_=col;K.value_=np.ones(2*m)
 assert ck(h.passModel(lp))
 ks=np.flatnonzero(P).astype('int32');assert ck(h.addRow(1.,1.,len(ks),ks,np.ones(len(ks))))
 ci=np.flatnonzero(C).astype('int32');assert ck(h.addRow(-float('inf'),float(cap),len(ci),ci,C[ci].astype(float)))
 cut=0;step=0;t=time.monotonic();pool=set();state='Budget';connected_opt=False
 try:
  while (left:=secs+t-time.monotonic())>0.1:
   assert ck(h.setOptionValue('time_limit',left))
   if best is not None:
    w0=np.zeros(m);w0[list(best)]=1
    assert ck(h.setSolution(m,idx,w0))
   s=h.run();step+=1;state=h.modelStatusToString(h.getModelStatus())
   if not ck(s):state='Solver error: '+state;break
   sol=h.getSolution()
   if not sol.value_valid:break
   vals=np.asarray(sol.col_value)
   if vals.shape!=(m,) or np.max(np.abs(vals-np.rint(vals)))>1e-5:break
   w=frozenset(np.flatnonzero(vals>0.5).tolist())
   assert valid(w)
   parts=cycles(w)
   if len(parts)==1:
    if best is None or tot(w)<tot(best):best=w
    connected_opt=(state=='Optimal');break
   added=0
   for ring in parts:
    if 0 in ring:ring=list(set(range(n))-set(ring))
    a=tuple(sorted(ring))
    if a in pool:continue
    pool.add(a)
    v=np.zeros(n,dtype='bool');v[ring]=True
    cc=np.flatnonzero(v[A]!=v[B]).astype('int32')
    if len(cc)<2:return dict(state='Exact cut infeasible',cuts=cut,steps=step,cut_nodes=list(a))
    assert ck(h.addRow(2.,float('inf'),len(cc),cc,np.ones(len(cc))))
    added+=1
   if not added:break
   cut+=added
 except (MemoryError,RuntimeError) as e:
  state='Resource or solver error: '+str(e)[:160]
 if best is not None and state=='Infeasible':state='Inconsistent solver status; feasible start retained'
 out=dict(state=state,connected_opt=connected_opt,cuts=cut,steps=step,elapsed=round(time.monotonic()-t,2))
 if best is not None:
  assert valid(best) and len(cycles(best))==1
  out.update(connected=True,cost=tot(best),diff=tot(best)-b,edges=[[E[k][0],E[k][1],E[k][3]]for k in sorted(best)])
 return out
if __name__=='__main__':
 p,mode,secs=sys.argv[1:];z=json.load(open(p))
 print(json.dumps(solve(z,int(mode),float(secs)),separators=(',',':')),flush=True)
