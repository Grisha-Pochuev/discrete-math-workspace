import argparse, base64, hashlib, json, lzma, os, time
from pathlib import Path
import numpy as np
from scipy.optimize import milp, Bounds, LinearConstraint
from scipy.sparse import coo_matrix, csr_matrix, vstack
def one(model,seconds,paid,minimum_changed,require_cross=True):
 n,degree,rows=model
 z=np.array(rows,dtype=np.int64);u,v,a,b,val,ref,new=z.T
 cols=np.arange(len(z))
 D=coo_matrix((np.ones(2*len(z)),(np.r_[u,v],np.r_[cols,cols])),shape=(len(degree),len(z))).tocsr()
 base=int(val@ref); mem=set(); G=[]; low=[]; high=[]
 def cut(row,l,h):
  nz=np.flatnonzero(row); values=row[nz]; key=(nz.tobytes(),values.tobytes(),l,h)
  if key in mem:return False
  mem.add(key);G.append(csr_matrix((values,(np.zeros(len(nz),dtype=np.int32),nz)),shape=(1,len(row))));low.append(l);high.append(h);return True
 cut(ref,int(ref.sum())-10,int(ref.sum())-minimum_changed)
 cut(val,base+paid,base+paid)
 if require_cross:cut(new,1,np.inf)
 target=(len(z)+1)*ref-new
 start=time.monotonic();stop=start+seconds
 for t in range(220):
  if time.monotonic()>=stop:return dict(status='timeout',iterations=t)
  M=vstack([D,*G],format='csr') if G else D
  sol=milp(target,integrality=np.ones(len(z)),bounds=Bounds(0,1),constraints=LinearConstraint(M,degree+low,degree+high),options={'time_limit':max(.01,stop-time.monotonic()),'mip_rel_gap':0})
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
 start=time.monotonic();stop=start+a.budget;rows=[]
 def save():
  t=Path('summary.tmp');t.write_text(json.dumps(dict(part=a.part,sha256=hashlib.sha256(data).hexdigest(),seconds=time.monotonic()-start,count=len(ids),rows=rows),separators=(',',':'))+'\n')
  os.replace(t,'summary.json')
 for i in ids:
  if stop-time.monotonic()<10:break
  row=dict(case=i);rows.append(row)
  for paid,arm in ((1,'treatment'),(2,'forced')):
   left=stop-time.monotonic()
   if left<10:break
   result=one(models[i],min(3 if a.smoke else 130,left-5),paid,5)
   if 'chosen' in result:
    assert result['delta']==paid and result['novel']>=1 and 10<=len(result['chosen'])<=20
   row[arm]=result;save()
  if all('chosen' not in row.get(key,{}) for key in ('treatment','forced')) and stop-time.monotonic()>10:
   for paid in (1,2):
    row['deeper_strict']=one(models[i],min(3 if a.smoke else 130,stop-time.monotonic()-5),paid,6,False)
    save()
    if 'chosen' in row['deeper_strict'] or stop-time.monotonic()<10:break
  print(i,row['treatment'].get('status'),row.get('forced',{}).get('status'),row.get('deeper_strict',{}).get('status'),flush=True)
if __name__=='__main__':main()
