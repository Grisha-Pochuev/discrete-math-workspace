from solve import solve
from itertools import permutations, combinations
import random
rng=random.Random(274)
n=7
A=list(combinations(range(n),2))
F={p:i for i,p in enumerate(A)}
def matching(U):
 if not U:yield [];return
 a=U[0]
 for b in U[1:]:
  for other in matching([j for j in U if j not in (a,b)]):
   yield [(a,b)]+other
for trial in range(12):
 c={p:rng.randrange(2,20)for p in A}
 e={p:rng.randrange(-12,23)for p in A}
 base=rng.randint(10,55)
 D=dict(n=n,base=base,normal=[[*p,c[p]]for p in A],special=[[*p,e[p]]for p in A])
 want=[False]*4
 for V in combinations(range(n),3):
  W=[j for j in range(n)if j not in V]
  for p,q in matching(W):
   top=sum(c[u]for u in combinations(V,2))+c[p]+e[p]+c[q]+e[q]
   for r in combinations(V,2):
    if top-c[r]+e[r]>=base:continue
    mode=sum(F[u]%2 for u in (p,q,r))
    want[mode]=True
 obs=[solve(D,k,3)['status']=='candidate_found' for k in range(4)]
 assert obs==want,(trial,obs,want)
print('48 independent enumeration comparisons passed')
