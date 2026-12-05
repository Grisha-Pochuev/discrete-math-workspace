from itertools import permutations,combinations
from random import Random
from solve import solve,band
for k in range(1,81):
    assert [x for i in range(4) for x in range(band(k,i)[0],band(k,i)[1]+1)]==list(range(1,k))

def ring(p):
    return {tuple(sorted(e)) for e in zip(p,p[1:]+p[:1])}

n=8;V=list(range(n));A=ring(V);B=ring([0,2,4,6,1,3,5,7]);tags=B-A
layouts=[ring([0]+list(s)) for s in permutations(V[1:]) if s[0]<s[-1]]
pairs=list(combinations(V,2));rng=Random(219);observed=set()
for j in range(8):
    F=sorted(A&B)[:j%2]
    keys=[e for e in pairs if e not in F]
    price={e:(10 if e in (A|B) else rng.randint(2+2*j,21+j)) for e in keys}
    b=10*(n-len(F));N=set(keys)-(A|B)
    v=dict(n=n,base=b,delta=len(tags),seed=j,fixed=F,cuts=[[1,4,5]],
           edges=[[*e,price[e],int(e in A)+2*int(e in B)+16*int(e in tags)] for e in keys])
    for m in range(4):
        lo,hi=band(len(tags),m)
        good=[(sum(price[e] for e in s-set(F)),s-set(F)) for s in layouts
              if set(F)<=s and lo<=len(s&tags)<=hi]
        good=[(w,s) for w,s in good if w<=b+3]
        left=N.copy()
        p=solve(v,m,20,detail=True)
        for out in p['witnesses']:
            cand=[(weight,-len(s&left)) for weight,s in good if s&left]
            s={keys[i] for i in out['edge_indices']}
            assert s==ring(out['order'])-set(F)
            assert len(s)==n-len(F)
            assert (out['delta']+b,-out['new'])==min(cand)
            assert (out['delta']+b,s) in good and out['min_cost']
            left-=s
        assert p['outside_covered']==len(N-left)
        assert not any(s&left for _,s in good),(j,m,p)
        observed.add(bool(p['witnesses']))
assert observed=={True,False}
print("32 exact enumeration controls passed")
