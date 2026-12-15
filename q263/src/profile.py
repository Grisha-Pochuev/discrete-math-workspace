from itertools import product
rows=tuple(product((72,128,192),(12,20,28),(1,2,3)))
profiles=tuple(range(1296))
def row(epoch,lane,job,arm):
    assert 0<=lane<4 and 0<=job<20 and 0<=epoch<len(profiles)
    g,j=divmod(epoch,len(rows))
    dep,w,h=rows[(j*5+g*7)%len(rows)]
    seed=1992193+104729*g+739*j
    slot=min(lane,2)
    return dict(depth=dep,width=w,gain=h,slot=slot,family=slot,rootPolicy=0,noRestore=lane==3,seedGap=5 if slot==2 else 0,scope=0,seed=seed,arm=arm,retain=False,dual=False)
