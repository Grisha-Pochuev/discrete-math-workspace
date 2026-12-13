from itertools import product
rows=tuple(product((96,192),(12,20,28),(1,2,3)))
profiles=tuple(range(1296))
def row(epoch,lane):
 assert 0<=lane<4 and 0<=epoch<len(profiles)
 g,j=divmod(epoch,len(rows))
 dep,w,h=rows[(j*5+g*7)%len(rows)]
 return dict(depth=dep,width=w,gain=h,slot=0,scope=lane//2,seed=7230479+104729*g+739*j,
             arm=2325+(128 if lane%2 else 0))
