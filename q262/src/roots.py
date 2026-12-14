"""Select a second, disjoint, equal-sized set by two-ended residual price."""
from pathlib import Path
from v import Bank
from heapq import nsmallest
import json, hashlib, array
B=Bank('in/u0')
both=B.base & set(B.all[1])
w=B.W;u=B.u;v=B.v
INF=100000000
m=[-1]*B.n
for i in B.base:
 a,b=u[i],v[i];m[a]=max(m[a],w[i]);m[b]=max(m[b],w[i])
first=[INF]*B.n;second=first[:];arg=[-1]*B.n
def add(a,b,c):
 z=c-m[b]
 if z<first[a]:
  second[a]=first[a];first[a]=z;arg[a]=b
 elif z<second[a]:
  second[a]=z
for j,(a,b,c) in enumerate(zip(u,v,w)):
 if B.T[j]!=2 and j not in B.base and m[a]>=0 and m[b]>=0:
  add(a,b,c);add(b,a,c)
def quality(i):
 a,b=u[i],v[i];fa,fb=first[a],first[b]
 q=fa+fb if arg[a]!=arg[b] else min(fa+second[b],fb+second[a])
 return q-w[i],max(fa,fb),-w[i],i
pool=both-B.roots
alt=sorted(nsmallest(30000,pool,key=quality))
assert len(alt)==30000 and not B.roots.intersection(alt)
raw=array.array('i',alt).tobytes();p=Path('in/root2.bin');p.write_bytes(raw)
doc=dict(count=len(alt),eligible=len(pool),old=len(B.roots),intersection=0,physicalPresentBoth=len(alt),
 sha256=hashlib.sha256(raw).hexdigest(),ratingRange=[min(quality(j)[0] for j in alt),max(quality(j)[0] for j in alt)])
Path('out/root2.json').write_text(json.dumps(doc)+'\n');print(doc,flush=True)
