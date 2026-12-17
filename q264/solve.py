from pathlib import Path
import argparse, hashlib, json, os, sys, time, warnings
import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp
from scipy.sparse import coo_matrix, csr_matrix, vstack
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

def main():
    p=argparse.ArgumentParser()
    p.add_argument("input",type=Path)
    p.add_argument("output",type=Path)
    p.add_argument("--seconds",type=int,default=20100)
    p.add_argument("--threads",type=int,default=4)
    a=p.parse_args()
    with np.load(a.input,allow_pickle=False) as b0:
        u,v,w,d,g,base=(b0[t].astype('i8') for t in ('u','v','w','d','g','b'))
    nv=len(d); ng=int(g.max())+1; nr=len(w); base=int(base[0])
    assert nv>1 and nr>1 and ng>1 and np.all(g[u]!=g[v]) and int(d.sum())==2*ng
    cols=np.arange(nr);gu,gv=g[u],g[v]
    degree=coo_matrix((np.ones(2*nr),(np.r_[u,v],np.r_[cols,cols])),shape=(nv,nr)).tocsr()
    score=csr_matrix(w.reshape(1,-1)); cost=w.astype(float)
    deadline=time.monotonic()+a.seconds
    cut=[]; seen=set()
    a.output.mkdir(parents=True,exist_ok=True)
    sha=hashlib.sha256(a.input.read_bytes()).hexdigest()
    key=serialization.load_pem_public_key(Path(__file__).with_name('replay-public.pem').read_bytes())
    result=dict(input_sha256=sha,status='timeout',rounds=0,cuts=0,cap=a.seconds)
    np.random.seed(int(sha[:8],16))
    for n in range(5000):
        rem=deadline-time.monotonic()
        if rem<1:break
        M=vstack([degree,score,*cut],format='csr')
        lo=np.r_[d,-np.inf,np.full(len(cut),2)]
        hi=np.r_[d,base-1,np.full(len(cut),np.inf)]
        with warnings.catch_warnings():
            warnings.simplefilter("ignore",RuntimeWarning)
            z=milp(cost,integrality=np.ones(nr,dtype='i1'),bounds=Bounds(0,1),
                   constraints=LinearConstraint(M,lo,hi),
                   options={'time_limit':rem,'threads':a.threads,'mip_rel_gap':0.0,'random_seed':int(sha[:7],16)})
        result.update(rounds=n+1,cuts=len(cut),solver_status=int(z.status),
                      numeric_dual_delta=(round(float(z.mip_dual_bound-base),6)
                        if getattr(z,'mip_dual_bound',None) is not None and np.isfinite(z.mip_dual_bound) else None))
        if z.status==2:
            result['status']='model_infeasible';break
        if z.x is None:
            result['status']='limit' if z.status==1 else 'undetermined'
            break
        at=z.x>.5
        if not np.array_equal(np.bincount(np.r_[u[at],v[at]],minlength=nv),d):
            result['status']='invalid_numeric_witness';break
        if int(w[at].sum())>=base:
            result['status']='invalid_numeric_objective';break
        par=list(range(ng))
        def root(j):
            while par[j]!=j:
                par[j]=par[par[j]];j=par[j]
            return j
        for j,k in zip(gu[at],gv[at]):par[root(int(j))]=root(int(k))
        groups=np.array([root(j) for j in range(ng)])
        parts=np.unique(groups)
        if len(parts)==1:
            nonce=os.urandom(12); sk=AESGCM.generate_key(bit_length=256)
            ek=key.encrypt(sk,padding.OAEP(mgf=padding.MGF1(hashes.SHA256()),algorithm=hashes.SHA256(),label=None))
            payload=json.dumps({'sha256':sha,'selected':np.flatnonzero(at).tolist(),'delta':int(w[at].sum()-base)}).encode()
            (a.output/'candidate.bin').write_bytes(ek+nonce+AESGCM(sk).encrypt(nonce,payload,sha.encode()))
            result.update(status='candidate',delta=int(w[at].sum()-base));break
        nd=0
        for j in parts:
            X=groups==j
            if X[0]:X=~X
            k=X.tobytes()
            if k in seen:continue
            seen.add(k)
            ids=np.flatnonzero(X[gu]!=X[gv])
            cut.append(csr_matrix((np.ones(len(ids)),(np.zeros(len(ids),dtype=int),ids)),shape=(1,nr)))
            nd+=1
        print(json.dumps(dict(step=n+1,parts=len(parts),cuts=len(cut),state=z.status)),flush=True)
        if not nd:
            result['status']='repeated_partition';break
    (a.output/'result.json').write_text(json.dumps(result,sort_keys=True)+'\n')
    print(json.dumps(result,sort_keys=True),flush=True)
if __name__=='__main__':main()
