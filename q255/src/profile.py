"""Balanced profile registry for matched local pilot lanes."""
from itertools import product
p=list(product((84,192),(8,12,16,24),(1,2,3)))
profiles=[]
# First pass pairs near and general starts with the same depth, width and seed.
for repeat in range(12):
 for i in range(len(p)):
  index=(i*5+repeat*7)%len(p)
  depth,width,gain=p[index]
  slot=3+(i+repeat*5)%12
  seed=90329+65537*repeat+389*i
  for portal in (repeat%2,1-(repeat%2)):
   profiles.append((depth,width,gain,slot,seed,portal))
assert len(set(profiles))==len(profiles)==576
def row(epoch,lane):
 d,w,g,s,seed,portal=profiles[epoch]
 assert 0<=lane<4
 arm=(21 if lane%2==0 else 2325)+4096*portal
 return dict(depth=d,width=w,gain=g,slot=s if lane>=2 else 0,seed=seed,portal=portal,arm=arm)
