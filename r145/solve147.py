import os
for k in ('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS'):os.environ[k]='1'
import hashlib,json,sys,itertools
import numpy as np, networkx as nx
from scipy.optimize import milp, linprog, Bounds, LinearConstraint
from scipy.sparse import coo_matrix,vstack
d=open(sys.argv[1],'rb').read();B=json.loads(d);n=B['n'];m=len(B['edges']);I,J,W=np.array(B['edges'],int).T;E=list(zip(I,J));P={tuple(e) for e in B['pins']};lo=np.array([int(e in P) for e in E]);hi=np.ones(m);base=B['base']
A=coo_matrix((np.ones(2*m),(np.r_[I,J],np.tile(np.arange(m),2))),shape=(n,m)).tocsc()
cs=[];ks=set()
def add(Q):
 Q=np.array(Q,bool)
 if Q[0]:Q=~Q
 k=np.packbits(Q).tobytes()
 if k in ks:return False
 ks.add(k);j=np.flatnonzero(Q[I]!=Q[J]);cs.append(coo_matrix((np.ones(len(j)),(np.zeros(len(j),int),j)),shape=(1,m)).tocsc());return True
def connected(X):
 G=nx.Graph();G.add_nodes_from(range(n));G.add_weighted_edges_from((int(i),int(j),float(x)) for i,j,x in zip(I,J,X) if x>1e-8)
 return G
S=dict(part=int(sys.argv[2]),sha256=hashlib.sha256(d).hexdigest(),base=base,lp=[],status='budget')
floor=lambda x:float(np.round(x,8))
for step in range(35):
 C=-vstack(cs,format='csc') if cs else None
 z=linprog(W,A_eq=A,b_eq=np.full(n,2.),A_ub=C,b_ub=np.full(len(cs),-2.) if cs else None,bounds=list(zip(lo,hi)),method='highs',options={'time_limit':90})
 if not z.success:break
 G=connected(z.x); K=list(nx.connected_components(G))
 if len(K)>1:
  for q in K[1:]:add(np.isin(np.arange(n),list(q)))
  S['lp'].append([floor(z.fun),0,len(cs)])
 else:
  v,(Q,T)=nx.stoer_wagner(G,weight='weight')
  S['lp'].append([floor(z.fun),floor(v),len(cs)])
  if v>=2-1e-7 or not add(np.isin(np.arange(n),Q)):break
novel=np.array([int(j-i!=1 and (i,j)!=(0,n-1)) for i,j in E]); S['kind']='max_novel_at_incumbent'
for step in range(12):
 F=vstack([A,coo_matrix(W.reshape(1,-1)),*cs],format='csc')
 L=np.array([2.]*n+[-np.inf]+[2.]*len(cs));U=np.array([2.]*n+[float(base)]+[np.inf]*len(cs))
 z=milp(-novel,integrality=np.ones(m),bounds=Bounds(lo,hi),constraints=LinearConstraint(F,L,U),options={'time_limit':180,'mip_rel_gap':0})
 S['rounds']=step+1
 if z.status==2:S['status']='inconsistent_model';break
 if z.x is None or np.max(np.abs(z.x-np.rint(z.x)))>1e-5:S['status']='incomplete';break
 X=np.rint(z.x);G=connected(X);K=list(nx.connected_components(G));es=[list(map(int,E[k])) for k in np.flatnonzero(X>0.5)];delta=int(W@X-base);assert delta<=0; n_novel=int(novel@X)
 if len(K)==1:S.update(status='gain' if delta<0 else 'neutral',edges=es,delta=delta,novel_edges=n_novel,optimal=z.status==0);break
 for q in K[1:]:add(np.isin(np.arange(n),list(q)))
with open('summary.json','w') as f:json.dump(S,f,separators=(',',':'))
