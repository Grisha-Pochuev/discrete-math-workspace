from itertools import product
rows=tuple(product((72,128,192),(12,20,28),(1,2,3)))
profiles=tuple(range(1296))
def row(epoch,lane,job,arm):
    assert 0<=lane<4 and 0<=job<20 and 0<=epoch<len(profiles)
    g,j=divmod(epoch,len(rows))
    dep,w,h=rows[(j*5+g*7)%len(rows)]
    if lane<2:arm=67861
    seed=1691909+104729*g+739*j
    return dict(depth=dep,width=w,gain=h,slot=lane%2,family=lane%2,scope=0,seed=seed,arm=arm,retain=False,dual=False)
