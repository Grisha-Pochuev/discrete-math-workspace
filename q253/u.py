from pathlib import Path
import sys,gzip,hashlib,struct
p=Path(sys.argv[1]);o=Path(sys.argv[2]);o.mkdir(exist_ok=True)
H=lambda x:hashlib.sha256(x).hexdigest()
raw=(p/'h').read_text().splitlines();n,h,c=raw[0].split()
body=gzip.decompress(b''.join((p/f'g{i:02d}').read_bytes() for i in range(int(n))))
m=(p/'c').read_bytes()
assert H(body)==h and H(m)==c
magic,v,nf,ne,ns,nc,ref=struct.unpack_from('<6iq',body)
assert magic==0x2432 and v==nf+nc and len(body)==32+8*nf+13*ne and ns==11
assert 0<len(m)//4<=ne
for line in raw[1:]:
 a,sha,n=line.split();assert a in ('a','b')
 seed=gzip.decompress(b''.join((p/f'{a}s{i:02d}').read_bytes() for i in range(int(n))))
 assert len(seed)==4*ns*nc
 q=body+seed;assert H(q)==sha
 (o/a).write_bytes(q)
