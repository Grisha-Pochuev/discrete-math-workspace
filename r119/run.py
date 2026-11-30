import hashlib,json,sys,time
from pathlib import Path
import numpy as np
from scipy.optimize import milp, Bounds, LinearConstraint
from scipy.sparse import coo_matrix
from itertools import combinations
def solve(model,sec):
 n=model['n']; W=[[0]*n for _ in range(n)]; a=iter(model['costs'])
 for u,v in combinations(range(n),2):W[u][v]=W[v][u]=next(a)
 assert next(a,None) is None
 ext={tuple(sorted(x)) for x in model['ext']}
 E=list(combinations(range(len(W)),2)); n=len(W); m=len(E)
 c=np.array([0 if e in ext else W[e[0]][e[1]] for e in E],float)
 lb=np.array([float(e in ext) for e in E]); ub=np.ones(m)
 degree=[[i for i,e in enumerate(E) if j in e] for j in range(n)]
 base=model['base']; best=base
 bestE=sorted(ext|{tuple(x) for x in model['initial']})
 rows=degree+[list(range(m))]; vals=[[1]*len(a) for a in degree]+[c.tolist()]
 lo=[2]*n+[-np.inf]; hi=[2]*n+[base-1]; cuts=set()
 t0=time.monotonic(); bound=None; outcome='time'; count=0
 while time.monotonic()-t0<sec:
  rr=[i for i,a in enumerate(rows) for _ in a]; cc=[x for a in rows for x in a]; vv=[v for a in vals for v in a]
  A=coo_matrix((vv,(rr,cc)),shape=(len(rows),m)).tocsc()
  z=milp(c,integrality=np.ones(m),bounds=Bounds(lb,ub),constraints=LinearConstraint(A,lo,hi),options={'time_limit':max(.1,sec-(time.monotonic()-t0)),'mip_rel_gap':0})
  count+=1
  if z.status==2:outcome='no_better' if best==base else 'optimal';break
  b=getattr(z,'mip_dual_bound',None)
  if b is not None and np.isfinite(b):bound=float(b)
  if z.x is None:break
  if np.max(np.abs(z.x-np.rint(z.x)))>1e-5:break
  F=[e for i,e in enumerate(E) if z.x[i]>.5]
  G=[[] for _ in range(n)]
  for u,v in F:G[u].append(v);G[v].append(u)
  assert all(len(a)==2 for a in G) and ext.issubset(F)
  todo=set(range(n));parts=[]
  while todo:
   a=todo.pop(); bag={a}; que=[a]
   for u in que:
    for v in G[u]:
     if v in todo:todo.remove(v);bag.add(v);que.append(v)
   parts.append(bag)
  if len(parts)==1:
   val=sum(W[u][v] for u,v in F if (u,v) not in ext)
   assert val<best
   best=val;bestE=F
   if z.status==0:outcome='optimal';break
   hi[n]=best-1
  else:
   for g in parts:
    key=tuple(sorted(g)); rev=tuple(i for i in range(n) if i not in g); key=min(key,rev)
    if key in cuts:continue
    cuts.add(key); ix=[i for i,(u,v) in enumerate(E) if (u in g)!=(v in g)]
    rows.append(ix);vals.append([1]*len(ix));lo.append(2);hi.append(np.inf)
 return dict(case=model['case'],base=base,best=best,edges=bestE,outcome=outcome,cut_count=len(cuts),last_relaxation_bound=bound,solves=count,seconds=round(time.monotonic()-t0,3))
if __name__=='__main__':
 f=Path(sys.argv[1]); raw=f.read_bytes(); sec=int(sys.argv[3]); out=[]
 for a in json.loads(raw):
  row=solve(a,sec);out.append(row); print(a['case'],row['outcome'],row['best']-row['base'],row['seconds'],flush=True)
  Path('summary.json').write_text(json.dumps(dict(part=int(sys.argv[2]),sha256=hashlib.sha256(raw).hexdigest(),rows=out),separators=(',',':')))
