"""Reproducible sparse graph benchmark; all instances generated here."""
import argparse, hashlib, json, os, time
from pathlib import Path
import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp
from scipy.sparse import coo_matrix, vstack
from scipy.sparse.csgraph import connected_components

def instance(seed,n,width,policy):
    rng=np.random.default_rng(seed)
    chain=rng.permutation(n)
    pairs=lambda v: {tuple(sorted((int(a),int(b)))) for a,b in zip(v,np.roll(v,-1))}
    reference=pairs(chain)
    cuts=np.sort(rng.choice(np.arange(8,n-8,8), min(n//16, max(12,n//20)),replace=False))
    blocks=np.split(chain,cuts)
    order=np.arange(len(blocks))
    test=np.unique(np.linspace(int(len(blocks)*.13),int(len(blocks)*.82),num=min(7,max(3,len(blocks)//6)),dtype=int))
    order[test]=np.roll(test,2)
    reserved={int(j+d) for j in test for d in (-1,0,1)}
    hold=pairs(np.concatenate([blocks[i] for i in order]))
    assert len(hold)==len(reference)==n
    atlas=set()
    for _ in range(12):
        # Separate donor family with its own choices, independent of the test tour order.
        sel=[i for i in range(len(blocks)) if i not in reserved]
        first,second=sorted(rng.choice(sel,2,replace=False))
        order0=np.arange(len(blocks))
        order0[first],order0[second]=order0[second],order0[first]
        atlas.update(pairs(np.concatenate([blocks[i] for i in order0]))-reference)
    w0={e:int(100+rng.integers(61)) for e in sorted(reference)}
    for e in sorted(reference-hold):w0[e]=151
    opts=dict(w0)
    for e in sorted(atlas):opts[e]=int(137+rng.integers(24))
    for e in sorted(hold-reference):opts[e]=140
    hold_delta=sum(opts[e] for e in hold-reference)-sum(w0[e] for e in reference-hold)
    assert hold_delta<0
    active={int(chain[x]) for x in cuts}|{int(chain[x-1]) for x in cuts}
    donors={x for e in atlas for x in e}
    E0=sorted(active);distract={}
    for s in E0:
        candidates=rng.choice(E0,min(width,len(E0)),replace=False)
        for t in candidates:
            if s==t:continue
            k=tuple(sorted((s,int(t))))
            distract[k]=int(129+rng.integers(88))
    opts.update({e:v for e,v in distract.items() if e not in opts})
    if policy==0:open_vertices=donors
    elif policy==1:open_vertices=active
    elif policy==2:open_vertices=active;opts={e:w for e,w in opts.items() if e in reference or e in atlas or w>=132 or (e[0]+e[1])%3==0}
    else:open_vertices=active;opts={e:w for e,w in opts.items() if e in reference or e in atlas or w<=158 or (e[0]+e[1])%4==0}
    fixed={e for e in reference if e[0] not in open_vertices or e[1] not in open_vertices}
    var=sorted(e for e in opts if e not in fixed and all(v in open_vertices for v in e))
    admissible=(not (fixed-hold)) and (hold-fixed).issubset(var)
    F=np.array(sorted(fixed),dtype=np.int32).reshape(-1,2)
    E=np.array(var,dtype=np.int32).reshape(-1,2)
    C=np.array([opts[e] for e in var],dtype=np.int64)
    refcost=sum(w0[e] for e in reference-fixed)
    return F,E,C,refcost,hold_delta,admissible
def trial(seed,n,width,policy,duration):
    F,E,C,ref,known,admissible=instance(seed,n,width,policy)
    need=2-np.bincount(F.ravel(),minlength=n)
    k=len(E); idx=np.repeat(np.arange(k),2)
    H=coo_matrix((np.ones(2*k),(E.ravel(),idx)),shape=(n,k)).tocsr()
    wanted=np.flatnonzero(need!=0)
    assert np.all(need>=0)
    H=H[wanted]
    fixed=coo_matrix((np.ones(len(F)),(F[:,0],F[:,1])),shape=(n,n)).tocsr()
    mat=vstack([H,coo_matrix(C.reshape(1,-1))],format='csr')
    lo=np.r_[need[wanted],-np.inf];hi=np.r_[need[wanted],ref-1]
    end=time.monotonic()+duration
    seen=set();status='limit';d=None;history=[]
    while end-time.monotonic()>.12:
        ans=milp(C,integrality=np.ones(k),bounds=Bounds(0,1),constraints=LinearConstraint(mat,lo,hi),options={'time_limit':min(75,end-time.monotonic()),'threads':1,'mip_rel_gap':0})
        if ans.status==2:
            status='solver-infeasible';break
        if ans.x is None:break
        select=np.rint(ans.x).astype(np.int64)
        exact=mat@select
        if np.max(np.abs(ans.x-select))>1.e-6 or np.any(exact<lo) or np.any(exact>hi):break
        u,v=E[select==1].T
        assert np.all(np.bincount(np.r_[F.ravel(),u,v],minlength=n)==2)
        q=coo_matrix((np.ones(len(u)),(u,v)),shape=(n,n)).tocsr()
        m,labels=connected_components(fixed+q,directed=False)
        val=int(C@select)-ref;history.append([int(m),val])
        if m==1:
            status='verified-improvement';d=val
            break
        a,b=labels[E[:,0]],labels[E[:,1]]
        different=np.flatnonzero(a!=b)
        ext=coo_matrix((np.ones(2*len(different)),(np.r_[a[different],b[different]],np.tile(different,2))),shape=(m,k)).tocsr()
        add=[]
        for j in range(m):
            h=np.flatnonzero(labels==j).astype('<i4').tobytes()
            if h in seen:continue
            seen.add(h);add.append(j)
        if not add:break
        mat=vstack([mat,ext[add]],format='csr');lo=np.r_[lo,np.full(len(add),2)];hi=np.r_[hi,np.full(len(add),np.inf)]
    return dict(seed=seed,n=n,k=k,policy=policy,budget=duration,status=status,verified_delta=d,known_delta=known,known_admissible=admissible,history=history)
def main():
    p=argparse.ArgumentParser()
    p.add_argument('--part',type=int,required=True);p.add_argument('--policy',type=int,required=True)
    p.add_argument('--seconds',type=int,required=True);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--smoke',action='store_true'); a=p.parse_args()
    assert a.policy in range(4) and 0<=a.part<20 and a.seconds>0
    scale=[320,640] if a.smoke else [1200,2400,4800,9600,19200,38400]
    start=time.monotonic();records=[]
    for i,n in enumerate(scale):
        remain=a.seconds-(time.monotonic()-start)
        if remain<.5:break
        width=[8,12,16,24,32][a.part%5]
        for j in range(1 if a.smoke else 3):
            remain=a.seconds-(time.monotonic()-start)
            if remain<.5:break
            seed=649127877 +1597*a.part+1847*i+99563*j
            row=trial(seed,n,width,a.policy,min(3 if a.smoke else 900,remain));records.append(row)
            target=a.output.with_suffix('.tmp')
            target.write_text(json.dumps(dict(records=records),separators=(',',':'))+'\n')
            target.replace(a.output)
    assert records
    if a.smoke:
        assert all(r['known_admissible']==(a.policy!=0) for r in records)
        if a.policy==1:assert any(r['status']=='verified-improvement' for r in records)
if __name__=='__main__':main()
