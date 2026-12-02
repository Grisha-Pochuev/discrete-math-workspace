#include <bits/stdc++.h>
using namespace std;
constexpr int INF=1000000000;
struct S{int mask,cost;array<int,3> path;};
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream in(argv[1],ios::binary);
 auto get=[&](){int x=0;in.read((char*)&x,4);return x;};
 int n=get(),m=get(),k=get(),base=get();
 if(!in||n<4||n>18||m<1||m>70||k<3||k>6)return 2;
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
 struct C {int lower,extra;vector<pair<int,int>> pairs;};
 vector<C> candidates;
 vector<int> order(k);iota(order.begin(),order.end(),0);
 int incumbent_index=-1;
 do{
  for(int f=0;f<(1<<(k-1));f++){
   vector<int> u(k),v(k);
   for(int i=0;i<k;i++){
    int j=order[i];u[i]=2*j+1;v[i]=(2*j+2)%P;
    if(i>0&&((f>>(i-1))&1))swap(u[i],v[i]);
   }
   C p{0,0,{}};
   for(int i=0;i<k;i++){int a=v[i],b=u[(i+1)%k];p.pairs.emplace_back(a,b);p.extra+=A[a][b];}
   int lower=INT_MIN;
   for(int t=0;t<4;t++){
    int v=ext[t];for(auto [a,b]:p.pairs)v+=L[t][which(a,b)];
    lower=max(lower,v);
   }
   p.lower=p.extra+lower;
   if(incumbent_index<0)incumbent_index=candidates.size();
   candidates.push_back(move(p));
  }
 }while(next_permutation(order.begin()+1,order.end()));
 auto value=[&](const C&p){auto f=E;for(auto [a,b]:p.pairs)walk(f,span[which(a,b)],nullptr);return f[all]+p.extra;};
 int j=incumbent_index,best=value(candidates[j]),priced=1,pruned=0;
 if(best>base)return 4;
 vector<int> seq(candidates.size());iota(seq.begin(),seq.end(),0);
 sort(seq.begin(),seq.end(),[&](int i,int j){return tie(candidates[i].lower,i)<tie(candidates[j].lower,j);});
 for(int i:seq)if(i!=incumbent_index){
  auto &p=candidates[i];
  if(p.lower>=best){pruned++;continue;}
  int z=value(p);priced++;
  if(z<best)best=z,j=i;
 }
 vector<int> f(all+1,INF);f[0]=0;
 vector<vector<unsigned short>> back(m+k);
 for(int q=0;q<m;q++)walk(f,hosts[q],&back[q]);
 auto &c=candidates[j];
 for(int q=0;q<k;q++){
  auto [a,b]=c.pairs[q];walk(f,span[which(a,b)],&back[m+q]);
 }
 if(f[all]+c.extra!=best||priced+pruned!=candidates.size())return 6;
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
 cout<<"{\"n\":"<<n<<",\"bins\":"<<m<<",\"ports\":"<<P<<",\"layouts\":"<<candidates.size()<<",\"evaluated\":"<<priced<<",\"pruned\":"<<pruned<<",\"optimum\":"<<best<<",\"delta\":"<<best-base<<",\"pairs\":[";
 for(int i=0;i<k;i++){if(i)cout<<",";auto [a,b]=c.pairs[i];cout<<"["<<a<<","<<b<<"]";}
 cout<<"],\"parts\":[";
 for(int h=0;h<m+k;h++){if(h)cout<<',';cout<<'[';for(int i=0;i<parts[h].size();i++){if(i)cout<<',';cout<<parts[h][i];}cout<<']';}
 cout<<"]}\n";
}
