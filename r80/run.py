import argparse,base64,lzma,hashlib,json
from pathlib import Path
from collections import Counter
def solve(task):
 n=task["n"]; ed=task["graph"];deg=Counter(x for e in ed for x in e)
 assert len(ed)==n and all(deg[i]==2 for i in range(n))
 p=list(range(n))
 def root(i):
  while p[i]!=i:p[i]=p[p[i]];i=p[i]
  return i
 def merge(i,j):
  a,b=root(i),root(j)
  if a==b:return False
  p[a]=b;return True
 for a,b in ed:merge(a,b)
 c=len({root(i) for i in range(n)})
 q=[]
 for i,a,b in task["free"]:
  if merge(a,b):q.append(i)
 components=len({root(i) for i in range(n)})
 result=dict(case=task["i"],delta=task["delta"],initial=c,final_blocks=components)
 if components==1:
  assert len(q)==c-1
  result.update(connected=True,active=sorted(q+task["forced"]))
 else:result["connected"]=False
 return result
p=argparse.ArgumentParser();p.add_argument('--part',type=int,choices=range(4),required=True);p.add_argument('--budget',type=int,default=20400);p.add_argument('--smoke',action='store_true');a=p.parse_args()
src=Path(__file__).with_name(f's{a.part}.dat').read_bytes().strip()
data=json.loads(lzma.decompress(base64.b85decode(src)))
rows=[solve(x) for x in (data[:1] if a.smoke else data)]
Path('summary.json').write_text(json.dumps(dict(part=a.part,sha256=hashlib.sha256(src).hexdigest(),rows=rows),separators=(',',':'))+'\n')
print(len(rows),sum(x['connected'] for x in rows),flush=True)
