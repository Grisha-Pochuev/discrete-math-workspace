import itertools,json,struct,sys
z=sys.stdin.buffer.read()
n,base,k=struct.unpack_from('<HqH',z)
p=12
pins=[]
for j in range(k):
 i,l=struct.unpack_from('<HH',z,p);p+=4
 pins.append([i,l])
E=[];v=0
for i,j in itertools.combinations(range(n),2):
 if j==i+1:v=0
 x,=struct.unpack_from('<h',z,p);p+=2
 if x==-32768:
  x,=struct.unpack_from('<i',z,p);p+=4
 v+=x;E.append([i,j,v])
assert p==len(z) and min(e[2] for e in E)>=0
sys.stdout.write(json.dumps(dict(n=n,base=base,complete=True,edges=E,pins=pins),separators=(',',':')))
