import os;os.environ['OPENBLAS_NUM_THREADS']='1';os.environ['OMP_NUM_THREADS']='1'
import hashlib,json,sys
import numpy as np
from scipy.optimize import milp, Bounds, LinearConstraint
from scipy.sparse import coo_matrix,vstack
B=open(sys.argv[1],'rb').read();x=json.loads(B);E=[(i,j,w) for i,a in enumerate(x['rows']) for j,w in a];n=len(x['rows']);m=len(E);V=np.array([w for i,j,w in E])
A=coo_matrix((np.ones(m*3),([i for i,j,w in E]+[n+j for i,j,w in E]+[2*n]*m,list(range(m))*3)),shape=(2*n+1,m)).tocsc()
A[-1,:]=V
L=[1.]*(2*n)+[-np.inf];U=[1.]*(2*n)+[x['base']-1.]
S=dict(part=int(sys.argv[2]),sha256=hashlib.sha256(B).hexdigest(),base=x['base'],status='budget',rounds=0,initial_cycles=None)
for k in range(90):
 Z=milp(V,integrality=np.ones(m),bounds=Bounds(np.zeros(m),np.ones(m)),constraints=LinearConstraint(A,L,U),options={'time_limit':90,'mip_rel_gap':0})
 S['rounds']=k+1
 if Z.status==2:S['status']='no_better';break
 if Z.x is None or np.max(np.abs(Z.x-np.rint(Z.x)))>1e-5:S['status']='incomplete';break
 F={i:j for h,(i,j,w) in enumerate(E) if Z.x[h]>.5};delta=int(sum(w for h,(i,j,w) in enumerate(E) if Z.x[h]>.5)-x['base']);assert len(F)==len(set(F.values()))==n and delta<0
 T={i:(j+1)%n for i,j in F.items()};K=set(T);C=[]
 while K:
  a=K.pop();p=[a];j=T[a]
  while j!=a:K.remove(j);p.append(j);j=T[j]
  C.append(set(p))
 if k==0:S.update(initial_cycles=len(C),initial_delta=delta)
 if len(C)==1:S.update(status='gain',delta=delta,head=[F[i] for i in range(n)]);break
 for Q in C:
  I=[h for h,(i,j,w) in enumerate(E) if i in Q and (j+1)%n not in Q]
  A=vstack([A,coo_matrix((np.ones(len(I)),(np.zeros(len(I),dtype=int),I)),shape=(1,m))],format='csc');L.append(1.);U.append(np.inf)
with open('summary.json','w') as f:json.dump(S,f)
