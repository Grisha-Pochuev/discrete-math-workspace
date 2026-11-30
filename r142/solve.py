import os
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
import hashlib,itertools,json,sys
import numpy as np
from scipy.optimize import milp,Bounds,LinearConstraint
from scipy.sparse import coo_matrix,vstack
data=open(sys.argv[1],'rb').read();B=json.loads(data);n=B['n'];E=list(itertools.combinations(range(n),2));P={tuple(e) for e in B['pins']};W=np.array([0 if e in P else w for e,w in zip(E,B['weights'])],float);assert len(W)==len(E)
m=len(E);lb=np.array([float(e in P) for e in E]);ub=np.ones(m)
def row(I,a=None):
 I=np.asarray(I,dtype=int);a=np.ones(len(I)) if a is None else a
 return coo_matrix((a,(np.zeros(len(I),int),I)),shape=(1,m)).tocsc()
C=coo_matrix((np.ones(2*m),([u for u,v in E]+[v for u,v in E],list(range(m))*2)),shape=(n,m)).tocsc()
L=[2.]*n+[float('-inf')];U=[2.]*n+[B['base']-1];extra=[row(np.arange(m),W)]
def comps(F):
 A=[[] for _ in range(n)]
 for u,v in F:A[u].append(v);A[v].append(u)
 assert all(len(a)==2 for a in A)
 unseen=set(range(n));out=[]
 while unseen:
  a=unseen.pop();p=[a]
  for u in p:
   for v in A[u]:
    if v in unseen:p.append(v);unseen.remove(v)
  out.append(set(p))
 return out
S=dict(part=int(sys.argv[2]),sha256=hashlib.sha256(data).hexdigest(),base=B['base'],status='budget',rounds=0)
for k in range(120):
 z=milp(W,integrality=np.ones(m),bounds=Bounds(lb,ub),constraints=LinearConstraint(vstack([C,*extra],format='csc'),L,U),options={'time_limit':120,'mip_rel_gap':0})
 S['rounds']=k+1
 if z.status==2:S['status']='no_better';break
 if z.x is None or np.max(np.abs(z.x-np.rint(z.x)))>1e-5:S['status']='incomplete';break
 F=[e for j,e in enumerate(E) if z.x[j]>.5];d=int(sum(W[j] for j in range(m) if z.x[j]>.5));assert d<B['base'] and P.issubset(F)
 K=comps(F)
 if len(K)==1:S.update(status='gain',edges=F,delta=d-B['base'],optimal=z.status==0);break
 for Q in K:
  if 0 not in Q:extra.append(row([j for j,(u,v) in enumerate(E) if (u in Q)!=(v in Q)]));L.append(2.);U.append(np.inf)
with open('summary.json','w') as f:json.dump(S,f,separators=(',',':'))

