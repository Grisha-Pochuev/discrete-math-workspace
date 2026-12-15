from pathlib import Path
import array,hashlib,json,os,re,resource,subprocess,sys,time
from profile import profiles,row
from v import Bank
job,lane,budget,interval,shards=map(int,sys.argv[1:])
assert 0<=job<shards<=20 and 0<=lane<4 and 5<=interval<=420 and 5<=budget<=20325
limit=int(os.environ.get('EPOCH_LIMIT','1296'))
testchecks=int(os.environ.get('CHECK_LIMIT',str(2**62)))
assert 1<=limit<=1296 and 10000<=testchecks<=2**62
d=Path('out')/str(lane);d.mkdir(parents=True,exist_ok=False)
H=lambda x:hashlib.sha256(x).hexdigest()
pack=Path('in/u1')
cfg=json.loads(Path('src/s0.json').read_text())
mode=json.loads(Path('src/f0.json').read_text())
arm=mode['arm'];assert arm in (2325,67861,35093,100629)
assert H(Path('in/u0').read_bytes())==cfg['sha256']
B=Bank(pack);assert B.ns==3
roots=B.roots
assert len(roots)==30000
t0=time.monotonic();end=t0+budget
data=[];current=d/'bank.bin';parent=None;seen=set()
def save(state):
 tmp=d/'journal.tmp'
 tmp.write_text(json.dumps(dict(job=job,lane=lane,budget=budget,elapsed=time.monotonic()-t0,state=state,
   schema=2,maxRSSKiB=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,records=data),separators=(',',':'))+'\n')
 tmp.replace(d/'journal.json')
def arr(s):return array.array('i',sorted(s))
def parent_patch(s):
 a=sorted(B.base-s);b=sorted(s-B.base)
 assert len(a)==len(b)<=384
 return array.array('q', [B.E[i] for i in a]+[B.E[j] for j in b]).tobytes()
save('running')
for ix in profiles[:limit]:
 left=int(end-time.monotonic())
 if left<5:break
 q=row(ix,lane,job,arm);family=q["family"];ret=q["retain"];slot=q["slot"];arm=q["arm"]
 if ix%4==0 or not ret:
  parent=set(B.all[family]); seen={H(arr(parent).tobytes())}
 if ret:
  B.updated(slot,arr(parent),current); inp=current
 else: inp=pack
 name=d/f'{ix:04d}';name.mkdir()
 pat=name/'r.i64';pp=name/'p.i64';b=parent_patch(parent);pp.write_bytes(b)
 r=dict(number=ix,**q,parent=H(b),parentCuts=len(b)//16,droppedRoots=len(roots-parent))
 t=time.monotonic()
 env=dict(os.environ,CHAIN_SECONDS=str(min(interval,left)),LANE_CHECKS=str(testchecks),CHAIN_DEPTH=str(q['depth']),LANE_SHARD=str(job),LANE_SHARDS=str(shards),
     NO_RESTORE=str(int(q['noRestore'])),LANE_WIDTH=str(q['width']),LANE_GAIN=str(q['gain']),LANE_PAIR=str(int(q['dual'])))
 so=name/'stdout';se=name/'stderr'
 with so.open('wb')as sout,se.open('wb')as serr:
  try:
   proc=subprocess.run(['src/m',str(arm),str(q['seed']),'1200000',str(pat),str(inp),str(slot)],stdout=sout,stderr=serr,env=env,timeout=min(interval,left)+9)
   rc=proc.returncode
  except subprocess.TimeoutExpired:rc=124
 r.update(rc=rc,elapsed=time.monotonic()-t)
 if rc:
  data.append(r);save('child_failed');current.unlink(missing_ok=True);sys.exit(rc)
 log=se.read_text()
 r0=list(map(int,so.read_text().splitlines()[0].split()))
 assert len(r0)==9 and r0[:2]==[arm,q['seed']] and r0[2]>0
 r.update(anchors=r0[2],proposals=r0[3],delta=r0[7]if r0[8]else None,cuts=r0[8],
  rootPhysical=re.search(r'^root_fingerprint (\d+)$',log,re.M).group(1),skipped=int(re.search(r'^skipped (\d+)$',log,re.M).group(1)))
 assert r['skipped']<=r['anchors']
 options=[]
 pair=re.search(r'^pair ([0-9 -]+)$',log,re.M)
 assert pair
 r['pair']=list(map(int,pair.group(1).split()))
 assert len(r['pair'])==8 and (q['dual'] or not any(r['pair'][:5]))
 for typ,s,x in [('patch',pat,r['delta']),('deep',name/'r.i64.deep',None),('pairPatch',name/'r.i64.pair',None)]:
  if not s.exists():continue
  if typ=='deep':
   o=re.search(r'^deep (-?\d+) (\d+)$',log,re.M);x=int(o.group(1));r['deepDelta']=x;r['deepCuts']=int(o.group(2))
  if typ=='pairPatch':
   assert q['dual']
   x=r['pair'][5];r['pairDelta']=x;r['pairCuts']=s.stat().st_size//16;assert 4<=r['pairCuts']<=192
  pb=s.read_bytes()
  assert len(pb)==16*r[{'patch':'cuts','deep':'deepCuts','pairPatch':'pairCuts'}[typ]]
  r[typ]=H(pb)
  if x is None:raise ValueError('missing child score')
  # Do the cheap arithmetic on each reported child; reconstruct one cycle for each retained child.
  ps,delta=B.idset(pb,parent,bool(arm&32768))
  assert delta==x and len(ps)==B.nc
  assert (not q['noRestore']) or not ((ps-parent) & (B.base-parent))
  can=len(ps-B.base)
  if ret and x==0 and len(parent-B.base)<=can<=384:
   child=H(arr(ps).tobytes())
   if child not in seen:
    B.verify(ps)
    options.append((can,child,typ,ps))
 if options:
  _,child,typ,nxt=max(options,key=lambda z:(z[0],z[1]))
  parent=nxt;seen.add(child);r.update(adopt=child,via=typ)
 data.append(r);save('running')
 (name/'r.i64.unique').unlink(missing_ok=True)
 if r.get('delta') is not None and r['delta']+q['seedGap']<0:
  current.unlink(missing_ok=True);save('strict_candidate');sys.exit(0)
assert data
current.unlink(missing_ok=True)
save('budget_done' if time.monotonic()+5>=end else 'support_exhausted')
