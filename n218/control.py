from itertools import permutations, combinations
from random import Random
from solve import solve, band

for d in range(1,81):
    merged = [k for m in range(4) for k in range(band(d,m)[0],band(d,m)[1]+1)]
    assert merged == list(range(1,d))

def ring(p):
    return {tuple(sorted(e)) for e in zip(p,p[1:]+p[:1])}

rng=Random(218)
n=8
vertices=list(range(n))
F=ring(vertices)
B=ring([0,2,4,6,1,3,5,7])
T=B-F
orig=[]
layouts=[ring([0]+list(s)) for s in permutations(vertices[1:]) if s[0]<s[-1]]
pairs=list(combinations(vertices,2))
observed=set()
for j in range(7):
    var={e:(10 if e in (F|B) else rng.randint(2+2*j,21+j)) for e in pairs}
    data=dict(n=n,base=80,delta=len(T),seed=j,fixed=[],cuts=[],
              edges=[[*e,var[e],int(e in F)+2*int(e in B)+16*int(e in T)] for e in pairs])
    for m in range(4):
        lo,hi=band(data['delta'],m)
        costs=[sum(var[e] for e in x) for x in layouts if lo<=len(x&T)<=hi]
        expect=min(costs,default=80)
        out=solve(data,m,12,detail=True)
        assert bool(out.get('connected'))==(expect<80),(m,j,out,expect)
        if expect<80:
            assert out['cost']==expect and out['connected_opt']
            cyc=ring(out['order']);assert sum(var[e] for e in cyc)==expect and lo<=len(cyc&T)<=hi
        else:
            assert out['state']=='Infeasible',(j,m,out)
        observed.add(expect<80)
assert observed=={True,False}
print("28 independent exact cycle controls passed")
