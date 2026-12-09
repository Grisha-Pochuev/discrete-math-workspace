import os,sys,time,json,warnings
import numpy as np
from scipy.optimize import milp,Bounds,LinearConstraint
from scipy.sparse import coo_matrix,csr_matrix,vstack

def main():
 x,lane,seconds,rep,out=sys.argv[1:];lane,seconds,rep=map(int,(lane,seconds,rep))
 stop=time.monotonic()+max(1,seconds-.7)
 with open(x,'rb') as f:
  n,nf,ne,nc,base=map(int,np.fromfile(f,'<i8',5))
  fixed=np.fromfile(f,'<i4',2*nf).reshape(nf,2)
  u,v,w,t=np.fromfile(f,'<i4',4*ne).reshape(ne,4).T
  core=np.fromfile(f,'<i4',nc)
 assert n>2 and ne>nc and len(core)==nc and int(w[core].sum())==base
 ids=np.arange(ne); need=2-np.bincount(fixed.ravel(),minlength=n)
 A=coo_matrix((np.ones(ne*2),(np.r_[u,v],np.tile(ids,2))),shape=(n,ne)).tocsr()
 W=csr_matrix(w.astype('f8').reshape(1,-1))
 best=core.copy();score=base; rng=np.random.default_rng(515919+rep*887+lane)
 bmask=np.zeros(ne,bool);bmask[best]=True
 starts=bmask.copy();cuts=[];cutkeys=set();rounds=0;feasible=0;accepted=0;large=0;spans=0;timeouts=0;bestbound=None;tries=[];strict=(lane==1)
 def save():
  data=dict(arm=rep,lane=lane,best=score-base,score=score-base,iterations=rounds,accepted=accepted,large=large,peak=spans,feasible=feasible,cuts=len(cuts),timeouts=timeouts,bound=bestbound,phase=tries[-16:],selected=sorted(map(int,best)))
  with open(out+'.tmp','w') as f:json.dump(data,f,separators=(',',':'))
  os.replace(out+'.tmp',out)
 def components(choice):
  p=np.arange(n,dtype='i4')
  def root(j):
   while p[j]!=j:p[j]=p[p[j]];j=p[j]
   return int(j)
  for a,b in list(fixed)+list(zip(u[choice],v[choice])):
   a,b=root(a),root(b)
   if a!=b:p[b]=a
  return np.array([root(j) for j in range(n)],'i4')
 def add(S):
  if S[0]:S=~S
  packed=np.packbits(S).tobytes()
  if packed in cutkeys or len(cuts)>=1400:return
  cr=np.flatnonzero(S[u]!=S[v]);assert len(cr)>=2 and not np.any(S[fixed[:,0]]!=S[fixed[:,1]])
  cutkeys.add(packed);cuts.append(csr_matrix((np.ones(len(cr)),(np.zeros(len(cr),'i4'),cr)),shape=(1,ne)))
 save()
 while stop-time.monotonic()>.85:
  rounds+=1; max_t=min(35 if lane==1 else 28,max(.12,stop-time.monotonic()-.6))
  if strict or rounds%4==0:
   bias=w.astype('f8');cap=score-1
   mode=0
  else:
   mode=1+(rounds%4); b=rng.random(ne)
   mark=(t>0)&(~bmask)
   # Alternate weighted objectives for inexpensive entry into new faces.
   bias=4*w.astype('f8')-(1+mode)*np.where(mark,b+1,0)-np.where(bmask,0,b*.54)
   cap=score+(0 if mode==2 else 13 if mode==3 else 62)
  G=vstack([A,W,*cuts],format='csr')
  lo=np.r_[need,-np.inf,np.full(len(cuts),2.)];hi=np.r_[need,cap,np.full(len(cuts),np.inf)]
  with warnings.catch_warnings():
   warnings.simplefilter('ignore'); r=milp(bias,integrality=np.ones(ne,dtype='u1'),bounds=Bounds(0,1),constraints=LinearConstraint(G,lo,hi),options={'threads':1,'time_limit':max_t,'mip_rel_gap':0})
  tries.append([mode,int(r.status)])
  if r.status==1:timeouts+=1
  if mode==0 and getattr(r,'mip_dual_bound',None) is not None and np.isfinite(r.mip_dual_bound):
   bestbound=float(r.mip_dual_bound-base)
  if r.x is not None:
   choose=np.flatnonzero(r.x>.5)
   assert len(choose)==nc and np.array_equal(np.bincount(np.r_[u[choose],v[choose]],minlength=n),need)
   val=int(w[choose].sum());assert val<=cap
   label=components(choose);parts=np.unique(label);spans=max(spans,len(parts))
   if len(parts)==1:
    feasible+=1; nd=nc-int(np.count_nonzero(starts[choose])); prev=nc-int(np.count_nonzero(starts[best]));accepted+=1;large+=nd>=9
    if val<score or (val==score and nd>prev):
     best=choose;score=val;bmask.fill(False);bmask[best]=True
   else:
    for key in parts:add(label==key)
  save()
  # A solver-level infeasibility is not a formal certificate; retain the
  # independently inspectable incumbent and try alternative objectives.
  if r.status==2 and strict:strict=False
 save()
if __name__=='__main__':main()
