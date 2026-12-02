#include <bits/stdc++.h>
#include <sys/resource.h>
using namespace std;
using ll=long long;
using st=vector<int8_t>;
struct Edge {int u,v,w; ll r;};
struct Row {int lo,hi,even,c; ll mul; vector<int> v;};
int n,m,f,R,cap; ll S; vector<Edge>E,A; vector<Row>rows;
chrono::steady_clock::time_point deadline;
struct Stat {uint64_t nodes=0, bad=0, cycles=0, h=1469598103934665603ull; vector<pair<int,int>>sol; int cost=0;};
void hashv(Stat &z, uint64_t k){z.h=(z.h^k)*1099511628211ull;}
bool prop(st &a){
  for(;;){
    bool ch=false;
    ll pen=0;
    for(int i=0;i<m;i++) if(a[i]!=-1)pen+=max(0ll,a[i]?E[i].r:-E[i].r);
    if(pen>S)return false;
    for(auto &r:rows){
      int c=r.c,free=0;
      for(int i:r.v){c+=a[i]==1;free+=a[i]<0;}
      int lo=max(r.lo,c),hi=min(r.hi,c+free);
      if(r.even){lo+=(lo&1);hi-=(hi&1);}
      if(lo>hi)return false;
      if(r.mul) pen+=(lo-2)*r.mul;
      if(pen>S)return false;
      if(free&&(hi==c||lo==c+free)){
         int b=hi==c?0:1;
         for(int i:r.v)if(a[i]<0){a[i]=b;ch=true;}
      }
    }
    if(ch)continue; // Recompute fixed-edge penalties after all new row assignments.
    for(int i=0;i<m;i++)if(a[i]<0){
      if(E[i].r>S-pen){a[i]=0;ch=true;}
      else if(-E[i].r>S-pen){a[i]=1;ch=true;}
    }
    if(!ch)return true;
  }
}
int conn(const st&a, Stat &z){
  vector<int> dist(n),rk(n); iota(dist.begin(),dist.end(),0);
  auto root=[&](int i){while(i!=dist[i]){dist[i]=dist[dist[i]];i=dist[i];}return i;};
  int k=n,cyc=0,num=f;
  auto add=[&](const Edge&e){int i=root(e.u),j=root(e.v);if(i==j){cyc++;return;}if(rk[i]<rk[j])swap(i,j);dist[j]=i;rk[i]+=rk[i]==rk[j];k--;};
  for(auto &e:A)add(e);
  for(int i=0;i<m;i++)if(a[i]==1){add(E[i]);num++;}
  if(cyc && (k!=1||num!=n)){z.cycles++;return -1;}
  if(k==1&&num==n)return 1;
  return 0;
}
int select_var(const st&a){
  vector<int> b(m); int ans=-1; ll best=-1;
  for(auto &r:rows){
    int u=0,c=r.c;
    for(int i:r.v){u+=a[i]<0;c+=a[i]==1;}
    if(u<2)continue;
    int near=min(max(0,r.hi-c),max(0,c+u-r.lo));
    int w=500/(1+u)+((near<=2)?150/(1+near):0);
    for(int i:r.v)if(a[i]<0)b[i]+=w;
  }
  for(int i=0;i<m;i++)if(a[i]<0){
    ll q=1000ll*b[i]+min(999ll,abs(E[i].r)/50000);
    if(q>best){best=q;ans=i;}
  }
  return ans;
}
bool complete(const st&a,Stat&z){
  int w=0; vector<pair<int,int>> edges;
  for(auto &e:A){w+=e.w;edges.emplace_back(e.u,e.v);}
  for(int i=0;i<m;i++)if(a[i]==1){w+=E[i].w;edges.emplace_back(E[i].u,E[i].v);}
  if((int)edges.size()!=n||w>cap)throw runtime_error("invalid result");
  z.cost=w; z.sol=move(edges);return true;
}
enum Outcome{closed, found, budget};
Outcome dfs(st a,Stat&z){
  if((z.nodes&255)==0&&chrono::steady_clock::now()>=deadline)return budget;
  ++z.nodes;
  if(!prop(a)){++z.bad;hashv(z,1);return closed;}
  int c=conn(a,z);
  if(c<0){hashv(z,2);return closed;}
  if(c>0){complete(a,z);hashv(z,3);return found;}
  int i=select_var(a);
  if(i<0){hashv(z,4);return closed;}
  hashv(z,5+i);
  int b=E[i].r<0;
  a[i]=b; auto x=dfs(a,z);
  if(x!=closed)return x;
  a[i]=1-b;
  return dfs(move(a),z);
}
st select_prefix(st a,int value,int depth,bool &empty,vector<int>&actual){
  for(int j=0;j<depth;j++){
    if(!prop(a)){empty=true;break;}
    int i=select_var(a);
    if(i<0){
      if((value>>j)!=0)empty=true; // Leaf appears only on all-zero suffix.
      break;
    }
    a[i]=(value>>j)&1;actual.push_back(a[i]?(i+1):-(i+1));
  }
  return a;
}
int main(int argc,char**argv){
  if(argc!=4)return 2;
  int p=stoi(argv[1]),d=stoi(argv[2]),seconds=stoi(argv[3]);
  if(p<0||p>=(1<<d)||seconds<1)return 2;
  if(!(cin>>n>>m>>f>>R>>S>>cap))return 2;
  for(int i=0;i<m;i++){Edge e;cin>>e.u>>e.v>>e.w>>e.r;E.push_back(e);}
  for(int i=0;i<f;i++){Edge e{};cin>>e.u>>e.v>>e.w;A.push_back(e);}
  for(int i=0;i<R;i++){Row r;int k;cin>>r.lo>>r.hi>>r.mul>>r.even>>r.c>>k;r.v.resize(k);for(int&v:r.v)cin>>v;rows.push_back(move(r));}
  if(!cin)return 2;
  deadline=chrono::steady_clock::now()+chrono::seconds(seconds);
  Stat z[4]; Outcome s[4]; vector<int>pre[4];
  vector<thread> threads;
  for(int j=0;j<4;j++)threads.emplace_back([&,j]{
      bool empty=false;
      st a=select_prefix(st(m,-1),p+(j<<d),d+2,empty,pre[j]);
      s[j]=empty?closed:dfs(move(a),z[j]);
  });
  for(auto &t:threads)t.join();
  int win=-1;bool done=true;
  for(int j=0;j<4;j++){if(s[j]==found&&(win<0||z[j].cost<z[win].cost))win=j;if(s[j]==budget)done=false;}
  struct rusage ru{};getrusage(RUSAGE_SELF,&ru);
  cout<<"{\"status\":\""<<(win>=0?"found":done?"closed":"budget")<<"\",\"partition\":"<<p<<",\"depth\":"<<d<<",\"n\":"<<n<<",\"cap\":"<<cap<<",\"rss_kib\":"<<ru.ru_maxrss<<",\"cores\":"<<thread::hardware_concurrency()<<",\"parts\":[";
  for(int j=0;j<4;j++){
    if(j)cout<<",";
    cout<<"{\"state\":"<<s[j]<<",\"nodes\":"<<z[j].nodes<<",\"bad\":"<<z[j].bad<<",\"cycles\":"<<z[j].cycles<<",\"trace\":\""<<hex<<z[j].h<<dec<<"\",\"prefix\":[";
    for(size_t i=0;i<pre[j].size();i++)cout<<(i?",":"")<<pre[j][i];
    cout<<"]}";
  }
  cout<<"]";
  if(win>=0){
    cout<<",\"cost\":"<<z[win].cost<<",\"edges\":[";
    for(size_t i=0;i<z[win].sol.size();i++)cout<<(i?",":"")<<"["<<z[win].sol[i].first<<","<<z[win].sol[i].second<<"]";
    cout<<"]";
  }
  cout<<"}\n";
}
