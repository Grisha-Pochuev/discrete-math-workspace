import argparse, base64, hashlib, json, lzma, os, time
from pathlib import Path
import numpy as np
from scipy.optimize import milp, Bounds, LinearConstraint
from scipy.sparse import coo_matrix, csr_matrix, vstack
def one(model,period,sign,residual):
 n,degree,rows=model
 z=np.array(rows,dtype=np.int64);u,v,a,b,val,ref,new=z.T
 cols=np.arange(len(z))
 D=coo_matrix((np.ones(2*len(z)),(np.r_[u,v],np.r_[cols,cols])),shape=(len(degree),len(z))).tocsr()
 base=int(val@ref); mem=set(); G=[]; low=[]; high=[]
 def cut(row,l,h):
  nz=np.flatnonzero(row); values=row[nz]; key=(nz.tobytes(),values.tobytes(),l,h)
  if key in mem:return False
  mem.add(key);G.append(csr_matrix((values,(np.zeros(len(nz),dtype=np.int32),nz)),shape=(1,len(row))));low.append(l);high.append(h);return True
 cut(val,-np.inf,base)
 objective=sign*residual
 start=time.monotonic();stop=start+period
 for t in range(220):
  if time.monotonic()>=stop:return dict(status='timeout',iterations=t)
  M=vstack([D,*G],format='csr') if G else D
  sol=milp(objective,integrality=np.ones(len(z)),bounds=Bounds(0,1),constraints=LinearConstraint(M,degree+low,degree+high),options={'time_limit':max(.01,stop-time.monotonic()),'mip_rel_gap':0})
  if sol.x is None:return dict(status='infeasible_numeric' if sol.status==2 else 'timeout',iterations=t+1)
  q=np.rint(sol.x).astype(np.int64)
  if np.max(abs(q-sol.x))>1e-5 or not np.array_equal(D@q,degree) or any(not l<=int((row@q)[0])<=h for row,l,h in zip(G,low,high)): raise ValueError('invalid primal')
  p=list(range(n))
  def find(i):
   while i!=p[i]:i=p[i]
   return i
  for i,j in zip(a[q>0],b[q>0]):p[find(i)]=find(j)
  parts={}
  for i in range(n):parts.setdefault(find(i),set()).add(i)
  if len(parts)==1:
   return dict(status='connected_numeric_optimum' if sol.status==0 else 'connected_feasible',delta=int(val@q)-base,novel=int(new@q),residual_delta=int(residual@(q-ref)),chosen=np.flatnonzero(q!=ref).tolist(),iterations=t+1)
  count=0
  for S in parts.values():
   mask=np.zeros(n,dtype=np.bool_);mask[list(S)]=True
   count+=cut((mask[a]!=mask[b]).astype(np.int64),2,np.inf)
  if not count:raise ValueError('disconnected model repeated')
 return dict(status='cut_cap',iterations=220)


def main():
 p=argparse.ArgumentParser()
 p.add_argument('--part',required=True,type=int,choices=range(4))
 p.add_argument('--budget',default=20400,type=int)
 p.add_argument('--smoke',action='store_true')
 a=p.parse_args()
 root=Path(__file__).parent
 base=(root/'..'/'r86'/f's{a.part}.dat').read_bytes().strip()
 dd=(root/f'q{a.part}.dat').read_bytes().strip()
 M=json.loads(lzma.decompress(base64.b85decode(base)))
 bb=np.frombuffer(lzma.decompress(base64.b85decode(dd)),dtype=np.uint8).astype(np.int64)-4
 assert len(M)==1 and len(bb)==len(M[0][2]) and ((-4<=bb)&(bb<=3)).all()
 out=dict(part=a.part,sha256=hashlib.sha256(base).hexdigest(),secondary_sha256=hashlib.sha256(dd).hexdigest(),count=1,rows=[dict(case=0)])
 start=time.monotonic()
 for lab,sign in [('residual_low',1),('residual_high',-1)]:
  budget=5 if a.smoke else max(1,(a.budget-(time.monotonic()-start)-10)/(2 if sign==1 else 1))
  got=one(M[0],budget,sign,bb)
  assert got.get('delta',0)<=0
  out['rows'][0][lab]=got;out['seconds']=time.monotonic()-start
  path=Path('summary.tmp');path.write_text(json.dumps(out,separators=(',',':'))+'\n');os.replace(path,'summary.json')
  print(lab,got['status'],got.get('delta'),got.get('residual_delta'),flush=True)
if __name__=='__main__':main()
