from solve import solve
from itertools import permutations, combinations, product
import random
rng=random.Random(274)
n=6
A=list(combinations(range(n),2))
F={p:i for i,p in enumerate(A)}
def part(U):
 for Q in permutations(U[1:]):
  R=(U[0],)+Q
  E=[tuple(sorted(p))for p in zip(R,R[1:]+R[:1])]
  if len(R)!=2:yield E
  else:yield [E[0],E[0]]
for trial in range(10):
 c={p:rng.randrange(2,20)for p in A}
 e={p:rng.randrange(-12,23)for p in A}
 base=rng.randint(10,55)
 D=dict(n=n,base=base,normal=[[*p,c[p]]for p in A],special=[[*p,e[p]]for p in A])
 want=[False]*4
 layouts=[(tuple(range(n)),)]
 for k in range(2,n-1):
  for S in combinations(range(n),k):
   if 0 in S:layouts.append((S,tuple(x for x in range(n)if x not in S)))
 for s in layouts:
  for cycles in product(*(part(v)for v in s)):
   E=sum(cycles,[]);S=sum(c[p]for p in E)
   for Q in combinations(range(len(E)),3):
    marked=[E[i]for i in Q]
    if len(set(j for pair in marked for j in pair))!=6:continue
    M=set(marked)
    if any(not (M&set(r)) for r in cycles):continue
    if S+sum(e[p]-c[p]for p in marked)>=base:continue
    mode=sum(F[p]%2 for p in marked)
    want[mode]=True
 obs=[solve(D,k,3)['status']=='candidate_found' for k in range(4)]
 assert obs==want,(trial,obs,want)
print('40 independent enumeration comparisons passed')
