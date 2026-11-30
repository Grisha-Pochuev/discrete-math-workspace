import hashlib,itertools,json,sys
from pathlib import Path
def match(s):
 if not s:yield ();return
 a,*rest=s
 for b in rest:
  for m in match([z for z in rest if z!=b]):yield ((a,b),)+m
def mate(m):
 return {a:b for x,y in m for a,b in ((x,y),(y,x))}
outside=mate(((1,2),(3,4),(0,5)))
P=[]
for m in match(list(range(6))):
 if any(a%2==0 and b==a+1 for a,b in m):continue
 N=mate(m); q=outside[N[0]]
 if q!=0 and outside[N[q]]!=0:P.append(m)
assert len(P)==4
def solve(z):
 E=z['edges']; n=z['n']; A=set(z['anchors']); F=z['costs']
 assert len(F)==n*(n-1)//2
 def w(a,b):
  if a>b:a,b=b,a
  return F[a*(2*n-a-1)//2+b-a-1]
 old=[w(*e) for e in E]; c=0; best=None; hit=[]
 for a in sorted(A):
  for b,h in itertools.combinations(range(len(E)),2):
   if b==a or h==a or (b in A and b<a) or (h in A and h<a):continue
   I=sorted((a,b,h)); J=sum((E[i] for i in I),[])
   if len(set(J))!=6:continue
   r=sum(old[i] for i in I);c+=1
   W=[sum(w(J[x],J[y]) for x,y in m)-r for m in P]
   for j,d in enumerate(W):
    if best is None or d<best:best=d; hit=[]
    if d==best:hit.append([I,P[j]])
 return dict(models=c,best=best,witnesses=hit)
if __name__=='__main__':
 f=Path(sys.argv[1]); dat=f.read_bytes(); out=solve(json.loads(dat))
 out.update(part=int(sys.argv[2]),sha256=hashlib.sha256(dat).hexdigest())
 Path('summary.json').write_text(json.dumps(out,separators=(',',':')))
