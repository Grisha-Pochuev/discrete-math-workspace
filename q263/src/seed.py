import array,hashlib,json,struct
from pathlib import Path
from v import Bank
a=Path('in/u0')
B=Bank(a)
s=json.loads(Path('src/s1.json').read_text())
raw=array.array('q',s['patch']).tobytes()
assert hashlib.sha256(raw).hexdigest()=='3b05ff8837adf7f113e40d31ff341937cb42922fd62aabf988b5f5f8a14a5d70'
assert len(raw)==320
p,g=B.idset(raw,B.base,False)
assert g==s['gap']==5
B.verify(p)
b=bytearray(B.raw)
struct.pack_into('<i',b,16,3)
b.extend(array.array('i',sorted(p)).tobytes())
assert hashlib.sha256(b).hexdigest()=='fadbdd98a1826658a7a92c3a718b3d06028e6e1bc0159a1fe786427f128bb13f'
Path('in/u1').write_bytes(b)
print('s1',hashlib.sha256(b).hexdigest(),len(p),g,len(B.roots-p))
