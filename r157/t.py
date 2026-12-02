import itertools,json,random,subprocess,sys
rng=random.Random(157)
P=list(itertools.combinations(range(4),2)); pts=[list(range(4*a,4*a+4)) for a in range(4)]
adj={tuple(sorted((v,x[(j+1)%4]))) for x in pts for j,v in enumerate(x)}
choices=[]
for a in (2,3):
 for loop in (False,True):
  if loop:
   e=(0,1,1,1,1,0);l=tuple(int(i==a) for i in range(4))
  elif a==2:e=(0,1,1,0,2,1);l=(0,0,0,0)
  else:e=(1,0,1,0,1,2);l=(0,0,0,0)
  c=tuple((2*l[i]+sum(k for k,t in zip(e,P) if i in t))//2 for i in range(4))
  if sorted(c)==[1,1,1,2] and c[0]==c[1]==1:choices.append((e,l,c))
def mat(xs):
 if not xs:yield ();return
 u,*ys=xs
 for v in ys:
  for z in mat([x for x in ys if x!=v]):yield ((u,v),*z)
def cc(e):
 s={0}
 while (t:=s|{a for T in e if s.intersection(T) for a in T})!=s:s=t
 return len(s)==16
for i in range(16):
 e,l,C=choices[i%len(choices)]
 W=[[0]*16 for _ in range(16)]
 for a,b in itertools.combinations(range(16),2):W[a][b]=W[b][a]=rng.randrange(1,80)
 banks=[[(x[0],x[1]),(x[1],x[2])] for x in pts]
 rows=['0 16',' '.join(map(str,C)),' '.join(map(str,e+l)),'2 2 2 2']+[f'{u} {v}' for L in banks for u,v in L]+[' '.join(map(str,r)) for r in W]+[' '.join(str(int(tuple(sorted((u,v))) in adj)) for v in range(16)) for u in range(16)]
 rep=[json.loads(subprocess.check_output([sys.argv[1],str(k),'3'],input='\n'.join(rows)+'\n',text=True)) for k in range(3)]
 bb=[]
 for cuts in itertools.product(*(list(itertools.combinations(z,c)) for z,c in zip(banks,C))):
  rem={tuple(sorted(p)) for p in itertools.chain.from_iterable(cuts)}
  old=adj-rem;base=sum(W[u][v] for u,v in rem)
  V=list(itertools.chain.from_iterable(tuple(p) for p in rem))
  for raw in mat(list(range(10))):
   add={tuple(sorted((V[u],V[v]))) for u,v in raw}
   if len(add)!=5 or add&adj or any(u==v for u,v in add):continue
   P0=[];Q=[0]*4
   for u,v in add:
    a,b=u//4,v//4
    if a==b:Q[a]+=1
    else:P0.append((a,b))
   if tuple(P0.count(t) for t in P)!=e or tuple(Q)!=l:continue
   if cc(old|add):bb.append(sum(W[u][v] for u,v in add)-base)
 x=min((r['min'] for r in rep if r['min'] is not None),default=None)
 assert sum(r['cases'] for r in rep)==8
 assert x==min(bb,default=None),(i,x,min(bb,default=None))
print('16 physical enumeration fixtures passed')
