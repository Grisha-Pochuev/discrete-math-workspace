from pathlib import Path
import hashlib,struct,json,sys
def sha(f):
 with open(f,'rb')as p:return hashlib.file_digest(p,'sha256').hexdigest()
def patch(input,overlay,output):
 Q=json.loads(Path(overlay).read_text());source=Path(input)
 assert sha(source)==Q['source']
 O=Path(output);tmp=O.with_suffix('.tmp')
 with source.open('rb')as f:
  h=list(struct.unpack('<6iq',f.read(32)));n,nf,ne,ns,nc=h[1:6]
  assert 0<ns<=16 and 0<len(Q['extra'])<=16-ns
  f.seek(32+8*nf+13*ne);z=struct.unpack('<'+'i'*nc,f.read(4*nc))
  assert len(set(z))==len(z)and min(z)>=0 and max(z)<ne
  base=set(z)
  h[4]+=len(Q['extra'])
  with tmp.open('wb')as g:
   g.write(struct.pack('<6iq',*h));f.seek(32)
   while b:=f.read(262144):g.write(b)
   for r,a in Q['extra']:
    assert len(set(r))==len(set(a))==len(r)==len(a)>0
    assert (set(r)<=base)and not set(a)&base and min(a)>=0 and max(a)<ne
    q=sorted(base-set(r)|set(a));assert len(q)==nc
    g.write(struct.pack('<'+'i'*nc,*q))
 assert sha(tmp)==Q['verify']
 tmp.replace(O)
if __name__=='__main__':patch(*sys.argv[1:])
