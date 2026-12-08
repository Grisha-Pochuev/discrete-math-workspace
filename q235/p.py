import os,sys,json,time,hashlib,hmac,subprocess,base64,gzip
from pathlib import Path
import numpy as np
from scipy.optimize._highspy._core import _Highs, HighsLp, MatrixFormat, HighsVarType, HighsStatus
import struct
def unpack(data):
    h,n,f,e,c0,c1,c2=struct.unpack_from('<4I3q',data)
    assert h==0x51323335 and 2<n<65536 and 0<f<n and 0<e<350000 and len(data)==40+4*f+9*e
    assert 0<c0<c1<c2<2**53
    F=np.frombuffer(data,dtype='<u2',offset=40,count=2*f).reshape(-1,2)
    E=np.frombuffer(data,dtype=np.dtype([('u','<u2'),('v','<u2'),('w','<u4'),('f','u1')]),offset=40+4*f)
    return dict(n=n,base=c2,fixed=F.tolist(),edges=np.column_stack([E['u'],E['v'],E['w'],E['f']]).tolist(),limits=[c0,c1,c2])

def get_cycles(n,F,E,chosen):
    adj=[[] for _ in range(n)]
    for a,b in F:
        adj[a].append(b);adj[b].append(a)
    for i in chosen:
        a,b,*_=E[i];adj[a].append(b);adj[b].append(a)
    assert all(len(q)==2 and q[0]!=q[1] for q in adj)
    seen=set();out=[]
    for a in range(n):
        if a in seen:continue
        seq=[];u=a;prev=-1
        while u not in seen:
            seen.add(u);seq.append(u);v=adj[u][0] if adj[u][0]!=prev else adj[u][1];prev,u=u,v
        assert u==a
        out.append(seq)
    return out

def solve(z,mode,budget,cap=None,distinct=False,prefer=0):
    start=time.monotonic()
    n,base,F,E=(z[k] for k in ('n','base','fixed','edges'))
    assert mode in range(4)
    F=list(map(tuple,F));E=list(map(tuple,E));A,B,W,K=np.asarray(E,dtype=np.int64).T
    e=len(E);assert n>=3 and e>0 and all(0<=a<b<n for a,b in F) and np.all((0<=A)&(A<B)&(B<n))
    assert len(set(F)|set(zip(A,B)))==len(F)+e and np.all((K&~3)==0) and np.all(W>=0)
    need=np.full(n,2)
    for a,b in F:need[a]-=1;need[b]-=1
    assert min(need)>=0
    tags=np.flatnonzero(K&1)
    assert np.all((K&~1)==0)
    lo,hi=((0,len(tags)),(1,8),(9,20),(21,len(tags)))[mode]
    if lo>len(tags):return dict(state='Empty',cuts=0,steps=0,seconds=0,lo=lo,hi=hi),None
    hi=min(hi,len(tags))
    h=_Highs()
    def check(v):assert v in (HighsStatus.kOk,HighsStatus.kWarning),v
    for a,b in [('output_flag',False),('threads',1),('random_seed',int(z['seed'])+mode),('mip_rel_gap',0.),('mip_abs_gap',0.)]:
        check(h.setOptionValue(a,b))
    lp=HighsLp();lp.num_col_=e;lp.num_row_=n;lp.col_cost_=W.astype(float) if not prefer else -100000*(K&1).astype(float)+W.astype(float)/max(1.,float(W.sum()))
    lp.col_lower_=np.zeros(e);lp.col_upper_=np.ones(e);lp.row_lower_=need.astype(float);lp.row_upper_=need.astype(float)
    lp.integrality_=[HighsVarType.kInteger]*e
    mat=lp.a_matrix_;mat.format_=MatrixFormat.kColwise;mat.start_=np.arange(0,2*e+1,2,dtype='int32')
    mat.index_=np.column_stack((A,B)).ravel().astype('int32');mat.value_=np.ones(2*e)
    check(h.passModel(lp))
    def row(cols,coef,a,b):
        cols=np.asarray(cols,dtype='int32');check(h.addRow(a,b,len(cols),cols,coef))
    lim=z['limits'][1] if cap is None else cap
    nz=np.flatnonzero(W);row(nz,W[nz].astype(float),-float('inf'),float(lim))
    row(tags,np.ones(len(tags)),float(lo),float(hi))
    cuts=set();steps=0;state='Budget'
    for m in z.get('masks',()):
        side=np.unpackbits(np.frombuffer(m,dtype='u1'),count=n).astype(bool)
        if side[0]:side=~side
        key=np.packbits(side).tobytes()
        if key in cuts or not side.any():continue
        cnt=2-sum(bool(side[i]!=side[j]) for i,j in F)
        if cnt<=0:continue
        cols=np.flatnonzero(side[A]!=side[B])
        row(cols,np.ones(len(cols)),float(cnt),float('inf'))
        cuts.add(key)
    while (left:=start+budget-time.monotonic())>0.15:
        check(h.setOptionValue('time_limit',left));check(h.run());steps+=1
        state=h.modelStatusToString(h.getModelStatus())
        if state not in ('Optimal','Time limit reached','Iteration limit reached','Solution limit reached'):break
        sol=h.getSolution()
        if not sol.value_valid:break
        vals=np.asarray(sol.col_value)
        if vals.shape!=(e,) or np.max(np.abs(vals-np.rint(vals)))>1e-5:break
        ix=np.flatnonzero(vals>0.5)
        cycles=get_cycles(n,F,E,ix)
        cost=int(W[ix].sum());t=int(np.count_nonzero(K[ix]&1))
        if cost>lim or not lo<=t<=hi:
            state='Numerical guard';break
        if len(cycles)==1:
            raw=json.dumps(ix.tolist(),separators=(',',':')).encode()
            w=dict(edge_indices=ix.tolist(),cost=cost,tag_count=t,sha256=hashlib.sha256(raw).hexdigest(),
                   model_minimal=(state=='Optimal'))
            return dict(state='Candidate',cuts=len(cuts),steps=steps,seconds=round(time.monotonic()-start,2),lo=lo,hi=hi),w
        if state!='Optimal':break
        ct=0
        for seq in cycles:
            side=np.zeros(n,dtype='bool');side[seq]=True
            if side[0]:side=~side
            key=np.packbits(side).tobytes()
            if key in cuts:continue
            cnt=2-sum(bool(side[i]!=side[j]) for i,j in F)
            assert cnt>0
            cols=np.flatnonzero(side[A]!=side[B])
            row(cols,np.ones(len(cols)),float(cnt),float('inf'))
            cuts.add(key);ct+=1
        assert ct>0
    return dict(state=state,cuts=len(cuts),steps=steps,seconds=round(time.monotonic()-start,2),lo=lo,hi=hi),None

def seal(payload,key):
    msg=gzip.compress(json.dumps(payload,separators=(',',':')).encode(),mtime=0)
    k=os.urandom(64);iv=os.urandom(16)
    enc=subprocess.run(['openssl','enc','-aes-256-ctr','-K',k[:32].hex(),'-iv',iv.hex()],input=msg,stdout=subprocess.PIPE,check=True).stdout
    tag=hmac.digest(k[32:],b'q235v1'+iv+enc,'sha256')
    wrap=subprocess.run(['openssl','pkeyutl','-encrypt','-pubin','-inkey',str(key),'-pkeyopt','rsa_padding_mode:oaep','-pkeyopt','rsa_oaep_md:sha256'],
                        input=k,stdout=subprocess.PIPE,check=True).stdout
    return [base64.b64encode(x).decode() for x in (wrap,iv,enc,tag)]
if __name__=='__main__':
    p,mode,budget,key,rep,*private=sys.argv[1:]
    raw=Path(p).read_bytes();mode=int(mode);z=unpack(raw);limit=float(budget)
    ident=hashlib.sha256(raw).hexdigest();z['seed']=47389+1201*int(rep)
    if os.environ.get('Q235_MASKS'):
        pkt=gzip.decompress(Path(os.environ['Q235_MASKS']).read_bytes())
        assert len(pkt)%((z['n']+7)//8)==0
        sz=(z['n']+7)//8
        z['masks']=[pkt[i:i+sz] for i in range(0,len(pkt),sz)]
    start=time.monotonic();history=[];best=None
    for j in (0,1,2):
        remain=limit-(time.monotonic()-start)
        if remain<=1:break
        sb=min(remain,limit*(0.39 if j in (0,1) else 1))
        info,w=solve(z,mode,sb,cap=z['limits'][j],prefer=(int(rep)%2 if j==2 else 0))
        history.append(dict(step=j,**info))
        if w is not None:
            w.update(input_sha256=ident,mode=mode,stage=j)
            if best is None or (w['cost'],-w['tag_count'])<(best['cost'],-best['tag_count']):best=w
        if d:=os.environ.get('Q235_CHECKPOINT'):
            rec=dict(history=history,input_sha256=ident,mode=mode)
            if best:rec['sealed']=seal(best,key)
            f=Path(d);tmp=f.with_suffix('.tmp');tmp.write_text(json.dumps(rec,separators=(',',':'))+'\n');tmp.replace(f)
        if best and best['cost']<=z['limits'][0]:break
    r=dict(history=history,input_sha256=ident,mode=mode)
    if best:
        if private==['--private']:r['witness']=best
        else:r['sealed']=seal(best,key)
    print(json.dumps(r,separators=(',',':')),flush=True)
