import itertools,json,random,subprocess
rng=random.Random(74153)
for t in range(120):
    n=rng.randrange(4,8)
    E=list(itertools.combinations(range(n),2))
    w=[rng.randrange(0,22) for _ in E]; W=dict(zip(E,w))
    cycle=sorted({tuple(sorted((i,(i+1)%n))) for i in range(n)})
    pins=set(rng.sample(cycle,rng.randrange(0, min(5,n))))
    F=sorted(pins); V=[e for e in E if e not in pins]
    extra=set(rng.sample(E,rng.randrange(2,len(E))))
    lim=rng.randrange(1,len(extra)+1)
    cap=sum(W[e] for e in cycle)+rng.randrange(-15,8)
    cuts=[set(rng.sample(range(n),rng.randrange(1,n))) for _ in range(3)]
    y=[rng.randrange(-2,6) for _ in range(n)]
    lam=[rng.randrange(1,4) for _ in cuts]
    rc={e:W[e]-y[e[0]]-y[e[1]]-sum(l for q,l in zip(cuts,lam) if (e[0] in q)!=(e[1] in q)) for e in E}
    B=2*(sum(y)+sum(lam))+sum(rc[e] if e in pins else min(0,rc[e]) for e in E)
    S=cap-B
    rows=[]
    def add(H,lo,hi,mu=0,even=0):
        ix=[i for i,e in enumerate(V) if e in H]
        rows.append((lo,hi,mu,even,len(pins&H),len(ix),*ix))
    for i in range(n):add({e for e in E if i in e},2,2)
    for q,l in zip(cuts,lam):add({(i,j) for i,j in E if (i in q)!=(j in q)},2,n,l,1)
    add(extra,0,lim)
    lines=[(n,len(V),len(F),len(rows),S,cap)]+[(*e,W[e],rc[e]) for e in V]+[(*e,W[e]) for e in F]+rows
    buf=''.join(' '.join(map(str,k))+'\n' for k in lines)
    expected=False
    for p in itertools.permutations(range(1,n)):
        v=(0,*p)
        et={tuple(sorted((v[i],v[(i+1)%n]))) for i in range(n)}
        if pins<=et and len(et&extra)<=lim and sum(W[e] for e in et)<=cap:
            expected=True;break
    hit=False
    for p in range(4):
        out=subprocess.check_output([__import__('sys').argv[1],str(p),'2','10'],input=buf,text=True)
        a=json.loads(out)
        assert a['status']!='budget'
        if a['status']=='found':
            hit=True
            assert len(a['edges'])==n
            et={tuple(sorted(e)) for e in a['edges']}
            assert pins<=et and len(et&extra)<=lim and sum(W[e] for e in et)==a['cost']<=cap
            assert all(sum(i in e for e in et)==2 for i in range(n))
            seen={0}
            while (nu:=seen|{x for e in et if seen.intersection(e) for x in e})!=seen: seen=nu
            assert len(seen)==n
    assert hit==expected, (t,hit,expected)
print('120 cases OK')
