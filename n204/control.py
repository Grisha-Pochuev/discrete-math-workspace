from solve import solve
from itertools import permutations, combinations
import random
rng=random.Random(274)
n=6
A=list(combinations(range(n),2))
F={p:i for i,p in enumerate(A)}
for trial in range(8):
 c={p:rng.randrange(2,20)for p in A}
 e={p:rng.randrange(-12,23)for p in A}
 base=rng.randint(10,55)
 D=dict(n=n,base=base,normal=[[*p,c[p]]for p in A],special=[[*p,e[p]]for p in A])
 want=[False]*4
 for Q in permutations(range(1,n)):
  R=(0,)+Q
  E=[tuple(sorted(p))for p in zip(R,R[1:]+R[:1])]
  S=sum(c[p]for p in E)
  for p,q in combinations(E,2):
   if set(p)&set(q) or S-c[p]-c[q]+e[p]+e[q]>=base:continue
   a,b=sorted((F[p],F[q]))
   mode=a%2 if (a-b)%2==0 else 2+a%2
   want[mode]=True
 obs=[solve(D,k,3)['status']=='candidate_found' for k in range(4)]
 assert obs==want,(trial,obs,want)
print('32 independent enumeration comparisons passed')
