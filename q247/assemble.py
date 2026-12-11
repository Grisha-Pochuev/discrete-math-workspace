from pathlib import Path
import zlib,hashlib,sys
d=Path(sys.argv[1]);q=b''.join(p.read_bytes()for p in sorted(d.glob('d[0-9][0-9]')));v=zlib.decompress(q)
assert hashlib.sha256(v).hexdigest()==(d/'SH').read_text().strip()
Path(sys.argv[2]).write_bytes(v)
