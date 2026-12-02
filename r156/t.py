import itertools,json,random,subprocess,sys
rng=random.Random(156)
n=8;V=range(n);E=lambda a,b:tuple(sorted((a,b)))
T={E(i,(i+1)%n) for i in V}
F=[({E(a,b) for a,b in itertools.pairwise((0,*p,0))}) for p in itertools.permutations(range(1,n)) if p[0]<p[-1]]
anchors=(0,2,4)
for t in range(24):
 W=[[0]*n for _ in V]
 for a,b in itertools.combinations(V,2):W[a][b]=W[b][a]=rng.randrange(0,100)
 raw=[f'{n} {n}',' '.join(map(str,anchors))]+[f'{i} {(i+1)%n} 1' for i in V]+[' '.join(map(str,r)) for r in W]+[' '.join(str(int(E(i,j) in T)) for j in V) for i in V]
 inp='\n'.join(raw)+'\n'
 a=[json.loads(l) for s in range(3) for l in subprocess.check_output([sys.argv[1],str(s),'3'],input=inp,text=True).splitlines()]
 b={(i,k):[] for i in anchors for k in [4,5]}
 for q in F:
  cut=T-q; k=len(cut)
  if k not in [4,5]:continue
  cost=sum(W[u][v] for u,v in q-T)-sum(W[u][v] for u,v in cut)
  for i in anchors:
   if E(i,(i+1)%n) in cut:b[i,k].append(cost)
 for (i,k),v in b.items():
  rs=[j for j in a if j['anchor']==i and j['stage']==k]
  assert sum(j['cases'] for j in rs)==len(list(itertools.combinations(range(1,n),k-1)))
  ws=[j['min'] for j in rs if j['min'] is not None]
  assert min(ws,default=None)==min(v,default=None),(i,k,ws,min(v,default=None))
print('24 full permutation cases passed')
