from itertools import product
rows=tuple(product((72,128,192),(12,20,28),(1,2,3)))
profiles=tuple(range(1296))
def row(epoch,lane,job,arm):
    assert 0<=lane<4 and 0<=job<20 and 0<=epoch<len(profiles)
    g,j=divmod(epoch,len(rows))
    dep,w,h=rows[(j*5+g*7)%len(rows)]
    seed=1063909+104729*g+739*j
    family=0 if lane%2==0 else 1+(job+epoch//4)%5
    return dict(depth=dep,width=w,gain=h,slot=family, family=family,scope=0,seed=seed,arm=arm,retain=False,dual=lane>=2)
