from pathlib import Path
import hashlib,json,os,resource,subprocess,sys,time,itertools
job,lane,seconds,interval,shards=map(int,sys.argv[1:]);assert 0<=job<shards<=20 and 0<=lane<4
assert 5<=seconds<=20325 and 5<=interval<=420
d=Path('out')/str(lane);d.mkdir(parents=True,exist_ok=True)
t0=time.monotonic();end=t0+seconds
arm=[5,21,85,149][lane]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
raw=json.loads(Path('src/s.json').read_text())
packs={k:Path('in/new')/k for k in 'ab'}
for k,p in packs.items():assert sha(p)==raw['outputs'][k]
banks=[(k,i) for i in range(15) for k in 'ab']
profiles=list(itertools.product((84,192),(8,12,16,24),(1,2,3)))
records=[]
def save(state):
 t=d/'journal.tmp'
 t.write_text(json.dumps(dict(job=job,lane=lane,arm=arm,budget=seconds,elapsed=time.monotonic()-t0,state=state,
   maxRSSKiB=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,records=records),separators=(',',':'))+'\n')
 t.replace(d/'journal.json')
save('running')
for spin in range(len(profiles)):
 for i in range(len(banks)):
  left=int(end-time.monotonic())
  if left<5:break
  j=(i+7*spin)%len(banks);k,slot=banks[j]
  depth,width,gain=profiles[(spin+j*5)%len(profiles)]
  ix=len(records);name=d/f'{ix:04d}'
  name.mkdir()
  pat=name/'r.i64';t=time.monotonic()
  env=dict(os.environ,CHAIN_SECONDS=str(min(interval,left)),CHAIN_DEPTH=str(depth),LANE_SHARD=str(job),LANE_SHARDS=str(shards),
     LANE_WIDTH=str(width),LANE_GAIN=str(gain))
  cf=name/'stdout';ce=name/'stderr'
  with cf.open('wb')as sout,ce.open('wb')as serr:
   try:
    # Permutation shared by lanes/shards; each shard takes a distinct residue class.
    proc=subprocess.run(['src/m',str(arm),str(15031+1879*j+41*(spin+j*5)%983),
       '1200000',str(pat),str(packs[k]),str(slot)],stdout=sout,stderr=serr,env=env,timeout=min(interval,left)+9)
    rc=proc.returncode
   except subprocess.TimeoutExpired:rc=124
  row=dict(number=ix,pack=k,slot=slot,depth=depth,width=width,gain=gain,rc=rc,elapsed=time.monotonic()-t)
  if rc==0:
   a=cf.read_text().splitlines();b=list(map(int,a[0].split()));assert len(b)==9 and b[0]==arm and b[2]>0
   row.update(anchors=b[2],proposals=b[3],delta=b[7] if b[8]else None,cuts=b[8])
   if b[8]:
    assert pat.stat().st_size==16*b[8];row['patch']=sha(pat)
   dr=name/'r.i64.deep'
   if dr.exists():row['deep']=sha(dr)
  records.append(row);save('running')
  if rc!=0:
   save('child_failed');sys.exit(rc)
  if row.get('delta') is not None and row['delta']<0:
   save('strict_candidate');sys.exit(0)
 if int(end-time.monotonic())<5:break
save('budget_done' if time.monotonic()+5>=end else 'support_exhausted')
assert records
