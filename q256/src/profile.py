"""Balanced crossed profiles; same choices between algorithm arms."""
from math import gcd
SLOTS=14
EPOCHS=168
def row(epoch,lane):
 assert 0<=lane<4 and 0<=epoch<EPOCHS
 g,j=divmod(epoch,SLOTS)
 q=(j*5+g*3)%SLOTS
 return dict(depth=(96,192)[(q+g)%2],width=(10,14,18,24)[(q+g)%4],gain=1+(q+g)%3,
             slot=q+1 if lane>=2 else 0,seed=6401273+104729*g+739*j,
             arm=2325+(128 if lane%2 else 0))
profiles=tuple(range(EPOCHS))
