#include <bits/stdc++.h>
using namespace std;
constexpr int INF=1000000000;
struct S{int mask,cost;array<int,3> path;};
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream in(argv[1],ios::binary);
 auto get=[&](){int x=0;in.read((char*)&x,4);return x;};
 int n=get(),m=get(),k=get(),base=get();
 if(!in||n<4||n>18||m<1||m>70||k<3||k>10)return 2;
 int P=2*k,all=(1<<n)-1;
 vector<vector<int>> D(n,vector<int>(n)), A(P,vector<int>(P)),G(P,vector<int>(n));
 for(auto&r:D)for(auto&c:r)c=get();
 vector<vector<int>> U(m,vector<int>(2*n+2));
 for(auto&r:U)for(auto&c:r)c=get();
 for(auto&r:A)for(auto&c:r)c=get();
 for(auto&r:G)for(auto&c:r)c=get();
 if(!in||in.peek()!=EOF)return 2;
 auto choices=[&](int cap,int w,const int*l,const int*r){
  vector<S> q{{0,0,{-1,-1,-1}}};
  for(int a=0;a<n;a++)q.push_back({1<<a,l[a]+r[a]-w,{a,-1,-1}});
  for(int a=0;cap>=2&&a<n;a++)for(int b=a+1;b<n;b++){
   array<int,3> p{a,b,-1},s{b,a,-1};
   int v=l[a]+D[a][b]+r[b]-w,t=l[b]+D[b][a]+r[a]-w;
   q.push_back({(1<<a)|(1<<b),min(v,t),v<=t?p:s});
  }
  for(int a=0;cap>=3&&a<n;a++)for(int b=a+1;b<n;b++)for(int c=b+1;c<n;c++){
   array<int,3> p{a,b,c},s=p;int val=INF;
   do {
    int t=l[p[0]]+D[p[0]][p[1]]+D[p[1]][p[2]]+r[p[2]]-w;
    if(t<val)val=t,s=p;
   }while(next_permutation(p.begin(),p.end()));
   q.push_back({(1<<a)|(1<<b)|(1<<c),val,s});
  }
  return q;
 };
 vector<vector<S>> hosts;
 for(auto&r:U){
  if(r[0]<1||r[0]>2)return 2;
  hosts.push_back(choices(r[0],r[1],r.data()+2,r.data()+2+n));
 }
 vector<vector<S>> span(P*P);
 for(int a=0;a<P;a++)for(int b=a+1;b<P;b++)span[a*P+b]=choices(3,A[a][b],G[a].data(),G[b].data());
 auto walk=[&](vector<int>&f,const vector<S>&q,vector<unsigned short>*back){
  vector<int> g(all+1,INF);
  if(back)back->assign(all+1,0);
  for(int i=0;i<q.size();i++){
   int u=q[i].mask,rem=all^u,v=q[i].cost;
   for(int a=rem;;a=(a-1)&rem){
    if(f[a]<INF&&f[a]+v<g[a|u]){
     g[a|u]=f[a]+v;
     if(back)(*back)[a|u]=i;
    }
    if(!a)break;
   }
  }
  f.swap(g);
 };
 vector<int>E(all+1,INF);E[0]=0;
 for(auto const&h:hosts)walk(E,h,nullptr);
 auto which=[&](int a,int b){return min(a,b)*P+max(a,b);};
 // Any vector of integer prices is valid for this lower bound, even an inaccurate one.
 vector<vector<int>> lambda(4,vector<int>(n));
 for(int i=0;i<n;i++){
  lambda[0][i]=0;
  lambda[1][i]=E[1<<i];
  lambda[2][i]=E[all]-E[all^(1<<i)];
  lambda[3][i]=(lambda[1][i]+lambda[2][i])/2;
  for(auto&v:lambda)v[i]=clamp(v[i],-200000,200000);
 }
 vector<vector<int>> L(4,vector<int>(P*P,INF));
 vector<int> ext(4,INF);
 for(int t=0;t<4;t++){
  vector<int> pot(all+1);for(int x=1;x<=all;x++){int y=x&-x;pot[x]=pot[x^y]+lambda[t][__builtin_ctz(y)];}
  for(int x=0;x<=all;x++)ext[t]=min(ext[t],E[x]>=INF?INF:E[x]-pot[x]);
  ext[t]+=pot[all];
  for(int j=0;j<span.size();j++)for(auto const&u:span[j])L[t][j]=min(L[t][j],u.cost-pot[u.mask]);
 }
 struct C{int extra;vector<pair<int,int>> pairs;};
 auto value=[&](const C &c){
  auto f=E;for(auto [a,b]:c.pairs)walk(f,span[which(a,b)],nullptr);
  return f[all]+c.extra;
 };
 C c{0,{}};
 for(int h=0;h<k;h++){int a=(2*h+2)%P,b=(2*h+3)%P;c.extra+=A[a][b];c.pairs.emplace_back(a,b);}
 int best=value(c);
 if(best>base)return 4;
 long long traversed=1,pruned=0,steps=0;
 vector<vector<int>> memo(4,vector<int>(1<<P,INT_MIN));
 vector<vector<int>> Q(4,vector<int>(P*P,INF));
 for(int v=0;v<4;v++){
  memo[v][0]=0;
  for(int a=0;a<P;a++)for(int b=a+1;b<P;b++)
   Q[v][a*P+b]=A[a][b]+L[v][a*P+b];
 }
 vector<int> mate(P,-1);
 for(int j=0;j<k;j++){int a=2*j+1,b=(2*j+2)%P;mate[a]=b;mate[b]=a;}
 function<int(int,int)> matching=[&](int v,int mask){
  int &out=memo[v][mask];if(out!=INT_MIN)return out;
  int p=mask&-mask;int a=__builtin_ctz(p);mask^=p;
  out=INF;
  for(int t=mask;t;t&=t-1){
   int q=t&-t,b=__builtin_ctz(q);
   if(mate[a]==b)continue;
   int u=matching(v,mask^q);
   if(u<INF)out=min(out,u+Q[v][which(a,b)]);
  }
  return out;
 };
 vector<long long> count(k);count[0]=1;
 for(int j=1;j<k;j++)count[j]=count[j-1]*2*j;
 vector<pair<int,int>> route;
 array<int,4> cost{};
 constexpr int start=1;
 function<void(int,int,int,int)> seek=[&](int remain,int mask,int tail,int direct){
  steps++;
  auto n=__builtin_popcount((unsigned)remain);
  int low=INT_MIN;
  for(int v=0;v<4;v++){
   int u=matching(v,mask);
   if(u>=INF){low=INF;break;}
   low=max(low,ext[v]+cost[v]+u);
  }
  if(low>=best){pruned+=count[n];return;}
  if(!remain){
   // The all-forward original orientation was evaluated as a first step.
   bool is_original=true;
   for(auto [a,b]:route)is_original &= ((a^1)==b);
   is_original &= ((tail^1)==start);
   if(is_original){pruned++;return;}
   route.emplace_back(tail,start);
   C proposal{direct+A[tail][start],route};int u=value(proposal);
   if(u<best){best=u;c=move(proposal);}
   route.pop_back();traversed++;
   return;
  }
  vector<array<int,4>> next;
  for(int t=remain;t;t&=t-1){
   int z=t&-t,j=__builtin_ctz(z);
   for(int f=0;f<2;f++){
    int u=2*j+1,v=(2*j+2)%P;
    if(f)swap(u,v);
    int order=Q[2][which(tail,u)];
    next.push_back({order,z,u,v});
   }
  }
  sort(next.begin(),next.end());
  for(auto [order,z,head,end]:next){
   auto p=which(tail,head);
   for(int v=0;v<4;v++)cost[v]+=Q[v][p];
   route.emplace_back(tail,head);
   seek(remain^z,mask^(1<<tail)^(1<<head),end,direct+A[tail][head]);
   route.pop_back();
   for(int v=0;v<4;v++)cost[v]-=Q[v][p];
  }
 };
 seek(((1<<k)-1)^1,(1<<P)-1,2,0);
 // The original layout was counted both in the start solution and in the search
 // subdivision; do not double-charge it in the final totals.
 pruned--;
 if(traversed+pruned!=count[k-1])return 8;
 vector<int> f(all+1,INF);f[0]=0;
 vector<vector<unsigned short>> back(m+k);
 for(int q=0;q<m;q++)walk(f,hosts[q],&back[q]);
 for(int q=0;q<k;q++){
  auto [a,b]=c.pairs[q];walk(f,span[which(a,b)],&back[m+q]);
 }
 if(f[all]+c.extra!=best||traversed+pruned!=count[k-1])return 6;
 vector<vector<int>> parts(m+k);
 int rest=all;
 for(int q=m+k-1;q>=0;q--){
  const vector<S>* p;
  bool flip=false;
  if(q<m)p=&hosts[q];else{auto [a,b]=c.pairs[q-m];p=&span[which(a,b)];flip=a>b;}
  auto u=(*p)[back[q][rest]];rest^=u.mask;
  for(int a:u.path)if(a>=0)parts[q].push_back(a);
  if(flip)reverse(parts[q].begin(),parts[q].end());
 }
 if(rest)return 7;
 cout<<"{\"n\":"<<n<<",\"bins\":"<<m<<",\"ports\":"<<P<<",\"layouts\":"<<count[k-1]<<",\"evaluated\":"<<traversed<<",\"pruned\":"<<pruned<<",\"branch_checks\":"<<steps<<",\"optimum\":"<<best<<",\"delta\":"<<best-base<<",\"pairs\":[";
 for(int i=0;i<k;i++){if(i)cout<<",";auto [a,b]=c.pairs[i];cout<<"["<<a<<","<<b<<"]";}
 cout<<"],\"parts\":[";
 for(int h=0;h<m+k;h++){if(h)cout<<',';cout<<'[';for(int i=0;i<parts[h].size();i++){if(i)cout<<',';cout<<parts[h][i];}cout<<']';}
 cout<<"]}\n";
}
