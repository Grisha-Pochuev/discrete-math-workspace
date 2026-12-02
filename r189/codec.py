import struct
import numpy as np
DT=np.dtype([('u','<u2'),('v','<u2'),('z','<u4')])
def pack(z):
 F=np.asarray(z['fixed'],dtype='<u2').reshape(-1,2)
 E=np.asarray(z['edges'],dtype='int64').reshape(-1,7)
 assert E.shape[0]>0 and np.all(E[:,2]>=0) and np.all(E[:,2]<1<<28)
 assert all(p in (0,1) and w in (0,1) and a in (0,1) and b in (0,1) and a<=1 and b<=1 for p,w,a,b in E[:,3:7])
 a=np.empty(len(E),dtype=DT)
 a['u'],a['v']=E[:,0],E[:,1];a['z']=E[:,2]|(E[:,3]<<31)|(E[:,4]<<30)|(E[:,5]<<29)|(E[:,6]<<28)
 return struct.pack('<6I',z['n'],z['base'],z['delta'],z['seed'],len(F),len(E))+F.tobytes()+a.tobytes()
def unpack(data):
 n,b,d,s,f,e=struct.unpack_from('<6I',data)
 assert n<65536 and len(data)==24+4*f+8*e
 F=np.frombuffer(data,dtype='<u2',offset=24,count=2*f).reshape(-1,2)
 E=np.frombuffer(data,dtype=DT,offset=24+f*4)
 Z=E['z'].astype('int64')
 return dict(n=n,base=b,delta=d,seed=s,fixed=F.tolist(),edges=np.column_stack((E['u'],E['v'],Z&((1<<28)-1),Z>>31,(Z>>30)&1,(Z>>29)&1,(Z>>28)&1)).tolist())
