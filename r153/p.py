import hashlib, itertools, json, sys

def load(a,b):
    raw=open(a,'rb').read()
    g=json.loads(raw)
    c=json.load(open(b))
    assert hashlib.sha256(raw).hexdigest()==c['sha256']
    n=g['n']; edges=g['edges']; base=g['base']
    assert [tuple(e[:2]) for e in edges]==list(itertools.combinations(range(n),2))
    E={(u,v):w for u,v,w in edges}; P={tuple(e) for e in g['pins']}
    T={(i,i+1) for i in range(n-1)}|{(0,n-1)}
    assert P<=T and sum(E[e] for e in T)==base==c['base']
    y=c['y']; D=c['D']; Q=list(map(set,c['cuts'])); L=c['multipliers']
    assert D>0 and len(y)==n and len(L)==len(Q) and all(l>=0 for l in L)
    assert all(0<len(q)<n and q<=set(range(n)) for q in Q)
    rc={e:w*D-y[e[0]]-y[e[1]]-sum(l for q,l in zip(Q,L) if (e[0] in q)!=(e[1] in q)) for e,w in E.items()}
    B=2*(sum(y)+sum(L))+sum(r if e in P else min(0,r) for e,r in rc.items())
    assert B==c['bound_numerator']
    S=(base-1)*D-B; assert S>=0
    return n,E,P,Q,L,rc,S,base

def prepare(a,b,k):
    n,E,P,Q,L,rc,S,base=load(a,b)
    # The indices refer solely to the graph loaded above.
    X=[0, 1, 2, 3, 4, 143, 144, 145, 146, 147, 169, 170, 171, 172, 173, 174, 227, 228, 229, 230, 231, 232, 234, 235, 236, 237, 238, 240, 241, 242, 243, 244, 287, 288, 289, 290, 291, 305, 306, 307, 308, 309, 345, 346, 347, 348, 349]
    if k==1:
        assert n==351 and len(X)==47 and all((i,i+1) in E and (i,i+1) not in P for i in X)
    Z={e for e,r in rc.items() if e not in P and r>S}
    A=P|{e for e,r in rc.items() if e not in P and r<-S}
    V=sorted(set(E)-Z-A); I={e:i for i,e in enumerate(V)}
    loss=sum(max(0,rc[e]) for e in A-P)+sum(max(0,-rc[e]) for e in Z)
    rows=[]
    def row(H,lo,hi,mul=0,even=0):
        c=len(H&A); ids=[I[e] for e in sorted(H) if e in I]
        rows.append((lo,hi,mul,even,c,ids))
    for u in range(n): row({e for e in E if u in e},2,2)
    for q,l in zip(Q,L):
        if l:
            row({(u,v) for u,v in E if (u in q)!=(v in q)},2,2+2*(S//(2*l)),l,1)
    if k==1: row({(i,i+1) for i in X},0,len(X)-1)
    print(n,len(V),len(A),len(rows),S-loss,base-1)
    for e in V: print(*e,E[e],rc[e])
    for e in sorted(A): print(*e,E[e])
    for lo,hi,mul,even,c,ids in rows: print(lo,hi,mul,even,c,len(ids),*ids)

if __name__=='__main__': prepare(sys.argv[1],sys.argv[2],int(sys.argv[3]))
