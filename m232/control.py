from itertools import permutations,combinations
from random import Random
from reference_check import solve
rng=Random(223); n=8; V=list(range(n)); E=set(combinations(V,2))
def ring(p):return {tuple(sorted(e)) for e in zip(p,p[1:]+p[:1])}
base=ring(V); cyc=[ring([0]+list(p)) for p in permutations(V[1:]) if p[0]<p[-1]]
N=0;ok=0; r_ok=0
for t in range(16):
 F=set(sorted(base)[:t%3]); pot=[rng.randint(0,20) for _ in V]
 cost={k:rng.randint(1,21)+pot[k[0]]+pot[k[1]] for k in E}
 marked=set(rng.sample(sorted(E-base),3+t%8))
 Z=dict(n=n,base=sum(cost[i] for i in base-F),seed=t,delta=t%3,fixed=sorted(map(list,F)),
   edges=[[*k,cost[k],1 if k in base else 2 if k in marked else 0] for k in sorted(E-F)])
 for m in range(4):
  lo,hi=((0,0),(1,1),(2,2),(3,len(marked)))[m]
  def eligible(K):return F<=K and lo<=len(K&marked)<=hi
  D=[sum(cost[i] for i in K-F) for K in cyc if eligible(K)]
  d=min(D,default=float('inf')); r,v=solve(Z,m,20); exp=d<Z['base']-Z['delta']
  assert (v is not None)==exp,(t,m,d,r)
  if v:assert v['cost']==d and v['model_minimal']; ok+=1
  else: assert r['state'] in ('Infeasible','Empty'),r
  d=min((sum(cost[i] for i in K-F) for K in cyc if K!=base and eligible(K)),default=float('inf'))
  r,v=solve(Z,m,20,cap=Z['base']-Z['delta']+12,distinct=True)
  assert (v is not None)==(d<=Z['base']-Z['delta']+12),(t,m,d,r)
  if v:assert v['cost']==d and v['model_minimal'];r_ok+=1
  else:assert r['state'] in ('Infeasible','Empty'),r
  N+=1
print('exact controls',2*N,ok,r_ok)
