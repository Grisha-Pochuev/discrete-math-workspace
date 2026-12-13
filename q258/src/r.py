from pathlib import Path
import hashlib,json,os,resource,subprocess,sys,time
from profile import profiles,row
job,lane,budget,interval,shards=map(int,sys.argv[1:])
assert 0<=job<shards<=20 and 0<=lane<4 and 5<=interval<=420 and 5<=budget<=20325
d=Path('out')/str(lane);d.mkdir(parents=True,exist_ok=False)
scope=0
pack=Path(f'in/u{scope}')
H=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
info=json.loads(Path(f'src/s{scope}.json').read_text())
assert H(pack)==info['sha256']
t0=time.monotonic();end=t0+budget
data=[]
def save(state):
 tmp=d/'journal.tmp'
 tmp.write_text(json.dumps(dict(job=job,lane=lane,budget=budget,elapsed=time.monotonic()-t0,state=state,
   schema=1,maxRSSKiB=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,records=data),separators=(',',':'))+'\n')
 tmp.replace(d/'journal.json')
save('running')
for ix in range(len(profiles)):
 left=int(end-time.monotonic())
 if left<5:break
 profile=row(ix,lane)
 name=d/f'{ix:04d}';name.mkdir()
 pat=name/'r.i64';t=time.monotonic()
 env=dict(os.environ,CHAIN_SECONDS=str(min(interval,left)),LANE_CHECKS=str(2**62),CHAIN_DEPTH=str(profile['depth']),LANE_SHARD=str(job),LANE_SHARDS=str(shards),
     LANE_WIDTH=str(profile['width']),LANE_GAIN=str(profile['gain']))
 so=name/'stdout';se=name/'stderr'
 with so.open('wb')as sout,se.open('wb')as serr:
  try:
   proc=subprocess.run(['src/m',str(profile['arm']),str(profile['seed']),'1200000',str(pat),str(pack),str(profile['slot'])],stdout=sout,stderr=serr,env=env,timeout=min(interval,left)+9)
   rc=proc.returncode
  except subprocess.TimeoutExpired:rc=124
 r=dict(number=ix,**profile,rc=rc,elapsed=time.monotonic()-t)
 if not rc:
  b=list(map(int,so.read_text().splitlines()[0].split()))
  assert len(b)==9 and b[:2]==[profile['arm'],profile['seed']] and b[2]>0
  r.update(anchors=b[2],proposals=b[3],delta=b[7]if b[8]else None,cuts=b[8])
  if b[8]:
   assert pat.stat().st_size==16*b[8];r['patch']=H(pat)
  dp=name/'r.i64.deep'
  if dp.exists():r['deep']=H(dp)
 data.append(r);save('running')
 if rc:
  save('child_failed');sys.exit(rc)
 if r.get('delta') is not None and r['delta']<0:
  save('strict_candidate');sys.exit(0)
assert data
save('budget_done' if time.monotonic()+5>=end else 'support_exhausted')
