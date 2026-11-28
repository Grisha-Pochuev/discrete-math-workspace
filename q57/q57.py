import argparse, base64, hashlib, json, lzma, os, time
from pathlib import Path
import numpy as np
from scipy.optimize import milp, Bounds, LinearConstraint
from scipy.sparse import coo_matrix, csr_matrix, vstack
def one(model,seconds,strict):
 n,degree,rows=model
 z=np.array(rows,dtype=np.int64);u,v,a,b,val,ref,new=z.T
 cols=np.arange(len(z))
 D=coo_matrix((np.ones(2*len(z)),(np.r_[u,v],np.r_[cols,cols])),shape=(len(degree),len(z))).tocsr()
 base=int(val@ref); mem=set(); G=[]; low=[]; high=[]
 def cut(row,l,h):
  key=(row.tobytes(),l,h)
  if key in mem:return False
  mem.add(key);G.append(row);low.append(l);high.append(h);return True
 if strict:cut(val,-np.inf,base-1)
 cut(new,1,np.inf)
 start=time.monotonic();stop=start+seconds
 for t in range(100):
  if time.monotonic()>=stop:return dict(status='timeout',iterations=t)
  M=vstack((D,csr_matrix(np.array(G))))
  sol=milp(val,integrality=np.ones(len(z)),bounds=Bounds(0,1),constraints=LinearConstraint(M,degree+low,degree+high),options={'time_limit':max(.01,stop-time.monotonic()),'mip_rel_gap':0})
  if sol.x is None:return dict(status='infeasible_numeric' if sol.status==2 else 'timeout',iterations=t+1)
  q=np.rint(sol.x).astype(np.int64)
  if np.max(abs(q-sol.x))>1e-5 or not np.array_equal(D@q,degree) or any(not l<=row@q<=h for row,l,h in zip(G,low,high)): raise ValueError('invalid primal')
  p=list(range(n))
  def find(i):
   while i!=p[i]:i=p[i]
   return i
  for i,j in zip(a[q>0],b[q>0]):p[find(i)]=find(j)
  parts={}
  for i in range(n):parts.setdefault(find(i),set()).add(i)
  if len(parts)==1:
   return dict(status='connected_numeric_optimum' if sol.status==0 else 'connected_feasible',delta=int(val@q)-base,novel=int(new@q),chosen=np.flatnonzero(q!=ref).tolist(),iterations=t+1)
  count=sum(cut(np.array([(i in S)!=(j in S) for i,j in zip(a,b)],dtype=np.int64),2,np.inf) for S in parts.values())
  if not count:raise ValueError('disconnected model repeated')
 return dict(status='cut_cap',iterations=100)
def main():
 p=argparse.ArgumentParser();p.add_argument('--arm',choices=('c','t'),required=True);p.add_argument('--budget',type=int,default=20400);p.add_argument('--smoke',action='store_true');args=p.parse_args()
 data=Path(__file__).with_name('q57.dat').read_bytes().strip();allm=json.loads(lzma.decompress(base64.b85decode(data)))
 arm='ct'.index(args.arm);start=time.monotonic();limit=start+args.budget;results=[]
 ids=[0,17,32] if args.smoke else range(len(allm))
 for i in ids:
  if time.monotonic()>=limit-5:break
  lim=min(5 if args.smoke else 195,(limit-time.monotonic())/2)
  q=one(allm[i][arm],lim,False)
  if q['status'] in ('timeout','cut_cap','connected_feasible') and not args.smoke:
   remain=min(195,limit-time.monotonic()-5)
   if remain>0:
    s=one(allm[i][arm],remain,True)
    q['strict_search']=s
  q['case']=i;results.append(q)
  print(i,q['status'],q.get('delta'),q.get('novel'),flush=True)
  tmp=Path('summary.tmp')
  tmp.write_text(json.dumps(dict(arm=args.arm,input_sha256=hashlib.sha256(data).hexdigest(),budget=args.budget,seconds=time.monotonic()-start,partial=len(results)<len(ids),rows=results),separators=(',',':'))+'\n')
  os.replace(tmp,'summary.json')
if __name__=='__main__':main()
