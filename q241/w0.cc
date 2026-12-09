#include<bits/stdc++.h>
using namespace std;using ll=long long;using U=uint64_t;
struct Edge{int a,b,w,t;};
using Pair=array<int,2>;
template<class T> void get(ifstream&f,vector<T>&v,int n){v.resize(n);if(!f.read((char*)v.data(),ll(n)*sizeof(T)))throw runtime_error("truncated");}
int n;vector<Edge>E;vector<Pair>F;vector<int>C;unordered_map<U,int>ix;vector<vector<int>>N;vector<int>tag;
U key(int a,int b){if(a>b)swap(a,b);return (U(a)<<32)|U(b);}
vector<int> route(const vector<int>&s){
 vector<Pair>adj(n,{-1,-1});auto set=[&](int a,int b){auto &q=adj[a];assert(q[1]==-1);if(q[0]<0)q[0]=b;else{assert(q[0]!=b);q[1]=b;}};
 for(auto [a,b]:F){set(a,b);set(b,a);}
 for(int j:s){auto [a,b,w,t]=E[j];set(a,b);set(b,a);}
 vector<int>R;vector<char>mark(n);
 int z=0,last=-1;while(!mark[z]){mark[z]=1;R.push_back(z);auto [a,b]=adj[z];assert(a>=0&&b>=0);int q=(a!=last?a:b);last=z;z=q;}
 assert(z==0&&R.size()==size_t(n));return R;
}
vector<array<int,6>>P;
void pat(int m,array<int,6>&p,int j){
 if(m==63){
  int uf[6];iota(uf,uf+6,0);
  auto r=[&](int i){while(i!=uf[i])i=uf[i];return i;};
  for(int t=0;t<3;t++){uf[r(2*t+1)]=r((2*t+2)%6);uf[r(p[2*t])]=r(p[2*t+1]);}
  for(int t=1;t<6;t++)if(r(t)!=r(0))return;
  P.push_back(p);return;
 }
 int a=0;while(m&(1<<a))a++;
 for(int b=a+1;b<6;b++)if(!(m&(1<<b))&&a/2!=b/2){p[j]=a;p[j+1]=b;pat(m|(1<<a)|(1<<b),p,j+2);}
}
template<int K> struct Pat{
 using A=array<int,2*K>;vector<A>P;
 void gen(int m,A &p,int j){
  if(m==(1<<(2*K))-1){
   int uf[2*K];iota(uf,uf+2*K,0);
   auto r=[&](int i){while(i!=uf[i])i=uf[i];return i;};
   for(int t=0;t<K;t++){uf[r(2*t+1)]=r((2*t+2)%(2*K));uf[r(p[2*t])]=r(p[2*t+1]);}
   for(int t=1;t<2*K;t++)if(r(t)!=r(0))return;
   P.push_back(p);return;
  }
  int a=0;while(m&(1<<a))a++;
  for(int b=a+1;b<2*K;b++)if(!(m&(1<<b))&&a/2!=b/2){p[j]=a;p[j+1]=b;gen(m|(1<<a)|(1<<b),p,j+2);}
 }
 Pat(){A p;gen(0,p,0);}
};
struct Move{int d=1e9,k=0;int cut[5]{},add[5]{};U sig=0;};
U seed=0;
U rand64(){seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;return seed;}
U mix(U x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
int lookup(int a,int b){
 auto p=ix.find(key(a,b));return p==ix.end()?-1:p->second;
}
int main(int argc,char**argv){
 if(argc!=6)return 1;
 int input=0,lane=atoi(argv[2]),duration=atoi(argv[3]),target=atoi(argv[4]);string f=argv[5];
 ifstream file(argv[1],ios::binary);array<ll,5>header;if(!file.read((char*)header.data(),40))return 2;
 n=header[0];ll base=header[4];get(file,F,header[1]);get(file,E,header[2]);get(file,C,header[3]);
 N.resize(n);ix.reserve(E.size()*2);
 for(int j=0;j<int(E.size());j++){
  auto [a,b,w,t]=E[j];assert(0<=a&&a<b&&b<n&&w>=0&&ix.emplace(key(a,b),j).second);
  N[a].push_back(b);N[b].push_back(a);if(t)tag.push_back(j);
 }
 for(auto [a,b]:F)assert(!ix.count(key(a,b)));
 assert(tag.size()>500);
 array<int,6>p;pat(0,p,0);assert(P.size()==4);
 Pat<4> P4;Pat<5> P5;assert(!P4.P.empty()&&!P5.P.empty());
 seed=1289281250007ULL+23663ULL*lane+31889ULL*input;
 int bestedit=0;vector<char>isOrig(E.size());for(int j:C)isOrig[j]=1;int iter=0,steps2=0,steps3=0,resets=0,posv=0;ll tries2=0,tries3=0,valid2=0,valid3=0,tries4=0,tries5=0,valid45=0;
 vector<int>best=C,cur=C,R=route(C),point(n),slot(n);ll best0=base,score=base;
 vector<char>sel(E.size());for(int j:C)sel[j]=1;
 unordered_set<U>tabu,statehash;auto now=[](){return chrono::steady_clock::now();};auto until=now()+chrono::seconds(duration);
 auto reset=[&](){cur=best;R=route(cur);score=best0;fill(sel.begin(),sel.end(),0);for(int k:cur)sel[k]=1;resets++;};
 auto save=[&](){
  ofstream out(f+".tmp");out<<"{\"arm\":"<<input<<",\"lane\":"<<lane<<",\"best\":"<<best0-base<<",\"score\":"<<score-base<<",\"steps2\":"<<steps2<<",\"steps3\":"<<steps3<<",\"tries2\":"<<tries2<<",\"tries3\":"<<tries3<<",\"valid2\":"<<valid2<<",\"valid3\":"<<valid3<<",\"tries4\":"<<tries4<<",\"tries5\":"<<tries5<<",\"valid45\":"<<valid45<<",\"iterations\":"<<iter<<",\"resets\":"<<resets<<",\"positive_moves\":"<<posv<<",\"states\":"<<statehash.size()<<",\"selected\":[";
  for(int j=0;j<int(best.size());j++){if(j)out<<",";out<<best[j];}out<<"]}\n";out.close();rename((f+".tmp").c_str(),f.c_str());
 };
 assert(accumulate(C.begin(),C.end(),0LL,[](ll x,int j){return x+E[j].w;})==base);
 auto nonadj=[&](int a,int b){int k=abs(a-b);return 1<k&&k<n-1;};
 for(;now()<until;iter++){
  if(iter&&iter%34==0)reset();
  for(int i=0;i<n;i++){point[R[i]]=i;slot[i]=lookup(R[i],R[(i+1)%n]);}
  int cap=(iter%34<=5?0:((lane%3==0)?8:(lane%3==1)?3:14));
  if(iter%34>=27)cap=0;
  if(score-best0>22)cap=-1;
  Move B;int ties=0;
  auto visit=[&](int d,int k,int *cut,int *add){
   if(d>cap||d>B.d)return;
   U h=0;
   for(int i=0;i<k;i++){if(add[i]<0||sel[add[i]])return;h^=mix((U)add[i]+72091ULL);}
   if(tabu.count(h)&&d>=0)return;
   if(d<B.d)ties=0;
   if(!ties||rand64()%++ties==0){
    B.d=d;B.k=k;B.sig=h;copy(cut,cut+k,B.cut);copy(add,add+k,B.add);
    if(!ties)ties=1;
   }
  };
  unordered_set<U>pairs;pairs.reserve(10000);vector<int>seen(n,-1);int stamp=0;
  for(int t=0;t<1150;t++){
   int j=(t%3==0?tag[rand64()%tag.size()]:rand64()%E.size());if(sel[j])continue;
   int A=point[E[j].a],D=point[E[j].b];
   for(int x:{A,(A+n-1)%n})for(int y:{D,(D+n-1)%n}){
    int a=min(x,y),b=max(x,y);if(!nonadj(a,b)||slot[a]<0||slot[b]<0||!pairs.insert(key(a,b)).second)continue;
    int anchors[4]={R[a],R[(a+1)%n],R[b],R[(b+1)%n]};
    int da=lookup(anchors[0],anchors[2]),db=lookup(anchors[1],anchors[3]);tries2++;
    if(da>=0&&db>=0){
     valid2++;int cut[]={slot[a],slot[b]},add[]={da,db};
     visit(E[da].w+E[db].w-E[cut[0]].w-E[cut[1]].w,2,cut,add);
    }
    if(lane==0||lane==3)continue;
    ++stamp;
    for(int u:anchors)for(int v:N[u])for(int c:{point[v],(point[v]+n-1)%n}){
     if(seen[c]==stamp)continue;seen[c]=stamp;
     if(!nonadj(a,c)||!nonadj(b,c)||slot[c]<0)continue;
     int q[]={a,b,c};sort(q,q+3);int V[6],W[6][6],cut[3];
     for(int k=0;k<3;k++){V[2*k]=R[q[k]];V[2*k+1]=R[(q[k]+1)%n];cut[k]=slot[q[k]];}
     for(int i=0;i<6;i++)for(int j=i+1;j<6;j++)W[i][j]=lookup(V[i],V[j]);
     int debt=E[cut[0]].w+E[cut[1]].w+E[cut[2]].w;
     for(auto &p:P){
      tries3++;int z[3],g=0;bool ok=true;
      for(int k=0;k<3;k++){int u=p[2*k],v=p[2*k+1];assert(u<v);int h=W[u][v];if(h<0){ok=false;break;}z[k]=h;g+=E[h].w;}
      if(ok){valid3++;visit(g-debt,3,cut,z);}
     }
    }
   }
   if((t%40)==0&&now()>=until)break;
  }
  // Construct a connected cut menu by walking across viable alternate edges.
  // Non-pairable four/five-cut changes are priced jointly, never accepted as rings.
  auto compound=[&](auto &patterns,int k,int budget){
   for(int z=0;z<budget;z++){
    int p[5],V[10],A[5],WW[10][10];ll debt=0;
    const auto &rt=E[tag[rand64()%tag.size()]];
    p[0]=(point[rt.a]+n-int(rand64()%2))%n;
    p[1]=(point[rt.b]+n-int(rand64()%2))%n;
    if(slot[p[0]]<0||slot[p[1]]<0||!nonadj(p[0],p[1]))continue;
    int i=2;
    for(;i<k;i++){
     bool got=false;
     for(int m=0;m<18;m++){
      int at=p[rand64()%i];const vector<int>& nn=N[R[(at+rand64()%2)%n]];
      if(nn.empty())continue;
      int r=(point[nn[rand64()%nn.size()]]+n-int(rand64()%2))%n;
      if(slot[r]<0)continue;bool ok=true;for(int u=0;u<i;u++)ok&=nonadj(p[u],r);
      if(!ok)continue;p[i]=r;got=true;break;
     }
     if(!got)break;
    }
    if(i!=k)continue;
    sort(p,p+k);
    for(i=0;i<k;i++){V[2*i]=R[p[i]];V[2*i+1]=R[(p[i]+1)%n];debt+=E[A[i]=slot[p[i]]].w;}
    int have=0;for(i=0;i<2*k;i++)for(int j=i+1;j<2*k;j++){int h=WW[i][j]=(i/2==j/2?-1:lookup(V[i],V[j]));have+=h>=0&&!sel[h];}
    if(have<k)continue;
    for(auto &b:patterns){
     if(k==4)tries4++;else tries5++;
     int add[5],sum=0;bool ok=true;
     for(i=0;i<k;i++){int j=add[i]=WW[b[2*i]][b[2*i+1]];if(j<0||sel[j]){ok=false;break;}sum+=E[j].w;}
     if(ok){valid45++;visit(sum-debt,k,A,add);}
    }
    if((z%32)==0&&now()>=until)break;
   }
  };
  if(lane%2==0){compound(P4.P,4,2700);if(iter%5==1)compound(P5.P,5,1700);}
  else{compound(P5.P,5,3200);if(iter%3==1)compound(P4.P,4,1500);}
  if(B.k==0){if(score>best0)reset();if(iter%5==0)tabu.clear();continue;}
  tabu.insert(B.sig);
  for(int j=0;j<B.k;j++){assert(sel[B.cut[j]]&&!sel[B.add[j]]);sel[B.cut[j]]=0;sel[B.add[j]]=1;}
  steps2+=B.k==2;steps3+=B.k==3;posv+=B.d>0;
  cur.clear();for(int j=0;j<int(sel.size());j++)if(sel[j])cur.push_back(j);
  score+=B.d;
  R=route(cur);U h=0;for(int j:cur)h^=mix(j+1);statehash.insert(h);
  int edit=0;for(int j:cur)edit+=!isOrig[j];if(score<best0||(score==best0&&edit>bestedit)){best0=score;best=cur;bestedit=edit;}
  if(iter%6==0||score<base)save();
  if(score<=base+target)break;
 }
 assert(accumulate(best.begin(),best.end(),0LL,[](ll x,int j){return x+E[j].w;})==best0);route(best);save();
}
