"""Round-to-round transport. Baseline remains immutable; only tied one-cycle children can be retained."""
from pathlib import Path
import array,struct,hashlib
assert array.array('i').itemsize==4 and array.array('q').itemsize==8
H=lambda b:hashlib.sha256(b).hexdigest()
def vec(t,b):
 a=array.array(t);a.frombytes(b);return a
class Bank:
 def __init__(self,path):
  self.raw=Path(path).read_bytes()
  self.magic,self.n,self.nf,self.ne,self.ns,self.nc,self.ref=struct.unpack_from('<6iq',self.raw)
  self.cutoff=32+8*self.nf+13*self.ne
  assert self.magic==0x2432 and len(self.raw)==self.cutoff+4*self.nc*self.ns
  m=self.n;f=32+8*self.nf;j=self.ne
  self.F=vec('i',self.raw[32:f]);self.u=vec('i',self.raw[f:f+4*j]);self.v=vec('i',self.raw[f+4*j:f+8*j]);self.W=vec('i',self.raw[f+8*j:f+12*j]);self.T=self.raw[f+12*j:f+13*j]
  self.E=array.array('q',(a*m+b for a,b in zip(self.u,self.v)))
  self.all=[vec('i',self.raw[self.cutoff+4*self.nc*i:self.cutoff+4*self.nc*(i+1)]) for i in range(self.ns)]
  self.base=set(self.all[0]);self.roots={i for i,k in enumerate(self.T) if k==1}
  assert len(self.roots)==30000 and self.roots<=self.base
 def make(self,slot,at):
  assert 0<slot<self.ns and len(at)==self.nc
  o=self.cutoff+4*self.nc*slot
  Path('test/bank.tmp').write_bytes(self.raw[:o]+at.tobytes()+self.raw[o+4*self.nc:])
 def idset(self,patch,parent,wide):
  from bisect import bisect_left
  z=vec('q',patch);k=len(z)//2
  assert 0<k<=192 and len(z)==2*k and len(set(z))==2*k
  aa=[bisect_left(self.E,w) for w in z];assert all(i<len(self.E) and self.E[i]==e for i,e in zip(aa,z))
  if not wide:assert not any(self.T[i]==2 for i in aa[k:])
  r,a=set(aa[:k]),set(aa[k:])
  assert r<=parent and not a&parent
  child=(parent-r)|a
  return child,sum(self.W[i] for i in a)-sum(self.W[i] for i in r)
 def verify(self,child):
  assert len(child)==self.nc
  a=array.array('i',[-1])*self.n;b=a[:]
  def join(x,y):
   assert x!=y and b[x]<0 and b[y]<0 and a[x]!=y and a[y]!=x
   if a[x]<0:a[x]=y
   else:b[x]=y
   if a[y]<0:a[y]=x
   else:b[y]=x
  for j in range(0,len(self.F),2):join(self.F[j],self.F[j+1])
  for j in child:join(self.u[j],self.v[j])
  q=0;t=a[0];seen=bytearray(self.n)
  for _ in range(self.n):
   assert not seen[q] and a[q]>=0 and b[q]>=0 and t in (a[q],b[q])
   seen[q]=1;p,q=q,b[q] if t==a[q] else a[q];t=p
  assert q==0 and all(seen)
 def updated(self,slot,v,out):
  o=self.cutoff+4*self.nc*slot
  p=Path(out);tmp=p.with_suffix('.tmp')
  tmp.write_bytes(self.raw[:o]+v.tobytes()+self.raw[o+4*self.nc:]);tmp.replace(p)
