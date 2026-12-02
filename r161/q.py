import os
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
import hashlib,itertools,json,math,sys,time
import numpy as np
import networkx as nx
from scipy.optimize import linprog,milp,Bounds,LinearConstraint
from scipy.sparse import coo_matrix,vstack
raw=open(sys.argv[1],'rb').read(); d=json.loads(raw); part=int(sys.argv[2]); n=d['n']; base=d['base']
E=[(u,v) for u,v,w in d['edges']]; W=np.array([w for u,v,w in d['edges']],dtype=np.int64)
assert E==sorted(set(E)) and all(0<=u<v<n for u,v in E)
if d['complete']: assert len(E)==n*(n-1)//2
P={tuple(x) for x in d['pins']}; m=len(E); lb=np.array([int(e in P) for e in E]); ub=np.ones(m)
lookup=dict(zip(E,map(int,W)))
T={(i,i+1) for i in range(n-1)}|{(0,n-1)}
assert P<=T and T<=lookup.keys() and sum(lookup[e] for e in T)==base
C=coo_matrix((np.ones(2*m),([u for u,v in E]+[v for u,v in E],list(range(m))*2)),shape=(n,m)).tocsc()
def row(I,a=None):
 I=np.asarray(I,dtype=int)
 return coo_matrix((np.ones(len(I)) if a is None else a,(np.zeros(len(I),int),I)),shape=(1,m)).tocsc()
cuts=[]; rows=[]
def add(q):
 A=set(q)
 if 0 in A:A=set(range(n))-A
 Q=tuple(sorted(A))
 if not Q or Q in cuts:return False
 cuts.append(Q);rows.append(row([i for i,(u,v) in enumerate(E) if (u in A)!=(v in A)]));return True
S=dict(part=part,sha256=hashlib.sha256(raw).hexdigest(),base=base,n=n,m=m,dense=d['complete'],status='budget',rounds=0,lp=[])
def save():
 with open('summary.new','w') as f:json.dump(S,f,separators=(',',':'))
 os.replace('summary.new','summary.json')
deadline=time.monotonic()+int(os.getenv('SOLVER_SECONDS','19800'))
save()
for k in range(70):
 t=deadline-time.monotonic()
 if t<1:break
 z=linprog(W,A_ub=-vstack(rows,format='csc') if rows else None,b_ub=-2*np.ones(len(rows)) if rows else None,A_eq=C,b_eq=2*np.ones(n),bounds=np.column_stack((lb,ub)),method='highs',options={'time_limit':min(t,45)})
 if not z.success:break
 if not S['lp']: S['lp'].append(round(float(z.fun),8))
 D=1000000;y=[round(D*float(a)) for a in z.eqlin.marginals]
 l=[max(0,round(-D*float(a))) for a in z.ineqlin.marginals];sets=list(map(set,cuts))
 b=2*(sum(y)+sum(l))
 for j,(u,v) in enumerate(E):
  r=int(W[j])*D-y[u]-y[v]-sum(a for a,Q in zip(l,sets) if (u in Q)!=(v in Q))
  b+=r if (u,v) in P else min(0,r)
 if b>S.get('bound_numerator',-10**40):
  S.update(bound_numerator=b,D=D,y=y,cuts=cuts[:],multipliers=l)
 if b>D*(base-1):
  S.update(status='certified',rounds=k+1);save();sys.exit(0)
 g=nx.Graph();g.add_nodes_from(range(n));g.add_weighted_edges_from((u,v,float(a)) for (u,v),a in zip(E,z.x) if a>1e-10)
 comps=list(nx.connected_components(g))
 if len(comps)>1: changed=any([add(q) for q in comps])
 else:
  val,(q,unused)=nx.stoer_wagner(g)
  changed=val<2-1e-6 and add(q)
 save()
 if not changed:break
r0=row(np.arange(m),W)
for k in range(100):
 t=deadline-time.monotonic()
 if t<1:break
 z=milp(W,integrality=np.ones(m),bounds=Bounds(lb,ub),constraints=LinearConstraint(vstack([C,r0,*rows],format='csc'),[2.]*n+[-np.inf]+[2.]*len(rows),[2.]*n+[base-1]+[np.inf]*len(rows)),options={'time_limit':t,'mip_rel_gap':0})
 S['rounds']=k+1
 if z.status==2:S['status']='no_better_solver';break
 if z.x is None or np.max(np.abs(z.x-np.rint(z.x)))>1e-5:break
 F=[e for e,v in zip(E,z.x) if v>.5]; cost=sum(int(w) for w,v in zip(W,z.x) if v>.5)
 g=nx.Graph();g.add_nodes_from(range(n));g.add_edges_from(F)
 assert P.issubset(F) and all(v==2 for u,v in g.degree()) and cost<base
 K=list(nx.connected_components(g))
 if len(K)==1:S.update(status='gain',edges=F,delta=cost-base);break
 if 'first_disconnected' not in S: S['first_disconnected']=[cost,sorted(map(len,K))]
 assert any([add(q) for q in K])
 save()
def exact_branch():
 from scipy.sparse import hstack,eye
 # Elastic constraints guarantee an LP dual even when forced edges conflict.
 cuts0=list(map(set,cuts))
 if not cuts0:return None
 aux=2*n+len(cuts0)
 I=eye(n,format='csc');U=eye(len(cuts0),format='csc')
 E0=hstack([C,I,-I,coo_matrix((n,len(cuts0)))],format='csc')
 A0=hstack([-vstack(rows,format='csc'),coo_matrix((len(cuts0),2*n)),-U],format='csc')
 f=np.r_[W,np.full(aux,max(10000000,100*base))]
 boundary=time.monotonic()+min(90,max(0,deadline-time.monotonic()))
 D=1000000; checked=0
 f0=lb.astype(float);f1=ub.copy()
 tail=np.column_stack((np.zeros(aux),np.full(aux,np.inf)))
 crossed=[[j for j,q in enumerate(cuts0) if (u in q)!=(v in q)] for u,v in E]
 def rec(depth):
  nonlocal checked
  if time.monotonic()>boundary or checked>=192 or depth>=80:return None
  checked+=1
  t=time.monotonic()
  z=linprog(f,A_eq=E0,b_eq=2*np.ones(n),A_ub=A0,b_ub=-2*np.ones(len(cuts0)),bounds=np.vstack([np.column_stack((f0,f1)),tail]),method='highs',options={'time_limit':max(0.01,min(10,boundary-t))})
  if not z.success:return None
  y=[round(D*float(a)) for a in z.eqlin.marginals]
  l=[max(0,round(-D*float(a))) for a in z.ineqlin.marginals]
  k=2*(sum(y)+sum(l))
  for j,(u,v) in enumerate(E):
   r=int(W[j])*D-y[u]-y[v]-sum(l[i] for i in crossed[j])
   k+=r if f0[j] else 0 if not f1[j] else min(0,r)
  if k>D*(base-1):return [k,y,l]
  xx=z.x[:m]; ix=np.flatnonzero((f0==0)&(f1==1)&(xx>1e-8)&(xx<1-1e-8))
  if not len(ix):return None
  j=int(min(ix,key=lambda e:(abs(float(xx[e])-0.5),float(W[e]),int(e))))
  f1[j]=0; left=rec(depth+1);f1[j]=1
  if left is None:return None
  f0[j]=1; right=rec(depth+1);f0[j]=0
  if right is None:return None
  return [j,left,right,depth]
 d=rec(0)
 return None if d is None else dict(D=D,cuts=cuts,tree=d,nodes=checked)

if S['status']=='no_better_solver':
 save()
 proof=exact_branch()
 if proof is not None:S.update(status='branched_certified',branch=proof)
save()
