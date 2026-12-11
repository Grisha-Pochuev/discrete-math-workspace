from pathlib import Path
import zlib,struct,hashlib,sys
D=Path(sys.argv[1])
p=(D/'SH').read_text().splitlines();shape=tuple(map(int,p[0].split()))
v=zlib.decompress(b''.join(f.read_bytes()for f in sorted(D.glob('d[0-9][0-9][0-9]'))))
_,n,nf,ne,ns,k,_=shape
blocks=(2*nf,ne,ne,ne,ne,*([k]*ns));i=0
out=bytearray(struct.pack('<6iq',*shape))
for j,a in enumerate(blocks):
 if j==4:
  out+=v[i:i+a];i+=a
 else:
  z=bytearray(4*a)
  for b in range(4):
   z[b::4]=v[i:i+a];i+=a
  out+=z
assert i==len(v) and hashlib.sha256(out).hexdigest()==p[1]
Path(sys.argv[2]).write_bytes(out)
