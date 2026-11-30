import argparse, base64, hashlib, json, lzma, os, time
from pathlib import Path
import numpy as np
from scipy.optimize import milp, Bounds, LinearConstraint
from scipy.sparse import coo_matrix, csr_matrix, vstack
def one(model,seconds,strict=False,force=0,drop=-1):
 n,degree,rows=model[:3]
 z=np.array(rows,dtype=np.int64);u,v,a,b,val,ref,new=z.T
 cols=np.arange(len(z))
 D=coo_matrix((np.ones(2*len(z)),(np.r_[u,v],np.r_[cols,cols])),shape=(len(degree),len(z))).tocsr()
 base=int(val@ref); mem=set(); G=[]; low=[]; high=[]
 def cut(row,l,h):
  nz=np.flatnonzero(row); values=row[nz]; key=(nz.tobytes(),values.tobytes(),l,h)
  if key in mem:return False
  mem.add(key);G.append(csr_matrix((values,(np.zeros(len(nz),dtype=np.int32),nz)),shape=(1,len(row))));low.append(l);high.append(h);return True
 if drop>=0:
  marker=np.zeros(len(z),dtype=np.int64);marker[drop]=1
  assert ref[drop]==1
  cut(marker,0,0);cut(val,-np.inf,base+8)
 if strict:cut(val,-np.inf,base-1)
 if force:cut(new,force,np.inf)
 start=time.monotonic();stop=start+seconds
 for t in range(220):
  if time.monotonic()>=stop:return dict(status='timeout',iterations=t)
  M=vstack([D,*G],format='csr') if G else D
  sol=milp(val,integrality=np.ones(len(z)),bounds=Bounds(0,1),constraints=LinearConstraint(M,degree+low,degree+high),options={'time_limit':max(.01,stop-time.monotonic()),'mip_rel_gap':0})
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
   return dict(status='connected_numeric_optimum' if sol.status==0 else 'connected_feasible',delta=int(val@q)-base,novel=int(new@q),chosen=np.flatnonzero(q!=ref).tolist(),iterations=t+1)
  count=0
  for S in parts.values():
   mask=np.zeros(n,dtype=np.bool_);mask[list(S)]=True
   count+=cut((mask[a]!=mask[b]).astype(np.int64),2,np.inf)
  if not count:raise ValueError('disconnected model repeated')
 return dict(status='cut_cap',iterations=220)

def main():
 p=argparse.ArgumentParser();p.add_argument('--part',type=int,choices=range(4),required=True);p.add_argument('--budget',type=int,default=20400);p.add_argument('--smoke',action='store_true');a=p.parse_args()
 data=Path(__file__).with_name(f's{a.part}.dat').read_bytes().strip()
 models=json.loads(lzma.decompress(base64.b85decode(data)))
 ids=list(range(len(models)));ids=ids[:1] if a.smoke else ids
 start=time.monotonic();stop=start+a.budget; rows=[]
 def save():
  t=Path('summary.tmp'); t.write_text(json.dumps(dict(part=a.part,sha256=hashlib.sha256(data).hexdigest(),seconds=time.monotonic()-start,count=len(ids),rows=rows),separators=(',',':'))+'\n')
  os.replace(t,'summary.json')
 for k,i in enumerate(ids):
  left=stop-time.monotonic()
  if left<10:break
  m=models[i];c=[m[0],m[1],[r for r in m[2] if not r[-1]]]
  seconds=min(3 if a.smoke else 9000,left/(1.3*(len(ids)-k)+1))
  z=one(c,min(seconds,110)); rows.append(dict(case=i,control=z));save()
  t=one(m,min(400,seconds)) if any(r[6] for r in m[2]) or z['status']!='connected_numeric_optimum' else z
  if z['status']==t['status']=='connected_numeric_optimum':
   assert t['delta']<=z['delta']<=0
  rows[-1]['treatment']=t;save()
  if not a.smoke and stop-time.monotonic()>12:
   rows[-1]['forced']=one(m,min(180,stop-time.monotonic()-8),drop=m[3]);save()
  print(i,z.get('delta'),t.get('delta'),t.get('status'),flush=True)
 if not a.smoke:
  for row in rows:
   left=stop-time.monotonic()
   if left<10:break
   t=row['treatment']
   if t['status']=='connected_numeric_optimum' or t.get('delta',0)<0: continue
   row['deeper_strict']=one(models[row['case']],min(13000,left-8),strict=True)
   save()
if __name__=='__main__':main()
