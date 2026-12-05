import hashlib,json,sys,time
import numpy as np
from scipy.optimize._highspy._core import _Highs, HighsLp, MatrixFormat, HighsVarType, HighsStatus

def band(k,m):
    return 1+(k-1)*m//4,(k-1)*(m+1)//4

def solve(z,mode,seconds,detail=False,witness_cap=64):
    start=time.monotonic()
    n,b,k,F,E=(z[t] for t in ('n','base','delta','fixed','edges'))
    assert mode in range(4) and witness_cap>0 and n>=3 and all(c>=0 for *_,c,f in E)
    lo,hi=band(k,mode)
    if lo>hi:return dict(lo=lo,hi=hi,state='Empty band',witnesses=[])
    F=[tuple(v) for v in F]
    Fset={tuple(sorted(e)) for e in F}
    keys=[(u,v) for u,v,_,_ in E]
    assert len(set(keys))==len(keys) and len(Fset)==len(F) and not (Fset&set(keys))
    assert all(0<=u<v<n for u,v in keys) and all(0<=u<v<n for u,v in Fset)
    need=np.full(n,2.)
    for i,j in F:need[i]-=1;need[j]-=1
    assert min(need)>=0
    A,B,C,M=np.asarray(E,dtype='int64').T
    m=len(E)
    orig=set(np.flatnonzero(M&1).tolist())
    warm=set(np.flatnonzero(M&2).tolist())
    tags=set(np.flatnonzero(M&16).tolist())
    novelty=set(range(m))-orig-warm
    assert tags and tags<=warm and not (tags&orig)
    ones=np.ones(m);idx=np.arange(m,dtype='int32');objective=C.astype(float)*(n+1)
    def cycles(s):
        adj=[[] for _ in range(n)]
        for a,b0 in F:adj[a].append(b0);adj[b0].append(a)
        for j in s:
            a,b0=int(A[j]),int(B[j]);adj[a].append(b0);adj[b0].append(a)
        assert all(len(q)==2 for q in adj)
        done=set();parts=[]
        for a in range(n):
            if a in done:continue
            u=a;last=-1;s0=[]
            while u not in done:
                done.add(u);s0.append(u)
                v=adj[u][0] if adj[u][0]!=last else adj[u][1]
                last,u=u,v
            assert u==a
            parts.append(s0)
        return parts
    def cost(s):
        return sum(int(C[i]) for i in s)
    assert cost(orig)==cost(warm)==b and len(cycles(orig))==len(cycles(warm))==1
    h=_Highs()
    def ck(x):
        assert x in (HighsStatus.kOk,HighsStatus.kWarning),x
    for p,v in [('output_flag',False),('threads',1),('random_seed',int(z['seed'])+mode),('mip_rel_gap',0.),('mip_abs_gap',0.)]:
        ck(h.setOptionValue(p,v))
    lp=HighsLp();lp.num_col_=m;lp.num_row_=n
    lp.col_cost_=objective;lp.col_lower_=np.zeros(m);lp.col_upper_=ones
    lp.row_lower_=need;lp.row_upper_=need;lp.integrality_=[HighsVarType.kInteger]*m
    mat=lp.a_matrix_;mat.format_=MatrixFormat.kColwise
    mat.start_=np.arange(0,2*m+1,2,dtype='int32')
    mat.index_=np.column_stack((A,B)).ravel().astype('int32');mat.value_=np.ones(2*m)
    ck(h.passModel(lp))
    def row(cols,coef,low,high):
        cols=np.asarray(cols,dtype='int32');ck(h.addRow(low,high,len(cols),cols,coef))
    nz=np.flatnonzero(C);row(nz,C[nz].astype(float),-float('inf'),float(b+3))
    row(sorted(tags),np.ones(len(tags)),float(lo),float(hi))
    pool=set()
    def separation(side):
        S=set(side)
        if 0 in S:S=set(range(n))-S
        key=tuple(sorted(S))
        if key in pool:return False
        pool.add(key)
        ok=np.zeros(n,dtype='bool');ok[list(key)]=True
        required=2-sum(ok[i]!=ok[j] for i,j in F)
        if required<=0:return False
        cols=np.flatnonzero(ok[A]!=ok[B])
        row(cols,np.ones(len(cols)),float(required),float('inf'))
        return True
    cuts=sum(separation(side) for side in z['cuts'])
    remaining=novelty.copy();W=[];steps=0;state='Budget'
    while remaining and len(W)<witness_cap:
        found=False
        # Keep prior rows: each remaining set is a subset of its predecessor.
        r=sorted(remaining)
        row(r,np.ones(len(r)),1.,float('inf'))
        obj=objective.copy();obj[r]-=1.
        ck(h.changeColsCost(m,idx,obj))
        while (left:=seconds+start-time.monotonic())>0.15:
            ck(h.setOptionValue('time_limit',left))
            st=h.run();steps+=1
            state=h.modelStatusToString(h.getModelStatus())
            ck(st)
            if state not in ('Optimal','Time limit reached','Iteration limit reached','Solution limit reached'):break
            sol=h.getSolution()
            if not sol.value_valid:break
            vals=np.asarray(sol.col_value)
            if vals.shape!=(m,) or np.max(np.abs(vals-np.rint(vals)))>1e-5:break
            w=set(np.flatnonzero(vals>0.5).tolist());parts=cycles(w)
            if len(parts)>1:
                if state!='Optimal':break
                added=sum(separation(p) for p in parts)
                assert added>0
                cuts+=added
                continue
            gain=w&remaining;weight=cost(w);kept=len(w&tags)
            assert gain and weight<=b+3 and lo<=kept<=hi
            canon=json.dumps(sorted(w),separators=(',',':')).encode()
            a=dict(delta=weight-b,kept=kept,new=len(gain),novel=len(w&novelty),
                   removed_from_a=len(orig-w),removed_from_b=len(warm-w),
                   sha256=hashlib.sha256(canon).hexdigest(),
                   min_cost=(state=='Optimal'))
            if detail:a.update(order=parts[0],edge_indices=sorted(w))
            W.append(a);remaining-=gain;found=True
            break
        else:
            state='Budget';break
        if not found or state!="Optimal":
            break
        # Continuing requires that this iteration found a witness, not a stale incumbent.
    if not remaining:state='All outside indices covered'
    elif len(W)==witness_cap:state='Witness limit'
    return dict(state=state,lo=lo,hi=hi,cuts=cuts,steps=steps,elapsed=round(time.monotonic()-start,2),
                outside_count=len(novelty),outside_covered=len(novelty)-len(remaining),witnesses=W)

if __name__=='__main__':
    p,mode,s,*flags=sys.argv[1:]
    z=json.load(open(p)) if p.endswith('.json') else __import__('bins').decode(open(p,'rb').read())
    print(json.dumps(solve(z,int(mode),float(s),'--detail' in flags),separators=(',',':')),flush=True)
