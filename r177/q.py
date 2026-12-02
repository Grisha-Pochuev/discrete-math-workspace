import os
for v in ['OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS','NUMEXPR_NUM_THREADS']:os.environ[v]='1'
import json,sys,time,warnings
import numpy as np
from scipy.optimize import linprog,milp,Bounds,LinearConstraint
from scipy.sparse import coo_matrix,csr_matrix,vstack
warnings.filterwarnings('ignore',message='Unrecognized options detected')
def main(path,limit):
 a=np.fromfile(path,dtype='<i4')
 n,m,base=map(int,a[:3]);assert 5<=n<=300 and 1<=m<n and base>=0
 W=a[3:3+n*n].reshape(n,n).astype(np.int64)
 fixed=a[3+n*n:].reshape(m,2).astype(int)
 assert np.all(W>=0) and np.array_equal(W,W.T) and np.all(W.diagonal()==0)
 assert all(len(set(e))==2 and all(0<=v<n for v in e) for e in fixed)
 E0={tuple(sorted(map(int,e))) for e in fixed}; assert len(E0)==m
 r=2-np.bincount(fixed.ravel(),minlength=n);assert np.min(r)>=0
 x,y=np.triu_indices(n,1)
 keep=[i for i,(l,z) in enumerate(zip(x,y)) if r[l] and r[z] and (l,z) not in E0]
 x=x[keep];y=y[keep];w=W[x,y];q=len(w)
 assert q>0
 xx=np.arange(q)
 M=coo_matrix((np.ones(2*q),(np.r_[x,y],np.r_[xx,xx])),shape=(n,q)).tocsc()
 start=time.monotonic();scale=1000;p=np.zeros(n,dtype='int64')
 lp=linprog(w,A_eq=M,b_eq=r,bounds=(0,1),method='highs',options={'time_limit':min(60,limit/5),'threads':1})
 if lp.status==0:p=np.rint(np.asarray(lp.eqlin.marginals)*scale).astype('int64')
 rc=w*scale-p[x]-p[y]
 L=int(r.dot(p)+np.minimum(rc,0).sum())
 ans=dict(vertices=n,fixed=len(fixed),edges=q,base=base,scaled_bound=L,scale=scale,pot=p.tolist(),lp_status=int(lp.status))
 def finish(st,**kw):
  ans.update(status=st,seconds=round(time.monotonic()-start,3),**kw);print(json.dumps(ans,separators=(',',':')))
 if L>(base-1)*scale:
  finish('integer_degree_certificate');return
 lo=(L+np.maximum(-rc,0)>(base-1)*scale).astype(float)
 hi=(L+np.maximum(rc,0)<=(base-1)*scale).astype(float)
 # Reduced-aware forced bounds are valid for every strict improvement.
 if np.any(lo>hi):
  finish('integer_forced_contradiction');return
 R=[M,csr_matrix(w.astype(float).reshape(1,-1))];left=[*r,-np.inf];up=[*r,base-1]
 done=set();iters=0;cap=500
 ans.update(discarded=int(np.sum(hi==0)),forced=int(np.sum(lo==1)))
 def cut_cert():
  C=sorted(done)
  left=-2*np.ones(len(C))
  if not C:return {}
  Z=[]
  for zs in C:
   z=np.zeros(n,bool);z[list(zs)]=True
   assert not any(z[a]^z[b] for a,b in E0)
   Z.append(-(z[x]^z[y]).astype('int64'))
  Z=np.stack(Z)
  lp0=linprog(w,A_eq=M,b_eq=r,A_ub=csr_matrix(Z),b_ub=left,bounds=np.c_[lo,hi],method='highs',
              options={'time_limit':min(65,max(1,limit-(time.monotonic()-start))),'threads':1})
  if lp0.status!=0:return {}
  y0=np.rint(np.asarray(lp0.eqlin.marginals)*scale).astype('int64')
  v0=np.maximum(0,np.rint(-np.asarray(lp0.ineqlin.marginals)*scale)).astype('int64')
  RC=w*scale-y0[x]-y0[y]+v0@Z
  e=RC@lo.astype('int64')+np.minimum(RC,0)@(hi-lo).astype('int64')
  lower=int(r@y0+2*v0.sum()+e)
  return dict(cut_set=[list(x) for x in C],cut_lambda=y0.tolist(),cut_pot=v0.tolist(),cut_bound=lower)
 while iters<cap and limit-(time.monotonic()-start)>1:
  instead=float(max(1,limit-(time.monotonic()-start)))
  z=milp(w,integrality=np.ones(q),bounds=Bounds(lo,hi),constraints=LinearConstraint(vstack(R,format='csc'),left,up),
   options={'time_limit':instead,'threads':1,'mip_rel_gap':0.0})
  iters+=1
  if z.x is None:
   cert=cut_cert() if z.status==2 else {}
   label='integer_cut_certificate' if cert.get('cut_bound',-10**30)>(base-1)*scale else ('solver_infeasible' if z.status==2 else 'inconclusive')
   finish(label,iter=iters,cuts=len(done),solver_status=int(z.status),**cert);return
  t=np.rint(z.x).astype('int64')
  if np.max(np.abs(t-z.x))>1e-5 or np.any((t<0)|(t>1)) or not np.array_equal(M@t,r) or int(w@t)>base-1:
   finish('inconclusive_numeric_witness',iter=iters,cuts=len(done),solver_status=int(z.status));return
  e=sorted(zip(x[t==1].tolist(),y[t==1].tolist()))
  P=list(range(n))
  def f(a):
   while a!=P[a]:a=P[a]
   return a
  for a,b in list(E0)+e:P[f(a)]=f(b)
  groups={}
  for a in range(n):groups.setdefault(f(a),[]).append(a)
  if len(groups)==1:
   finish('candidate',edges_selected=e,selected_cost=int(w@t),delta=int(w@t)-base,iter=iters,cuts=len(done),solver_status=int(z.status));return
  added=0
  for s in groups.values():
   s=tuple(s)
   v=np.zeros(n,bool);v[list(s)]=1
   comp=tuple(np.flatnonzero(~v).tolist())
   key=min(s,comp)
   if key in done:continue
   done.add(key)
   col=np.flatnonzero(v[x]^v[y])
   R.append(coo_matrix((np.ones(len(col)),(np.zeros(len(col)),col)),shape=(1,q)).tocsr())
   left.append(2);up.append(np.inf);added+=1
  if not added:
   finish('inconclusive_duplicate_cuts',iter=iters,cuts=len(done));return
 finish('inconclusive',iter=iters,cuts=len(done))
if __name__=='__main__':main(sys.argv[1],int(sys.argv[2]))
