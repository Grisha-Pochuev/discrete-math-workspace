"""Reassemble an integer packet and derive a second edge-priority view."""
from pathlib import Path
import gzip,hashlib,struct,sys
def sha(x):return hashlib.sha256(x).hexdigest()
def build(p):
 paths=sorted(p.glob('d[0-9][0-9]'))
 assert [q.name for q in paths]==[f'd{i:02d}'for i in range(len(paths))]and paths
 B=gzip.decompress(b''.join(q.read_bytes()for q in paths))
 L=(p/'h').read_text().split()
 assert len(L)==2 and sha(B)==L[0]
 b=bytearray(B);magic,n,nf,ne,ns,nc,ref=struct.unpack_from('<6iq',b)
 assert magic==0x2432 and nc+nf==n and len(B)==32+8*nf+13*ne+4*ns*nc
 off=32+8*nf+12*ne; Z=gzip.decompress((p/'mask.gz').read_bytes())
 assert len(Z)%4==0
 idx=tuple(x for (x,)in struct.iter_unpack('<I',Z))
 assert idx==tuple(sorted(set(idx)))and all(x<ne and b[off+x] for x in idx)
 for i in range(ne):
  if b[off+i]:b[off+i]=2
 for j in idx:b[off+j]=1
 assert sha(b)==L[1]
 return B,b
if __name__=='__main__':
 p=Path(sys.argv[1]);o=Path(sys.argv[2])
 X,Y=build(p)
 for j,z in enumerate([X,Y]):(o/f'i{j}').write_bytes(z)
