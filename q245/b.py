import sys,struct,json,hashlib
from array import array
from pathlib import Path
def build(src,patch,dst):
 f=Path(src).read_bytes();D=json.loads(Path(patch).read_bytes())
 h,n,nf,ne,ns,nc,ref=struct.unpack('<6iq',f[:32]);assert h==0x2432 and ns+len(D)<=16 and ns>=2
 i=32+8*nf+13*ne;assert len(f)==i+4*nc*ns
 row=array('i');row.frombytes(f[i:i+4*nc]);assert sys.byteorder=='little'
 ss=set(row);assert len(ss)==len(row)==nc
 out=Path(dst)
 with out.open('wb')as o:
  o.write(struct.pack('<6iq',h,n,nf,ne,ns+len(D),nc,ref));o.write(f[32:])
  for rm,ad in D:
   x=set(rm);y=set(ad)
   assert len(x)==len(rm)==len(y)==len(ad) and x<=ss and not y&ss and all(0<=v<ne for v in y)
   z=array('i',sorted((ss-x)|y));assert len(z)==nc;z.tofile(o)
 return hashlib.file_digest(out.open('rb'),'sha256').hexdigest()
if __name__=='__main__':print(build(*sys.argv[1:]))
