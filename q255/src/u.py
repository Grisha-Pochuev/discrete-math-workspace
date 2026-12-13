"""Reconstruct pinned numeric input from checked chunks. Standard library only."""
import array,hashlib,json,math,sys,struct,zlib
from pathlib import Path
assert sys.byteorder=='little'
root,out,cfg=map(Path,sys.argv[1:])
cfg=json.loads(cfg.read_text())
assert cfg['format']==1 and 0<cfg['rawBytes']<=100000000
H=lambda a:hashlib.sha256(a).hexdigest()
part=[]
for i,c in enumerate(cfg['chunks']):
 assert c['name']==f'k{i:02d}' and 0<c['bytes']<=450000
 a=(root/c['name']).read_bytes()
 assert len(a)==c['bytes'] and H(a)==c['sha256'];part.append(a)
a=b''.join(part)
assert len(a)==cfg['encodedBytes'] and H(a)==cfg['encodedSHA256']
z=zlib.decompressobj()
b=z.decompress(a,cfg['rawBytes']+1000000)
assert z.eof and not z.unused_data and not z.unconsumed_tail
magic,N,nf,ne,ns,nc,ref=struct.unpack_from('<6iq',b)
assert magic==0x2432 and 0<N<=1000000 and 1<=ns<=16 and 0<=nf<N and 0<nc and nf+nc==N and nc<=ne<=4000000
pos=32+8*nf
out.parent.mkdir(parents=True,exist_ok=True)
tmp=out.with_suffix('.tmp')
with tmp.open('wb') as f:
 f.write(b[:pos])
 gap=array.array('I');gap.frombytes(b[pos:pos+4*ne]);assert len(gap)==ne
 pos+=4*ne
 u,v=array.array('i'),array.array('i')
 key=0
 for d in gap:
  key+=d
  a,c=divmod(key,N)
  assert 0<=a<c<N
  u.append(a);v.append(c)
 u.tofile(f);v.tofile(f)
 f.write(b[pos:pos+5*ne]);pos+=5*ne
 arr=array.array('i');arr.frombytes(b[pos:pos+4*nc]);assert len(arr)==nc
 pos+=4*nc
 k=0
 for i in range(len(arr)):
  k+=arr[i];arr[i]=k
 assert 0<=arr[0] and arr[-1]<ne and all(arr[j]<arr[j+1]for j in range(len(arr)-1))
 arr.tofile(f);base=set(arr)
 for slot in range(1,ns):
  n=struct.unpack_from('<I',b,pos)[0];pos+=4
  assert n<=nc
  l,r=array.array('i'),array.array('i')
  l.frombytes(b[pos:pos+4*n]);r.frombytes(b[pos+4*n:pos+8*n]);pos+=8*n
  assert len(set(l))==len(set(r))==n and set(l)<=base and not(base&set(r))
  assert all(0<=q<ne for q in r)
  ch=(base-set(l))|set(r);assert len(ch)==nc
  array.array('i',sorted(ch)).tofile(f)
assert pos==len(b) and tmp.stat().st_size==cfg['rawBytes'] and H(tmp.read_bytes())==cfg['sha256']
tmp.replace(out)
