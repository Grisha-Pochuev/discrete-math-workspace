from solve import solve
from itertools import permutations, combinations
import random
rng=random.Random(274)
n=6
A=list(combinations(range(n),2))
F={p:i for i,p in enumerate(A)}
def part(U):
    for Q in permutations(U[1:]):
        R=(U[0],)+Q
        if len(R)==2:
            p=tuple(R)
            yield p,c[p]+e[p]
            continue
        E=[tuple(sorted(p))for p in zip(R,R[1:]+R[:1])]
        S=sum(c[p]for p in E)
        for p in E:yield p,S-c[p]+e[p]
for trial in range(10):
 c={p:rng.randrange(2,20)for p in A}
 e={p:rng.randrange(-12,23)for p in A}
 base=rng.randint(10,55)
 D=dict(n=n,base=base,normal=[[*p,c[p]]for p in A],special=[[*p,e[p]]for p in A])
 want=[False]*4
 for k in range(2,n-1):
  for S in combinations(range(n),k):
   if 0 not in S:continue
   T=tuple(x for x in range(n)if x not in S)
   for p,z in part(S):
    for q,t in part(T):
     if z+t>=base:continue
     a,b=sorted((F[p],F[q]))
     mode=a%2 if (a-b)%2==0 else 2+a%2
     want[mode]=True
 obs=[solve(D,k,3)['status']=='candidate_found' for k in range(4)]
 assert obs==want,(trial,obs,want)
print('40 independent enumeration comparisons passed')
