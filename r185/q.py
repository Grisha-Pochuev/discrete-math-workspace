import json,sys,time
import numpy as np
from scipy.optimize._highspy._core import _Highs, HighsLp, MatrixFormat, HighsVarType, HighsStatus
def compare(z,seconds):
 n=z['n'];base=z['base'];F=[tuple(x) for x in z['fixed']];E=z['edges']
 A,B,C,P,T=np.asarray(E,dtype='int64').T
 m=len(E);need=np.full(n,2.)
 for i,j in F:need[i]-=1;need[j]-=1
 idx=np.arange(m,dtype='int32');one=np.ones(m);zeros=np.zeros(m)
 orig=np.array(P,dtype=bool);col=np.array(T,dtype=bool)
 assert not any(col&~orig)
 def order(w):
  assert int(np.sum(w))==int(need.sum()/2)
  adj=[[]for _ in range(n)]
  for i,j in [*F,*zip(A[w].tolist(),B[w].tolist())]:
   adj[i].append(j);adj[j].append(i)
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
 assert len(order(orig))==1 and int(C[orig].sum())==base
 def arm(steps):
  h=_Highs();ck=lambda a:a in (HighsStatus.kOk,HighsStatus.kWarning)
  assert ck(h.setOptionValue('output_flag',False))
  assert ck(h.setOptionValue('threads',1))
  assert ck(h.setOptionValue('random_seed',int(z['seed'])))
  assert ck(h.setOptionValue('mip_rel_gap',0.))
  lp=HighsLp();lp.num_col_=m;lp.num_row_=n;lp.col_cost_=C.astype(float)
  lp.col_lower_=zeros;lp.col_upper_=one;lp.row_lower_=need;lp.row_upper_=need
  lp.integrality_=[HighsVarType.kInteger]*m
  K=lp.a_matrix_;K.format_=MatrixFormat.kColwise;K.start_=np.arange(0,2*m+1,2,dtype='int32')
  K.index_=np.column_stack((A,B)).ravel().astype('int32');K.value_=np.ones(2*m)
  assert ck(h.passModel(lp))
  allcuts=set();prior=orig.copy();best=orig.copy();info=[]
  for lamb,dur in steps:
   start=time.monotonic();deadline=start+dur;moves=0;connected=0
   W=C+lamb*~col
   assert ck(h.changeColsCost(m,idx,W.astype(float)))
   curr=prior.copy()
   if int(W[orig].sum())<int(W[curr].sum()):curr=orig.copy()
   warm_score=int(C[curr].sum())
   while (left:=deadline-time.monotonic())>0.04:
    assert ck(h.setOptionValue('time_limit',left))
    assert ck(h.setSolution(m,idx,curr.astype(float)))
    assert ck(h.run())
    moves+=1
    sol=h.getSolution()
    if not sol.value_valid:break
    yy=np.asarray(sol.col_value)
    if yy.shape!=(m,) or np.max(np.abs(yy-np.rint(yy)))>1e-5:break
    w=yy>0.5
    p=order(w)
    if len(p)==1:
     connected+=1
     if int(W[w].sum())<=int(W[curr].sum()):curr=w.copy()
     if (int(C[w].sum()),-int(np.sum(w&~orig)))<(int(C[best].sum()),-int(np.sum(best&~orig))):best=w.copy()
     break
    added=0
    for ring in p:
     if 0 in ring:ring=list(set(range(n))-set(ring))
     a=tuple(sorted(ring))
     if a in allcuts:continue
     allcuts.add(a)
     v=np.zeros(n,dtype='bool');v[ring]=True
     r=2-sum(v[i]!=v[j] for i,j in F)
     if r<=0:continue
     cc=np.flatnonzero(v[A]!=v[B]).astype('int32')
     assert len(cc)>=r
     assert ck(h.addRow(float(r),float('inf'),len(cc),cc,np.ones(len(cc))))
     added+=1
    if not added:break
   prior=curr.copy()
   info.append(dict(lamb=lamb,budget=dur,seconds=round(time.monotonic()-start,3),warm_true=warm_score,true=int(C[curr].sum()),moves=moves,connected=connected,known_cuts=len(allcuts)))
  if (int(C[prior].sum()),-int(np.sum(prior&~orig)))<(int(C[best].sum()),-int(np.sum(best&~orig))):best=prior
  p=order(best);assert len(p)==1
  return dict(best=int(C[best].sum()),order=p[0],change=int(np.sum(best&~orig)),lost=int(np.sum(col&~best)),stages=info)
 result={}
 seeds=[('x',[(0,seconds)]),('y',[(8,seconds*.2),(3,seconds*.2),(1,seconds*.2),(0,seconds*.4)])]
 if int(z['seed'])%2:seeds.reverse()
 for k,a in seeds:result[k]=arm(a)
 return result
if __name__=='__main__':
 p,secs=sys.argv[1:];z=json.load(open(p)) if p.endswith('.json') else __import__('codec').unpack(open(p,'rb').read())
 print(json.dumps(compare(z,float(secs)),separators=(',',':')),flush=True)
