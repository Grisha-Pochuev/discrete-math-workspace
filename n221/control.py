from itertools import permutations,combinations
from random import Random
from check import solve
rng=Random(220);n=8;V=list(range(n));A=set(combinations(V,2))
def ring(p):
    return {tuple(sorted(e)) for e in zip(p,p[1:]+p[:1])}
base=ring(V)
cycles=[ring([0]+list(p)) for p in permutations(V[1:]) if p[0]<p[-1]]
N=0;positive=0;distinct_positive=0
for t in range(10):
    F=set(sorted(base)[:t%3])
    pot=[rng.randint(0,31) for _ in V]
    cost={k:rng.randint(1,21)+pot[k[0]]+pot[k[1]] for k in A}
    novel=({k for k in A-base if rng.random()<.57} if t%2 else A-base)
    z=dict(n=n,base=sum(cost[i] for i in base-F),seed=t,fixed=sorted(map(list,F)),
           edges=[[*k,cost[k],(1 if k in base else 2 if k in novel else 0)] for k in sorted(A-F)])
    for mode,(l,h) in enumerate([(0,0),(1,2),(3,6),(7,len(novel))]):
        c=[sum(cost[i] for i in K-F) for K in cycles if F<=K and l<=len(K&novel)<=h]
        d=min(c,default=float('inf'))
        r,w=solve(z,mode,12)
        exp=d<z['base']
        assert exp==(w is not None),(t,mode,d,z,r)
        if w is not None:
            assert w['cost']==d and w['model_minimal'],(t,mode,d,w)
            positive+=1
        else:
            assert r['state'] in ('Infeasible','Empty'),r
        exact=min((sum(cost[i] for i in K-F) for K in cycles if K!=base and F<=K and l<=len(K&novel)<=h),default=float('inf'))
        rd,wd=solve(z,mode,12,cap=z['base']+12,distinct=True)
        assert (wd is not None)==(exact<=z['base']+12),(t,mode,exact,rd)
        if wd is not None:
            assert wd['cost']==exact and wd['model_minimal'],(t,mode,exact,wd)
            distinct_positive+=1
        else:
            assert rd['state'] in ('Infeasible','Empty'),rd
        N+=1
print('exact controls',2*N,positive,distinct_positive)
