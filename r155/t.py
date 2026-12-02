import itertools,json,random,subprocess,sys
G=random.Random(155)
ports=tuple(range(6)); ext={(1,2),(3,4),(0,5)}
pairings=[]
for p in itertools.permutations(ports):
    E={tuple(sorted(p[i:i+2])) for i in (0,2,4)}
    if E&ext: continue
    E=tuple(sorted(E))
    if E not in pairings:pairings.append(E)
assert len(pairings)==8
for z in range(24):
    k=3;N=6+3*k
    w=[[0]*N for _ in range(N)]
    for i,j in itertools.combinations(range(N),2):w[i][j]=w[j][i]=G.randrange(1,60)
    b=sum(w[2*i][6+i*k]+w[2*i+1][6+(i+1)*k-1]+sum(w[x][x+1] for x in range(6+i*k,6+(i+1)*k-1)) for i in range(3))
    raw='1\n'+f'0 {k} {b}\n'+'\n'.join(' '.join(map(str,row)) for row in w)+'\n'
    s=json.loads(subprocess.check_output([sys.argv[1]],input=raw,text=True))
    def price(a,A,b):
        return min(sum(w[x][y] for x,y in itertools.pairwise((a,*q,b))) for q in itertools.permutations(A))
    mc=[10**9,10**9]
    for move in itertools.product(range(3),repeat=3):
        A=[[6+i*3,8+i*3] for i in range(3)]
        for i,j in enumerate(move):A[j].append(7+i*3)
        B=[{(a,b):price(a,v,b) for a,b in itertools.combinations(ports,2)} for v in A]
        i=int(move!=(0,1,2))
        mc[i]=min(mc[i],*(sum(B[j][p] for j,p in zip(perm,E)) for E in pairings for perm in itertools.permutations(range(3))))
    assert mc==[s['fixed']['cost'],s['moved']['cost']],(z,mc,s)
    for i,x in enumerate(('fixed','moved')):
        q=s[x]['paths'];assert sorted(v for p in q for v in p)==list(range(N))
        assert tuple(sorted(tuple(sorted((p[0],p[-1]))) for p in q)) in pairings
        assert sum(w[a][b] for p in q for a,b in itertools.pairwise(p))==mc[i]
print('24 brute force cases OK')
