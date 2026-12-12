from array import array
from pathlib import Path
import json,struct,sys,hashlib
def readpack(p):return Path(p).read_bytes()
def sha(b):return hashlib.sha256(b).hexdigest()
raw,dest,overlay=sys.argv[1:]
P=Path(raw);D=Path(dest);D.mkdir(exist_ok=True,parents=True)
x=json.loads(Path(overlay).read_bytes())
for n in 'ab':
 b=readpack(P/n)
 a,nv,nf,ne,ns,nc,ref=struct.unpack_from('<6iq',b)
 assert (a,nv,nf,ne,ns,nc,ref)==(0x2432,273899,4051,3103039,11,269848,40748542)
 size=32+8*nf+13*ne
 assert sha(b[:size])==x['graph'] and sha(b)==x['inputs'][n]
 src=array('i');src.frombytes(b[size:size+4*nc]); S=set(src)
 C=array('i');C.frombytes(b[32+8*nf+8*ne:32+8*nf+12*ne])
 appended=[]
 for j in x['starts']:
  R=set(j['r']);A=set(j['a'])
  assert len(R)==len(A)==len(j['r'])==len(j['a']) and R<=S and not A&S and all(0<=i<ne for i in A)
  u=sorted((S-R)|A)
  assert len(u)==nc and sum(C[i]for i in u)==ref
  appended.append(array('i',u).tobytes())
 # Never change the existing graph body or its fixed edges/weights.
 v=bytearray(b);struct.pack_into('<i',v,16,ns+len(appended));v.extend(b''.join(appended))
 assert sha(v)==x['outputs'][n]
 (D/n).write_bytes(v)
