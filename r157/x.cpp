#include <bits/stdc++.h>
using namespace std;
using P=pair<int,int>;
struct Input{
 int id,n; array<int,4> count,sz;array<int,10> q;vector<vector<P>> cuts;
 vector<vector<int>> w;vector<vector<int>> h;array<int,10> owner{};
};
int catid(int i,int j){if(i>j)swap(i,j);if(i==j)return 6+i;return i==0?j-1:i==1?j+1:5;}
vector<array<P,5>> patterns(Input &d){
 vector<P> path;int p=0;
 for(int i=0;i<4;i++){for(int k=0;k<d.count[i];k++){
  d.owner[2*(p+k)]=d.owner[2*(p+k)+1]=i;
  path.push_back({2*(p+k)+1,2*(p+(k+1)%d.count[i])});
 }p+=d.count[i];}
 array<int,5> order{0,1,2,3,4};
 set<array<P,5>> L;
 do for(int b=0;b<16;b++){
  array<P,5> q,z;
  for(int i=0;i<5;i++){q[i]=path[order[i]];if(i&&(b>>(i-1)&1))swap(q[i].first,q[i].second);}
  array<int,10> count{};
  for(int i=0;i<5;i++){
   int u=q[i].second,v=q[(i+1)%5].first;
   count[catid(d.owner[u],d.owner[v])]++;
   z[i]={min(u,v),max(u,v)};
  }
  if(count!=d.q)continue;
  sort(z.begin(),z.end());L.insert(z);
 }while(next_permutation(order.begin()+1,order.end()));
 return {L.begin(),L.end()};
}
struct Opt{uint64_t cases=0;int best=INT_MAX;array<P,5> add{};array<vector<int>,4> cut;};
void test(Input &d,const vector<array<P,5>>& L,array<vector<int>,4>&A,Opt &B){
 ++B.cases;
 int p[10],off=0,base=0;
 for(int i=0;i<4;i++)for(int x:A[i]){auto[u,v]=d.cuts[i][x];p[off++]=u;p[off++]=v;base+=d.w[u][v];}
 int T[100];
 for(int i=0;i<10;i++)for(int j=i+1;j<10;j++){
  int u=p[i],v=p[j];T[10*i+j]=(u==v||d.h[u][v])?1000000:d.w[u][v];
 }
 for(auto& q:L){
  int w=0;for(auto[u,v]:q){w+=T[10*u+v];if(w>=1000000||(B.best!=INT_MAX&&w>=base+B.best))break;}
  if(w>=1000000||w-base>=B.best)continue;
  array<P,5> add;int j=0;
  for(auto[u,v]:q)add[j++]={min(p[u],p[v]),max(p[u],p[v])};
  sort(add.begin(),add.end());if(adjacent_find(add.begin(),add.end())!=add.end())continue;
  B.best=w-base;B.cut=A;B.add=add;
 }
}
int main(int argc,char**argv){
 if(argc!=3)return 2;
 int sh=stoi(argv[1]),m=stoi(argv[2]);if(sh<0||m<=0||sh>=m)return 2;
 Input d;if(!(cin>>d.id>>d.n)||d.n<10||d.n>300)return 2;
 for(int&a:d.count)if(!(cin>>a)||a<1||a>2)return 2;
 if(accumulate(d.count.begin(),d.count.end(),0)!=5||d.count[0]!=1||d.count[1]!=1)return 2;
 for(int&a:d.q)if(!(cin>>a)||a<0||a>5)return 2;
 for(int&a:d.sz)if(!(cin>>a)||a<1||a>80)return 2;
 for(int a:d.sz){
  vector<P> V(a);for(auto &[u,v]:V)if(!(cin>>u>>v)||u<0||u>=d.n||v<0||v>=d.n||u==v)return 2;
  d.cuts.push_back(move(V));
 }
 d.w.assign(d.n,vector<int>(d.n));d.h=d.w;
 for(auto& r:d.w)for(int&w:r)if(!(cin>>w)||w<0||w>1000000)return 2;
 for(auto& r:d.h)for(int&w:r)if(!(cin>>w)||w<0||w>1)return 2;
 vector<array<P,5>> L=patterns(d);
 Opt B;int p=0;array<vector<int>,4>A;
 for(int i=0;i<d.sz[0];i++)for(int j=0;j<d.sz[1];j++,p++){
  if(p%m!=sh)continue;
  A[0]={i};A[1]={j};
  for(int a=0;a<d.sz[2];a++)for(int b=0;b<d.sz[3];b++){
   A[2]={a};A[3]={b};
   int t=d.count[2]==2?2:3;
   for(int z=A[t][0]+1;z<d.sz[t];z++){
    A[t].resize(1);A[t].push_back(z);test(d,L,A,B);
   }
  }
 }
 cout<<"{\"id\":"<<d.id<<",\"shard\":"<<sh<<",\"cases\":"<<B.cases<<",\"types\":"<<L.size()<<",\"min\":";
 if(B.best==INT_MAX)cout<<"null";else cout<<B.best;
 cout<<",\"cuts\":[";
 for(int i=0;i<4;i++){cout<<(i?",[":"[");for(size_t j=0;j<B.cut[i].size();j++)cout<<(j?",":"")<<B.cut[i][j];cout<<"]";}
 cout<<"],\"add\":[";
 if(B.best!=INT_MAX)for(int j=0;j<5;j++)cout<<(j?",[":"[")<<B.add[j].first<<","<<B.add[j].second<<"]";
 cout<<"]}"<<endl;
}
