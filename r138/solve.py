import os
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
import hashlib,itertools,json,sys
import numpy as np
from scipy.optimize import milp,Bounds,LinearConstraint
from scipy.sparse import coo_matrix,vstack
data=open(sys.argv[1],'rb').read();B=json.loads(data);n=B['n'];E0=list(itertools.combinations(range(n),2));ww=dict(zip(E0,B['weights']));assert len(ww)==len(B['weights'])==len(E0)
def comps(V,e):
 adj={v:[] for v in V}
 for a,b in e:adj[a].append(b);adj[b].append(a)
 assert all(len(s)==2 for s in adj.values())
 todo=set(V);out=[]
 while todo:
  w=todo.pop();p=[w]
  for u in p:
   for v in adj[u]:
    if v in todo:todo.remove(v);p.append(v)
  out.append(set(p))
 return out
r=[]
for k,W0 in enumerate(B['fixed']):
 W=set(W0); V=sorted(set(range(n))-W);assert {0,n-1}.issubset(V)
 C=[tuple(sorted(e)) for e in B['links'] if set(e)<=W]
 E=list(itertools.combinations(V,2));A=E.index((0,n-1));cost=np.array([0 if j==A else ww[e] for j,e in enumerate(E)],float)
 vix={v:r for r,v in enumerate(V)};lb=np.zeros(len(E));lb[A]=1;up=np.ones(len(E))
 C0=coo_matrix((np.ones(2*len(E)),([vix[i] for i,j in E]+[vix[j] for i,j in E],list(range(len(E)))*2)),shape=(len(V),len(E))).tocsc()
 cut=[];state='budget';best=None
 for stage in range(24):
  C1=[]
  for S in cut:
   idx=np.flatnonzero([(u in S)!=(v in S) for u,v in E]);C1.append(coo_matrix((np.ones(len(idx)),(np.zeros(len(idx),int),idx)),shape=(1,len(E))).tocsc())
  L=vstack([C0,*C1],format='csc');lo=[2.]*(len(V)+len(cut));hi=[2.]*len(V)+[np.inf]*len(cut)
  z=milp(cost,integrality=np.ones(len(E)),bounds=Bounds(lb,up),constraints=LinearConstraint(L,lo,hi),options={'time_limit':30,'mip_rel_gap':0})
  if z.x is None:state='no_integral';break
  if np.max(np.abs(z.x-np.rint(z.x)))>1e-5:state='nonintegral';break
  X=[e for j,e in enumerate(E) if z.x[j]>.5];CC=comps(V,X);assert (0,n-1) in X
  if len(CC)==1:
   d=sum(ww[e] for e in X if e!=(0,n-1))+sum(ww[e] for e in C)-sum(ww[(j,j+1)] for j in range(n-1))
   best=dict(delta=d,small=C,main=[e for e in X if e!=(0,n-1)],opt=z.status==0);state='connected_complement';break
  for S in CC:
   if 0 not in S:cut.append(S)
 r.append(dict(index=k,state=state,best=best,stages=stage+1))
 with open('summary.json','w') as f:json.dump(dict(part=int(sys.argv[2]),sha256=hashlib.sha256(data).hexdigest(),rows=r),f,separators=(',',':'))
