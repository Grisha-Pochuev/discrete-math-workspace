import numpy as np,struct
from codec import pack,unpack
def encode(z):
 q=pack(z);M=z['cuts'];n=len(M)
 assert all(len(s)>=2 and sorted(set(s))==s and max(s)<z['n'] for s in M)
 v=np.asarray([n]+[len(s)for s in M]+[x for s in M for x in s],dtype='<u2')
 return q+v.tobytes()
def decode(raw):
 n,b,d,s,f,e=struct.unpack_from('<6I',raw)
 L=24+4*f+8*e
 z=unpack(raw[:L]);v=np.frombuffer(raw[L:],dtype='<u2').astype('int64').tolist()
 P=v[0];sz=v[1:1+P];i=1+P;M=[]
 for k in sz:M.append(v[i:i+k]);i+=k
 assert i==len(v) and all(2<=len(s)<n and sorted(set(s))==s and max(s)<n for s in M)
 z['cuts']=M
 return z
