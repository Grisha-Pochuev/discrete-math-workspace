#include <bits/stdc++.h>
#include <sys/resource.h>
using namespace std;
using P=pair<int,int>;
using M=array<P,3>;
using Key=tuple<int,int,int>;
using Block=vector<int>;
constexpr int INF=1000000000;
vector<M> makepairs(){
 vector<M> good;M m;
 function<void(int,int)> rec=[&](int bit,int k){
  if(k==3){
   int g[6][2], seen=0,u=0,last=-1;
   for(int i=0;i<3;i++){auto [a,b]=m[i];g[a][0]=b;g[b][0]=a;
    a=2*i+1;b=2*((i+1)%3);g[a][1]=b;g[b][1]=a;
   }
   for(int t=0;t<6;t++){if(seen&(1<<u))return;seen|=1<<u;
       int z=g[u][g[u][0]==last];last=u;u=z;}
   if(u==0)good.push_back(m);
   return;
  }
  int x=__builtin_ctz(unsigned(63^bit));
  for(int y=x+1;y<6;y++)if(!(bit&(1<<y))){m[k]={x,y};rec(bit|(1<<x)|(1<<y),k+1);}
 };
 rec(0,0);if(good.size()!=8)throw runtime_error("invalid layout");
 return good;
}
struct Solver{
 int k,b;
 vector<vector<int>> w;
 using Scores=array<array<int,6>,6>;
 map<Block,Scores> cache;
 const vector<M>& L;
 Solver(int k,int b,vector<vector<int>>w,const vector<M>&L):k(k),b(b),w(move(w)),L(L){}
 // For a fixed left port, a subset and the final interior label define a state.
 vector<int> dp(const Block&C,int src,vector<signed char>*prev=nullptr){
  int n=C.size(), lim=1<<n;
  vector<int> d(lim*n,INF);
  if(prev)prev->assign(lim*n,-1);
  vector<int> iw(n*n);
  for(int i=0;i<n;i++)for(int j=0;j<n;j++)iw[i*n+j]=w[C[i]][C[j]];
  for(int i=0;i<n;i++)d[(1<<i)*n+i]=w[src][C[i]];
  for(int mask=1;mask<lim-1;mask++)for(unsigned ii=mask;ii;ii&=ii-1){
   int i=__builtin_ctz(ii),z=d[mask*n+i],*ds=&iw[i*n];
   if(z==INF)continue;
   for(unsigned jj=(lim-1)^mask;jj;jj&=jj-1){
    int j=__builtin_ctz(jj),p=(mask|(1<<j))*n+j,v=z+ds[j];
    if(v<d[p]){d[p]=v;if(prev)(*prev)[p]=i;}
   }
  }
  return d;
 }
 const Scores& price(const Block&C){
  if(auto x=cache.find(C);x!=cache.end())return x->second;
  Scores A{}; int n=C.size(),off=((1<<n)-1)*n;
  for(int a=0;a<5;a++){
   auto D=dp(C,a);
   for(int b=a+1;b<6;b++){int v=INF;
    for(int i=0;i<n;i++)v=min(v,D[off+i]+w[C[i]][b]);
    A[a][b]=A[b][a]=v;
   }
  }
  return cache.emplace(C,A).first->second;
 }
 vector<int> path(const Block&C,int a,int b){
  int n=C.size(),mask=(1<<n)-1;
  vector<signed char> p;auto d=dp(C,a,&p);
  int i=-1,val=INF;
  for(int j=0;j<n;j++)if(d[mask*n+j]+w[C[j]][b]<val){val=d[mask*n+j]+w[C[j]][b];i=j;}
  vector<int> out{b};
  while(i>=0){out.push_back(C[i]);int j=p[mask*n+i];mask^=1<<i;i=j;}
  if(mask)throw runtime_error("broken reconstruction");
  out.push_back(a);reverse(out.begin(),out.end());
  return out;
 }
 struct Ans{int val=INF,code=-1,layout=-1;array<int,3>perm{};array<Block,3> parts;};
 static int transfer(int code){return (code%3!=0)+((code/3)%3!=1)+(code/9!=2);}
 array<Block,3> blocks(int code){
  array<Block,3> g;
  for(int i=0;i<3;i++){
   for(int j=0;j<k;j++)if(j!=k/2)g[i].push_back(6+i*k+j);
   g[code%3].push_back(6+i*k+k/2);code/=3;
  }
  for(auto&v:g)sort(v.begin(),v.end());
  return g;
 }
 array<Ans,2> solve(){
  array<Ans,2> best;
  int real=0;
  for(int i=0;i<3;i++){
   real+=w[2*i][6+i*k]+w[2*i+1][6+(i+1)*k-1];
   for(int j=0;j<k-1;j++)real+=w[6+i*k+j][6+i*k+j+1];
  }
  if(real!=b)throw runtime_error("bad reference");
  for(int code=0;code<27;code++){
   auto C=blocks(code);int moved=transfer(code);
   const Scores *q[3];for(int i=0;i<3;i++)q[i]=&price(C[i]);
   for(int id=0;id<(int)L.size();id++){
    array<int,3> perm{0,1,2};
    do{
     int v=0;
     for(int t=0;t<3;t++){auto[a,b]=L[id][t];v+=(*q[perm[t]])[a][b];}
     auto &r=best[moved>0];
     if(v<r.val)r={v,code,id,perm,C};
    }while(next_permutation(perm.begin(),perm.end()));
   }
  }
  if(best[0].val>b)throw runtime_error("reference missed");
  return best;
 }
 void emit(ostream& o,const Ans&a){
  o<<"{\"cost\":"<<a.val<<",\"code\":"<<a.code<<",\"layout\":"<<a.layout<<",\"paths\":[";
  vector<int> seen(6+3*k);
  int c=0;
  for(int j=0;j<3;j++){
   auto [u,v]=L[a.layout][j];auto p=path(a.parts[a.perm[j]],u,v);
   o<<(j?",[":"[");
   for(size_t t=0;t<p.size();t++){
    if(t)c+=w[p[t-1]][p[t]];
    seen[p[t]]++;o<<(t?",":"")<<p[t];
   }
   o<<"]";
  }
  if(c!=a.val||any_of(seen.begin(),seen.end(),[](int n){return n!=1;}))throw runtime_error("invalid witness");
  o<<"]}";
 }
};
int main(){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 auto L=makepairs();
 int n;if(!(cin>>n)||n<1||n>100)return 2;
 for(int h=0;h<n;h++){
  int ix,k,b;if(!(cin>>ix>>k>>b)||k<3||k>13)return 2;
  int l=6+3*k;vector<vector<int>>w(l,vector<int>(l));for(auto&v:w)for(int&a:v)if(!(cin>>a)||a<0||a>1000000)return 2;
  auto t=chrono::steady_clock::now();
  Solver S(k,b,move(w),L);auto best=S.solve();
  cout<<"{\"index\":"<<ix<<",\"k\":"<<k<<",\"base\":"<<b<<",\"sets\":"<<S.cache.size()<<",\"fixed\":";S.emit(cout,best[0]);cout<<",\"moved\":";S.emit(cout,best[1]);
  cout<<",\"ms\":"<<chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now()-t).count()<<"}"<<endl;
 }
 string extra;if(cin>>extra)return 2;
}
