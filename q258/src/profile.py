from itertools import product
rows=tuple(product((72,128,192),(12,20,28),(1,2,3)))
profiles=tuple(range(1296))
flags=(0,65536,32768,98304)
def row(epoch,lane):
 assert 0<=lane<4 and 0<=epoch<len(profiles)
 g,j=divmod(epoch,len(rows))
 dep,w,h=rows[(j*5+g*7)%len(rows)]
 return dict(depth=dep,width=w,gain=h,slot=0,scope=0,seed=9199013+104729*g+739*j,
             arm=2325+flags[lane])
