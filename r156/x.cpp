#include <bits/stdc++.h>
using namespace std;
using P=pair<int,int>;
struct E{int a,b,small,w;};
struct Best{int d=INT_MAX;uint64_t cases=0,neg=0,ties=0;vector<int> cuts;vector<P> add;};
vector<vector<P>> patterns(int k){
 vector<P> path;for(int a=0;a<k;a++)path.emplace_back(2*a+1,2*((a+1)%k));
 vector<int> p(k);iota(p.begin(),p.end(),0);
 set<vector<P>> J;
 do for(int b=0;b<(1<<(k-1));b++){
  vector<P> q(k),z;
  for(int i=0;i<k;i++){q[i]=path[p[i]];if(i&&(b>>(i-1)&1))swap(q[i].first,q[i].second);}
  bool pure=true;
  for(int i=0;i<k;i++){int u=q[i].second,v=q[(i+1)%k].first;if(u/2==v/2)pure=false;z.emplace_back(min(u,v),max(u,v));}
  sort(z.begin(),z.end());if(pure)J.insert(z);
 }while(next_permutation(p.begin()+1,p.end()));
 if(k==4&&J.size()!=25)throw runtime_error("bad layout");
 return {J.begin(),J.end()};
}
int m,n,shard,shards;vector<E> C;vector<int> W;vector<uint8_t> H;array<int,3>A;
vector<vector<int>> Ecost;
void fit(vector<int> z,const vector<vector<P>>&L, Best&B){
 ++B.cases;
 sort(z.begin(),z.end());
 int p[10],cost=0,k=z.size();
 for(int i=0;i<k;i++){p[2*i]=C[z[i]].a;p[2*i+1]=C[z[i]].b;cost+=C[z[i]].w;}
 // For a genuine proposal every inserted edge must be nonincumbent.
 int T[100];
 for(int i=0;i<2*k;i++)for(int j=i+1;j<2*k;j++){
  int x=p[i]*n+p[j];T[10*i+j]=(p[i]==p[j]||H[x])?1000000:W[x];
 }
 for(auto &L0:L){
  int tot=0;
  for(auto[u,v]:L0){tot+=T[10*u+v];if(tot>=1000000||(B.d!=INT_MAX&&tot>cost+B.d))break;}
  if(tot>=1000000)continue;
  int d=tot-cost;
  if(d>B.d)continue;
  vector<P> e;
  for(auto[u,v]:L0)e.emplace_back(min(p[u],p[v]),max(p[u],p[v]));
  sort(e.begin(),e.end());if(adjacent_find(e.begin(),e.end())!=e.end())continue;
  if(d<0)B.neg++;
  if(d==0)B.ties++;
  if(d<B.d){B.d=d;B.cuts=z;B.add=move(e);}
 }
}
void run(int k,int a,Best&B){
 vector<int> V;
 for(int i=0;i<m;i++)if(i!=a&&(k==4||C[i].small))V.push_back(i);
 auto L=patterns(k);
 vector<int> z{a};
 int s=V.size();uint64_t g=0;
 for(int i=0;i<s-1;i++)for(int j=i+1;j<s;j++,g++){
  if(g%shards!=(uint64_t)shard)continue;
  z.resize(1);z.push_back(V[i]);z.push_back(V[j]);
  for(int t=j+1;t<s;t++){
   z.resize(3);z.push_back(V[t]);
   if(k==4){fit(z,L,B);continue;}
   for(int u=t+1;u<s;u++){z.resize(4);z.push_back(V[u]);fit(z,L,B);}
  }
 }
}
int main(int argc,char**argv){
 if(argc!=3)return 2;
 shard=stoi(argv[1]);shards=stoi(argv[2]);if(shards<=0||shard<0||shard>=shards)return 2;
 if(!(cin>>m>>n)||m<5||m>300||n<5||n>600)return 2;
 for(int &a:A)if(!(cin>>a)||a<0||a>=m)return 2;
 C.resize(m);W.resize(n*n);H.resize(n*n);
 for(auto &e:C)if(!(cin>>e.a>>e.b>>e.small)||e.a<0||e.a>=n||e.b<0||e.b>=n||e.a==e.b)return 2;
 for(int &a:W)if(!(cin>>a)||a<0||a>100000)return 2;
 for(uint8_t &a:H){int b;if(!(cin>>b)||b<0||b>1)return 2;a=b;}
 for(auto &e:C){int i=e.a*n+e.b;if(!H[i])return 2;e.w=W[i];}
 for(int a:A)for(int k:{4,5}){
  Best B;run(k,a,B);
  cout<<"{\"anchor\":"<<a<<",\"stage\":"<<k<<",\"shard\":"<<shard<<",\"cases\":"<<B.cases<<",\"min\":";
  if(B.d==INT_MAX)cout<<"null"; else cout<<B.d;
  cout<<",\"negative_best_updates\":"<<B.neg<<",\"ties_seen\":"<<B.ties<<",\"cuts\":[";
  for(size_t i=0;i<B.cuts.size();i++)cout<<(i?",":"")<<B.cuts[i];
  cout<<"],\"add\":[";
  for(size_t i=0;i<B.add.size();i++)cout<<(i?",":"")<<"["<<B.add[i].first<<","<<B.add[i].second<<"]";
  cout<<"]}"<<endl;
 }
}
