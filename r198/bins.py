import numpy as np,struct
from codec import pack,unpack
def encode(z):
 old=pack(z);v=np.asarray(z['res'])
 assert len(v)==len(z['edges']) and np.all(v>=-2048) and np.all(v<=2047)
 return old+v.astype('<i2').tobytes()
def decode(raw):
 n,b,d,s,f,e=struct.unpack_from('<6I',raw)
 L=24+4*f+8*e
 assert len(raw)==L+2*e
 z=unpack(raw[:L]);z['res']=np.frombuffer(raw[L:],dtype='<i2').astype('int64').tolist()
 assert all(-2048<=x<=2047 for x in z['res'])
 return z
