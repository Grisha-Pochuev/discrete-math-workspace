from pathlib import Path
import sys,gzip,hashlib,struct
p=Path(sys.argv[1]);o=Path(sys.argv[2]);o.mkdir(exist_ok=True)
H=lambda x:hashlib.sha256(x).hexdigest()
for s in (p/'h').read_text().splitlines():
 a,h,c,n=s.split();assert a in ('a','b')
 q=gzip.decompress(b''.join((p/f'{a}{i:02d}').read_bytes() for i in range(int(n))))
 m=(p/(a+'c')).read_bytes()
 assert H(q)==h and H(m)==c
 magic,v,nf,ne,ns,nc,ref=struct.unpack_from('<6iq',q)
 assert magic==0x2432 and v==nf+nc and len(q)==32+8*nf+13*ne+4*ns*nc and ns==11
 assert 0<len(m)//4<=ne
 (o/a).write_bytes(q)
