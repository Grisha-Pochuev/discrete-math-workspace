import json,sys,time
from codec import unpack
from q import solve
def scan(z,part,secs):
 targets=[tuple(row[:2]) for row in z['edges'] if row[3]&16]
 scope=[t for k,t in enumerate(targets)if k%4==part]
 queue=set(scope);costs={};absent=set();cert=[];wall=time.monotonic()+secs;witness=[];original={tuple(e[:2]) for e in z['edges'] if e[3]&1};fixed={tuple(v)for v in z['fixed']}
 while queue and (t:=wall-time.monotonic())>1:
  w={**z,'edges':[[i,j,c,(f&15)|16*int((i,j)in queue)] for i,j,c,f in z['edges']]}
  q=solve(w,2,min(280,t))
  st=q['state'];cert.append([len(queue),st,q.get('cost'),q.get('elapsed')])
  if st=='Infeasible':
   absent=queue.copy();queue.clear();break
  if not q.get('connected') or st!='Optimal' or not q.get('connected_opt'):break
  p=q.pop('order');p0={tuple(sorted((i,j)))for i,j in zip(p,p[1:]+p[:1])};used=queue&p0
  assert used
  val=q['cost']-z['base'];assert val<=16
  assert not costs or val>=max(costs.values())
  for edge in used:costs[edge]=val
  queue-=used
  witness.append({'result':q,'covered':sorted(used),'removed':sorted(original-p0),'added':sorted(p0-(original|fixed))})
  if val<0:break
 return dict(part=part,success=not queue,eligible=len(scope),cert=cert,
  costs=[[i,j,v]for (i,j),v in sorted(costs.items())],excluded=sorted(absent),unresolved=sorted(queue),
  witness=witness)
if __name__=='__main__':
 p,i,s=sys.argv[1:];z=unpack(open(p,'rb').read());print(json.dumps(scan(z,int(i),float(s)),separators=(',',':')),flush=True)
