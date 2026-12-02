#include <bits/stdc++.h>
using namespace std;
using I=int64_t;
struct RNG{
 uint64_t s;
 uint64_t next(){s+=0x9e3779b97f4a7c15ULL;uint64_t x=s;x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);}
 int get(int n){return next()%n;}
};
int main(int argc,char**argv){
 if(argc!=4)return 2;
 int T=stoi(argv[2]),k=stoi(argv[3]),m,B;uint64_t seed;
 ifstream in(argv[1]);if(!(in>>m>>B>>seed)||m<k||m>96||k<4||k>21||T<1||T>20000)return 3;
 int A=2*m;
 vector<vector<int>> D(A,vector<int>(A));
 for(auto&r:D)for(auto&x:r)if(!(in>>x)||x<0||x>50000000)return 4;
 for(int u=0;u<A;u++)for(int v=0;v<A;v++)if(D[u][v]!=D[v][u]||(u==v&&D[u][v]))return 5;
 auto cost=[&](const vector<int>&s){I z=0;for(int u=0;u<m;u++)z+=D[s[u]^1][s[(u+1)%m]];return z;};
 vector<char> same(m);
 for(int i=0;i<m;i++)same[i]=D[2*i][2*i+1]==0&&D[2*i]==D[2*i+1];
 auto canon=[&](vector<int>s){
  int i=find_if(s.begin(),s.end(),[](int v){return v/2==0;})-s.begin();
  if(s[i]&1){reverse(s.begin(),s.end());for(int&v:s)v^=1;i=m-1-i;}
  for(int&v:s)if(same[v/2])v&=~1;
  rotate(s.begin(),s.begin()+i,s.end());return s;
 };
 auto hash=[](const vector<int>&s){uint64_t h=14695981039346656037ULL;for(int i:s){h^=i;h*=1099511628211ULL;}return h;};
 vector<int> origin(m);for(int i=0;i<m;i++)origin[i]=2*i;
 if(cost(origin)!=B)return 6;
 auto cur=origin,best=origin;I incumbent=B;
 RNG random{seed};int F=(1<<k)-1,Q=2*k;
 constexpr I SCALE=8192,INF=1LL<<60;
 vector<I> f(((F+1)/2)*Q);vector<unsigned char> back(f.size());
 vector<vector<I>> C(Q,vector<I>(Q));
 auto index=[&](int mask,int a){return (mask>>1)*Q+a;};
 unordered_set<uint64_t> seen{hash(origin)};int improvements=0,neutral=0,restarts=0;
 int carry=-1,empty_accept=0;
 for(int t=0;t<T;t++){
  vector<int> cuts;vector<char> used(m);vector<int> from(m),to(m);
  for(int i=0;i<m;i++){from[i]=cur[i]^1;to[i]=cur[(i+1)%m];}
  auto add=[&](int i){cuts.push_back(i);used[i]=1;};
  int seed_site=random.get(m);if(carry>=0&&t%4<2){auto a=find(cur.begin(),cur.end(),carry);if(a!=cur.end())seed_site=(a-cur.begin()+m-1)%m;}
  add(seed_site);
  vector<int> q(m);iota(q.begin(),q.end(),0);
  for(int pick=1;pick<k;pick++){
   pair<I,int> bestij{INF,-1};
   for(int i=0;i<m;i++)if(!used[i]){
    I s=INF;
    for(int j:cuts){
     int u=from[i],v=to[i],x=from[j],y=to[j];
     I z=min(D[u][x]+D[v][y],D[u][y]+D[v][x]);z-=D[u][v]+D[x][y];s=min(s,z);
    }
    I bonus=0;if(t%4==0)bonus=random.get(900);
    if(t%4==1)s=random.get(100000);
    if(t%4==2)bonus=random.get(40);
    if(t%4==3)s=min<I>(s,0)-D[from[i]][to[i]],bonus=random.get(240);
    bestij=min(bestij,{s+bonus,i});
   }
   add(bestij.second);
  }
  sort(cuts.begin(),cuts.end());
  vector<vector<int>> blocks(k);vector<int> E(Q);
  for(int i=0;i<k;i++){
   for(int a=(cuts[i]+1)%m;;a=(a+1)%m){blocks[i].push_back(cur[a]);if(a==cuts[(i+1)%k])break;}
   E[2*i]=blocks[i].front();E[2*i+1]=blocks[i].back()^1;
  }
  for(int u=0;u<Q;u++)for(int v=u;v<Q;v++)C[u][v]=C[v][u]=I(D[E[u]][E[v]])*SCALE+random.get(256);
  fill(f.begin(),f.end(),INF);f[index(1,0)]=0;back[index(1,0)]=255;
  for(int mask=1;mask<=F;mask+=2)for(int a=0;a<Q;a++){
   I cur0=f[index(mask,a)];if(cur0==INF)continue;
   for(unsigned q0=F^mask;q0;q0&=q0-1){
    int j=countr_zero(q0),m2=mask|(1<<j),b=2*j;
    for(int aj=b;aj<=b+1;aj++){int p=index(m2,aj);I z=cur0+C[a^1][aj];if(z<f[p])f[p]=z,back[p]=a;}
   }
  }
  pair<I,int> z{INF,-1};for(int a=2;a<Q;a++)z=min(z,{f[index(F,a)]+C[a^1][0],a});
  vector<int> o;for(int a=z.second,mask=F;a!=255;){o.push_back(a);int b=back[index(mask,a)];mask^=1<<(a/2);a=b;}
  if((int)o.size()!=k)return 7;reverse(o.begin(),o.end());
  vector<int> p;
  for(int a:o){auto &v=blocks[a/2];if(!(a&1))p.insert(p.end(),v.begin(),v.end());else for(auto i=v.rbegin();i!=v.rend();i++)p.push_back((*i)^1);}
  if((int)p.size()!=m)return 8;
  p=canon(move(p));I cp=cost(p),cc=cost(cur);if(cp>cc)return 9;
  if(cp<incumbent){incumbent=cp;best=p;improvements++;}
  bool fresh=seen.insert(hash(p)).second;
  if(cp<cc||fresh){
   if(cp==cc)neutral++;
   carry=-1;for(int i=0;i<m;i++)if(cur[i]!=p[i]){carry=p[i];break;}
   cur=move(p);empty_accept=0;
  }else if(++empty_accept>=17){
   cur=best;empty_accept=0;restarts++;carry=-1;
  }
 }
 if(cost(best)!=incumbent||incumbent>B)return 10;
 cout<<incumbent-B<<" "<<improvements<<" "<<neutral<<" "<<restarts<<" "<<seen.size()<<"\n";
 for(int v:best)cout<<v<<" ";cout<<"\n";
 for(int v:cur)cout<<v<<" ";cout<<"\n";
}
