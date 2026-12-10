#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
using namespace std;
using I=int32_t;using L=int64_t;using H=uint64_t;
static H mix(H x){x+=0x9e3779b97f4a7c15ull;x=(x^(x>>30))*0xbf58476d1ce4e5b9ull;x=(x^(x>>27))*0x94d049bb133111ebull;return x^(x>>31);}
template<class T>void readv(ifstream &f,vector<T>&v,size_t n){v.resize(n);if(!f.read((char*)v.data(),n*sizeof(T)))throw runtime_error("input");}
struct Data{
 I n,nf,ne,ns,nc;L ref;
 vector<array<I,2>> F;
 vector<I>u,v,w,head,edges;vector<uint8_t>tag;vector<vector<I>> seeds;vector<I>spec,outer;
 explicit Data(const string&s){
  ifstream f(s,ios::binary);I h[6];
  f.read((char*)h,24);f.read((char*)&ref,8);
  n=h[1];nf=h[2];ne=h[3];ns=h[4];nc=h[5];
  if(!f||h[0]!=0x2432||n<5||n>1000000||ne<nc||ne>3000000||nc+nf!=n||ns<2||ns>16)throw runtime_error("header");
  readv(f,F,nf);readv(f,u,ne);readv(f,v,ne);readv(f,w,ne);readv(f,tag,ne);seeds.resize(ns);
  for(auto&v:seeds)readv(f,v,nc);
  if(f.peek()!=EOF)throw runtime_error("trailing bytes");
  head.assign(n+1,0);
  for(I j=0;j<ne;j++){
   if(u[j]<0||u[j]>=v[j]||v[j]>=n||(j&&(u[j]<u[j-1]||(u[j]==u[j-1]&&v[j]<=v[j-1])))||tag[j]>2)throw runtime_error("edge");
   ++head[u[j]+1];++head[v[j]+1];
   if(tag[j]==1)spec.push_back(j);else if(tag[j]==2)outer.push_back(j);
  }
  partial_sum(head.begin(),head.end(),head.begin());auto z=head;edges.resize(2*ne);
  for(I j=0;j<ne;j++){edges[z[u[j]]++]=j;edges[z[v[j]]++]=j;}
  for(auto &s:seeds){assert(is_sorted(s.begin(),s.end())&&adjacent_find(s.begin(),s.end())==s.end()&&s.front()>=0&&s.back()<ne);}
 }
 I get(I a,I b)const {
  if(a==b)return -1;if(a>b)swap(a,b);
  auto x=lower_bound(u.begin(),u.end(),a);if(x==u.end()||*x!=a)return -1;
  auto y=upper_bound(x,u.end(),a);
  auto z=lower_bound(v.begin()+(x-u.begin()),v.begin()+(y-u.begin()),b);
  if(z==v.begin()+(y-u.begin())||*z!=b)return -1;return I(z-v.begin());
 }
};
struct State{
 const Data &d;vector<I>T,pos,eat,vari;vector<uint8_t>on;L val=0;H hash=0;
 explicit State(const Data& d):d(d),T(d.n),pos(d.n),eat(d.n),on(d.ne){}
 void load(const vector<I>&v){
  fill(on.begin(),on.end(),0);vector<array<I,2>>q(d.n,{-1,-1});
  auto link=[&](I a,I b){for(auto i:{a,b})assert(i>=0&&i<d.n);assert(a!=b);
   for(auto [x,y]:{pair<I,I>(a,b),pair<I,I>(b,a)}){assert(q[x][1]<0);if(q[x][0]<0)q[x][0]=y;else{assert(q[x][0]!=y);q[x][1]=y;}}
  };
  val=0;hash=0;
  for(auto x:v){assert(x>=0&&x<d.ne&&!on[x]);on[x]=1;link(d.u[x],d.v[x]);val+=d.w[x];hash^=mix(x+1ull);}
  for(auto [a,b]:d.F)link(a,b);
  I p=0,o=-1;vector<uint8_t> seen(d.n);T.clear();T.reserve(d.n);
  for(I i=0;i<d.n;i++){assert(!seen[p]);seen[p]=1;T.push_back(p);I r=(q[p][0]==o?q[p][1]:q[p][0]);assert(r>=0);o=p;p=r;}
  assert(p==0);index();
 }
 void index(){
  vari.clear();
  for(I i=0;i<d.n;i++)pos[T[i]]=i;
  for(I i=0;i<d.n;i++) {
   I e=d.get(T[i],T[(i+1)%d.n]);if(e>=0&&!on[e])e=-1;eat[i]=e;
   if(e>=0)vari.push_back(i);
  }
  assert((I)vari.size()==d.nc);
 }
};
struct Candidate{L delta=0;vector<I>add,rm,pat;bool ok=false;};
struct Ans245{L obj;vector<I> path;bool fallback;};
static constexpr L INF245=numeric_limits<L>::max()/16;
Ans245 fixed245(I k,const I(&id)[28][28],const L(&w)[28][28],const vector<I>&m){
 const I S=2*k;vector<I> seen(k);
 vector<array<vector<I>,2>> walks;
 for(I p=0;p<S;p++)if(m[p]<0&&!seen[p/2]){
  vector<I> v;
  for(I q=p;q>=0;q=m[q^1]){
   assert(!seen[q/2]);seen[q/2]=1;v.push_back(q);
  }
  vector<I> rev;for(I i=I(v.size())-1;i>=0;--i)rev.push_back(v[i]^1);
  walks.push_back({v,rev});
 }
 if(count(seen.begin(),seen.end(),0))return {INF245,{},false};
 int anchor=-1;
 for(I i=0;i<(I)walks.size();i++)if(find(walks[i][0].begin(),walks[i][0].end(),0)!=walks[i][0].end()||
   find(walks[i][1].begin(),walks[i][1].end(),0)!=walks[i][1].end()){
  assert(anchor<0);anchor=i;
  if(find(walks[i][0].begin(),walks[i][0].end(),0)==walks[i][0].end())swap(walks[i][0],walks[i][1]);
 }
 assert(anchor>=0);swap(walks[0],walks[anchor]);
 const I n=walks.size(), lim=1<<n, W=2*n;
 vector<I>start(W),end(W);vector<L>inner(W);
 for(I j=0;j<W;j++){
  const auto &v=walks[j/2][j%2];start[j]=v.front();end[j]=v.back();
  for(I i=1;i<(I)v.size();i++){assert(id[v[i-1]][v[i]]>=0);inner[j]+=w[v[i-1]][v[i]];}
 }
 if(n==1){
  I x=id[end[0]][start[0]];
  if(x<0)return {INF245,{},false};
  auto v=walks[0][0];rotate(v.begin(),find(v.begin(),v.end(),0),v.end());
  return {inner[0]+w[end[0]][start[0]],v,false};
 }
 L c[28][28];
 for(I i=0;i<W;i++)for(I j=0;j<W;j++)c[i][j]=id[end[i]][start[j]]<0?INF245:w[end[i]][start[j]]+inner[j];
 vector<L>dp(size_t(lim)*W,INF245);vector<int16_t>prev(dp.size(),-1);
 auto at=[&](I mask,I i){return size_t(mask)*W+i;};
 dp[at(1,0)]=inner[0];
 for(I mask=1;mask<lim-1;mask+=2)for(I i=0;i<W;i++){
  L v=dp[at(mask,i)];if(v==INF245)continue;
  unsigned u=(lim-1)^mask;
  while(u){
   I j=__builtin_ctz(u);u&=u-1;
   for(I y=2*j;y<2*j+2;y++)if(c[i][y]<INF245){
    auto x=at(mask|(1<<j),y);L nv=v+c[i][y];
    if(nv<dp[x]){dp[x]=nv;prev[x]=i;}
   }
  }
 }
 L value=INF245;I z=-1;
 for(I i=2;i<W;i++)if(id[end[i]][start[0]]>=0&&dp[at(lim-1,i)]<INF245){
  L u=dp[at(lim-1,i)]+w[end[i]][start[0]];if(u<value){value=u;z=i;}
 }
 if(z<0)return {INF245,{},false};
 vector<I> order;
 for(I mask=lim-1;z!=0;){
  order.push_back(z);I p=prev[at(mask,z)];assert(p>=0);mask^=1<<(z/2);z=p;
 }
 order.push_back(0);reverse(order.begin(),order.end());vector<I>v;
 for(I i:order){const auto&p=walks[i/2][i%2];v.insert(v.end(),p.begin(),p.end());}
 assert(I(v.size())==k);rotate(v.begin(),find(v.begin(),v.end(),0),v.end());
 return {value,v,false};
}
Ans245 relaxed245(I k,const I(&id)[28][28],const L(&w)[28][28],I a,I b){
 vector<pair<I,I>> opt[2];const I S=2*k;
 if(a<0||b==a)b=-1;
 for(I h=0;h<2;h++){
  I f=h==0?a:b;
  if(f<0){opt[h].push_back({-1,-1});continue;}
  for(I i=0;i<S;i++)for(I j=0;j<S;j++)if(id[i][j]==f)opt[h].push_back(minmax(i^1,j));
  auto &p=opt[h];sort(p.begin(),p.end());p.erase(unique(p.begin(),p.end()),p.end());
  if(p.empty())return {INF245,{},false};
  if(p.size()>4)return {INF245,{},true}; // invariant for real native fragments
 }
 Ans245 best{INF245,{},false};
 for(auto [p,q]:opt[0])for(auto [u,v]:opt[1]){
  vector<I>m(S,-1);
  if(p>=0){m[p]=q;m[q]=p;}
  if(u>=0&&(m[u]>=0||m[v]>=0))continue;
  if(u>=0){m[u]=v;m[v]=u;}
  auto r=fixed245(k,id,w,m);
  if(r.obj<best.obj)best=move(r);
 }
 return best;
}
static L bench_count[3]={},bench_old[3]={},bench_new[3]={},bench_feasible[3]={},bench_distinct[3]={},bench_fallback[3]={},bench_sing[3]={};
int pilot_mode=0; int fixed_proposals=0;
Ans245 legacy245(I k,const I(&id)[28][28],const L(&w)[28][28],I forcing,I forcing2){const I S=2*k,lim=1<<k;const L BIG=INF245;
 const I K=forcing2>=0?4:(forcing>=0?2:1); const I required=K-1;const size_t W=lim*S*K;
 vector<L>dp(W,BIG);vector<int16_t> prev(W,-1);
 auto at=[&](I mask,I e,I r)->size_t{return (mask*S+e)*K+r;};dp[at(1,0,0)]=0;
 for(I m=1;m<lim-1;m+=2){
  for(I i=0;i<S;i++)for(I z=0;z<K;z++){
   L v=dp[at(m,i,z)];if(v==BIG)continue;
   unsigned q0=(lim-1)^m;
   while(q0){I j=__builtin_ctz(q0);q0&=q0-1;
    for(I y=2*j;y<2*j+2;y++)if(id[i][y]>=0){
     I nz=z|((forcing>=0&&id[i][y]==forcing)?1:0)|((forcing2>=0&&id[i][y]==forcing2)?2:0);
     size_t ix=at(m|(1<<j),y,nz);
     L nv=v+w[i][y];if(nv<dp[ix])dp[ix]=nv,prev[ix]=I(i*K+z);
    }
   }
  }
 }
 I end=-1,state=0;L best=BIG;
 for(I i=2;i<S;i++)if(id[i][0]>=0)for(I s=0;s<K;s++){
  I need=s|((forcing>=0&&id[i][0]==forcing)?1:0)|((forcing2>=0&&id[i][0]==forcing2)?2:0); if(need!=required)continue;
  if(dp[at(lim-1,i,s)]==BIG)continue;
  L z=dp[at(lim-1,i,s)]+w[i][0];if(z<best)best=z,end=i,state=s;
 }
 Candidate v;if(end<2)return {BIG,{},false};
 for(I mask=lim-1;end!=0;){
  v.pat.push_back(end);I p=prev[at(mask,end,state)];assert(p>=0);mask^=1<<(end/2);end=p/K;state=p%K;
 }
 v.pat.push_back(0);reverse(v.pat.begin(),v.pat.end());assert((I)v.pat.size()==k);
 return {best,v.pat,false};
}
Candidate optimize(const Data&d,const State&q,const vector<I>&C,int forcing,int forcing2,int mode,bool shake,mt19937_64&rng){
 const I k=C.size(),S=2*k,lim=1<<k;
 array<I,28>start{},last{};
 for(I i=0;i<k;i++){
  I a=q.T[(C[i]+1)%d.n],b=q.T[C[(i+1)%k]];
  start[2*i]=last[2*i+1]=a;last[2*i]=start[2*i+1]=b;
 }
 I id[28][28];L w[28][28];const L BIG=numeric_limits<L>::max()/16;
 for(I i=0;i<S;i++)for(I j=0;j<S;j++){
  id[i][j]=(i/2==j/2)?-1:d.get(last[i],start[j]);I e=id[i][j];
  if(e<0){w[i][j]=BIG;continue;}
  I bonus=0;
  if(!q.on[e])bonus=(mode==1?(d.tag[e]?13:2):3);
  if(shake&&!q.on[e])bonus=12+(rng()%110)+25*(d.tag[e]>0);
  w[i][j]=4096ll*d.w[e]-bonus;
 }

 const int tier=forcing2>=0?2:forcing>=0?1:0;
 bool singleton=false;
 for(int i=0;i<k;i++)singleton|=start[2*i]==last[2*i];
 auto v0=Ans245{BIG,{},false},v1=v0;
 auto now=[](){return chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now().time_since_epoch()).count();};
 ++bench_count[tier];bench_sing[tier]+=singleton;
 if(pilot_mode!=2||tier==0){
  L t0=now();v0=legacy245(k,id,w,forcing,forcing2);bench_old[tier]+=now()-t0;
 }
 if(pilot_mode!=1&&tier>0){
  L t0=now();v1=relaxed245(k,id,w,forcing,forcing2);bench_new[tier]+=now()-t0;
 }
 if(v1.fallback){
  ++bench_fallback[tier];
  if(pilot_mode==2){L t0=now();v0=legacy245(k,id,w,forcing,forcing2);bench_old[tier]+=now()-t0;}
 }
 auto verify=[&](const Ans245 &r){
  if(r.obj==BIG){assert(r.path.empty());return;}
  assert(r.path.size()==size_t(k)&&r.path[0]==0);
  vector<int> used(k);L x=0;bool f0=forcing<0,f1=forcing2<0;
  for(int j=0;j<k;j++){
   int s=r.path[j],t=r.path[(j+1)%k];assert(s>=0&&s<S&&!used[s/2]++);
   I e=id[s][t];assert(e>=0);f0|=e==forcing;f1|=e==forcing2;x+=w[s][t];
  }
  assert(f0&&f1&&x==r.obj);
 };
 if(pilot_mode==0&&tier>0&&!v1.fallback){
  verify(v0);verify(v1);
  assert(v0.obj==v1.obj);bench_distinct[tier]+=v0.path!=v1.path;
 }
 const auto &arm=pilot_mode==2&&tier>0&&!v1.fallback?v1:v0;
 Candidate v;if(arm.obj==BIG)return v;v.pat=arm.path;++bench_feasible[tier];
 for(I i=0;i<k;i++){
  I j=id[v.pat[i]][v.pat[(i+1)%k]],e=q.eat[C[i]];assert(e>=0&&j>=0);
  v.rm.push_back(e);v.add.push_back(j);v.delta+=L(d.w[j])-d.w[e];
 }
 auto tmp=v.add;sort(tmp.begin(),tmp.end());
 assert(adjacent_find(tmp.begin(),tmp.end())==tmp.end());v.ok=true;return v;
}
int main(int argc,char**argv){
 if(argc!=9)return 2;pilot_mode=stoi(argv[6]);fixed_proposals=stoi(argv[7]);
 string file=argv[1],dst=argv[2];I lane=stoi(argv[3]),exp=stoi(argv[4]),sec=stoi(argv[5]);assert(lane>=0&&lane<4&&exp>=0&&sec>0); int slot=lane;if(const char*c=getenv("RESULT_SLOT"))slot=stoi(c);assert(slot>=0&&slot<4);
 Data d(file);
 vector<pair<vector<I>,vector<I>>> groups;
 if(string(argv[8])!="-"){
  ifstream in(argv[8]);I n;in>>n;assert(n>=0&&n<=64);groups.resize(n);
  for(auto &[a,b]:groups){I x,y;in>>x>>y;assert(x>=2&&x<=20&&y>=2&&y<=20);a.resize(x);b.resize(y);
   for(I &e:a){in>>e;assert(0<=e&&e<d.ne);}for(I &e:b){in>>e;assert(0<=e&&e<d.ne);}}
  assert(in);
 }
 L guided=0,guided_ok=0,guided_strict=0,closest=100000000,largedelta=0,maxaccepted=0,recordreturns=0; bool anneal=getenv("SETTLE")!=nullptr; int cycle_len=1409;if(const char*c=getenv("SETTLE_CYCLE"))cycle_len=stoi(c);assert(cycle_len>=125&&cycle_len<=1000000);bool return_best=getenv("RETURN_BEST")!=nullptr;
 State q(d);const I family=(lane==2?1:lane); const I first=(exp+family*3)%d.ns;
 q.load(d.seeds[first]);assert(q.val==d.ref);
 vector<uint8_t> save=q.on,ref(d.ne);for(I e:d.seeds[0])ref[e]=1;
 mt19937_64 rng(718325013ull+10519ull*exp+70423ull*family);
 auto until=chrono::steady_clock::now()+chrono::seconds(sec),tick=chrono::steady_clock::now();
 L best=d.ref,checks=0,valid=0,accept=0,neutral=0,uphill=0,strict=0,skipped=0,resets=0,diverse=0,large=0;
 L path_steps=0,paired_attempts=0,paired_feasible=0,path_joins=0,strict_copy=0,neutral_at_best=0; I best_anchor=first;unordered_set<H> known{q.hash};
 auto write=[&](){
  ofstream f(dst+".tmp");
  f<<"{\"shape\":["<<d.n<<","<<d.ne<<","<<d.nc<<"],\"run\":"<<exp<<",\"mode\":"<<slot<<",\"iteration\":"<<checks
   <<",\"closest_after\":"<<(closest==100000000?-1:closest)<<",\"retained_max\":"<<largedelta<<",\"record_returns\":"<<recordreturns<<",\"guided\":"<<guided<<",\"guided_ok\":"<<guided_ok<<",\"guided_strict\":"<<guided_strict<<",\"paired_attempts\":"<<paired_attempts<<",\"paired_feasible\":"<<paired_feasible<<",\"path_steps\":"<<path_steps<<",\"path_joins\":"<<path_joins<<",\"strict_promotions\":"<<strict_copy<<",\"feasible\":"<<valid<<",\"accepted\":"<<accept<<",\"large\":"<<large<<",\"ties\":"<<neutral<<",\"uphill\":"<<uphill
   <<",\"strict\":"<<strict<<",\"resets\":"<<resets<<",\"skipped\":"<<skipped<<",\"delta\":"<<best-d.ref
   <<",\"origin\":"<<best_anchor<<",\"rm\":[";
  bool comma=false;for(I e=0;e<d.ne;e++)if(ref[e]&&!save[e]){if(comma)f<<",";comma=true;f<<e;}
  f<<"],\"ad\":[";comma=false;for(I e=0;e<d.ne;e++)if(!ref[e]&&save[e]){if(comma)f<<",";comma=true;f<<e;}
  f<<"]}\n";f.close();if(rename((dst+".tmp").c_str(),dst.c_str())!=0)throw runtime_error("output");
 };write();
 for(I i=0;i<d.ne;i++)diverse+=q.on[i]&&!ref[i];
 auto put=[&](vector<I>&C,I p,I k){
  if(C.size()>=size_t(k))return;
  p=(p+d.n)%d.n;if(q.eat[p]>=0&&find(C.begin(),C.end(),p)==C.end())C.push_back(p);
 };
 while(checks<fixed_proposals&&chrono::steady_clock::now()<until){
  ++checks;
  if(checks%(anneal?cycle_len:18013)==0){
   ++resets;
   I x=(first+resets)%d.ns;
   if(return_best&&(best<d.ref||resets%4==0)){
    vector<I>v;v.reserve(d.nc);for(I e=0;e<d.ne;e++)if(save[e])v.push_back(e);
    assert((I)v.size()==d.nc);q.load(v);assert(q.val==best);x=best_anchor;
   }else{q.load(d.seeds[x]);assert(q.val==d.ref);}
   known.clear();known.insert(q.hash);
  }
  I widths[]={7,9,9,10};I k=widths[lane]+rng()%3;
  vector<I>C,fr;I forced=-1,forced2=-1;
  auto choose=[&](){
   const vector<I>&bank=(rng()%3==0)?d.spec:d.outer;
   return bank.empty()?I(rng()%d.ne):bank[rng()%bank.size()];
  };
  auto has=[&](I p){return find(C.begin(),C.end(),p)!=C.end();};
  auto rec=[&](I v,I prefer=-1){
   I p=q.pos[v],u=(p+d.n-1)%d.n;
   I b0[]={p,u};I best=-1;L c=std::numeric_limits<L>::max();
   for(I j:b0)if(q.eat[j]>=0){
    I w=q.T[j]^q.T[(j+1)%d.n]^v;
    L tie=I(rng()%41)-d.w[q.eat[j]]*3ll;
    if(has(j))tie-=48;
    if(prefer>=0){auto e=d.get(w,prefer);if(e>=0&&!q.on[e])tie-=61;}
    if(tie<c){c=tie;best=j;}
   }
   return best;
  };
  auto mate=[&](I p,I v){return q.T[p]^q.T[(p+1)%d.n]^v;};
  auto add_cut=[&](I j){if(j<0)return;if(!has(j))put(C,j,k);};
  I e=choose();if(q.on[e])e=choose();
  bool steer=!groups.empty()&&rng()%2==0;
  if(steer){
   auto &[a,b]=groups[rng()%groups.size()];I target=min<I>(12,max<I>(k,a.size()+1));k=target;
   for(I e0:a)if(q.on[e0]){
    I u=d.u[e0],v=d.v[e0],j=q.pos[u];if(q.T[(j+1)%d.n]!=v){j=q.pos[v];assert(q.T[(j+1)%d.n]==u);}
    add_cut(j);fr.push_back(u);fr.push_back(v);
   }
   for(int h=0;h<6&&C.size()<size_t(k);h++){
    I e0=b[rng()%b.size()];if(q.on[e0])continue;
    I u=d.u[e0],v=d.v[e0],x=rec(u,v),y=rec(v,u);
    if(x<0||y<0||x==y)continue;
    add_cut(x);add_cut(y);fr.push_back(mate(x,u));fr.push_back(mate(y,v));
   }
   if(C.empty())steer=false;
   else{
    ++guided;
    if(rng()%3==0)for(I e0:b)if(!q.on[e0]){
     I u=d.u[e0],v=d.v[e0];
     auto opened=[&](I p){I z=q.pos[p];return has(z)||has((z+d.n-1)%d.n);};
     if(opened(u)&&opened(v)){forced=e0;break;}
    }
   }
  }
  if(!steer&&!q.on[e]){
   I u=d.u[e],v=d.v[e],a=rec(u),b=rec(v);
   if(a>=0&&b>=0&&a!=b){
    add_cut(a);add_cut(b);fr.push_back(mate(a,u));fr.push_back(mate(b,v));
    forced=e;
   }
  }
  if(C.empty()){I j=q.vari[rng()%q.vari.size()];add_cut(j);fr.push_back(q.T[j]);fr.push_back(q.T[(j+1)%d.n]);}
  const bool paired=(lane>=2&&!steer);
  while(!fr.empty()&&(I)C.size()<k){
   size_t t=rng()%fr.size();I x=fr[t];fr[t]=fr.back();fr.pop_back();
   I a=d.head[x],b=d.head[x+1],best=-1,cut=-1,other=-1;L price=std::numeric_limits<L>::max();
   for(int j=0;a<b&&j<22;j++){
    I e=d.edges[a+rng()%(b-a)];if(q.on[e]||e==forced||e==forced2)continue;
    I v=d.u[e]^d.v[e]^x;
    I h=rec(v,fr.empty()?-1:fr[rng()%fr.size()]);
    if(h<0||has(h))continue;
    I w=mate(h,v);
    L z=6ll*d.w[e]-3ll*d.w[q.eat[h]]+I(rng()%57)-50ll*(d.tag[e]>0);
    // Sample the unpaid exit before choosing this transition. A costly entrance
    // can survive when the paired end has a plausible second attachment.
    if(!fr.empty()){
     I score=150;
     for(I y:fr){I l=d.get(w,y);if(l>=0&&!q.on[l])score=min(score,d.w[l]);}
     z+=2ll*score;
    }
    if(z<price){price=z;best=e;cut=h;other=w;}
   }
   if(best>=0){
    ++path_steps;add_cut(cut);fr.push_back(other);
    if(paired&&forced>=0&&forced2<0){
     I a0=d.u[forced],b0=d.v[forced],u0=d.u[best],v0=d.v[best];
     if(a0!=u0&&a0!=v0&&b0!=u0&&b0!=v0){forced2=best;++path_joins;}
    }
   }
   if(C.size()<size_t(k)&&fr.empty()){
    I p=q.vari[rng()%q.vari.size()];if(!has(p)){add_cut(p);fr.push_back(q.T[p]);fr.push_back(q.T[(p+1)%d.n]);}
   }
   if(C.size()>=size_t(k))break;
  }
  for(int j=0;j<100&&(I)C.size()<k;j++)add_cut(q.vari[rng()%q.vari.size()]);
  if((I)C.size()!=k){++skipped;continue;}
  sort(C.begin(),C.end());bool shake=(rng()%4!=0);
  if(anneal&&checks%cycle_len*1409LL>=1070LL*cycle_len)shake=false;
  if(forced2>=0)++paired_attempts;
  auto z=optimize(d,q,C,forced,forced2,2,shake,rng);
  paired_feasible+=(forced2>=0&&z.ok);
  if(!z.ok){++skipped;continue;}++valid;if(steer){++guided_ok;guided_strict+=(q.val+z.delta<d.ref);}
  L next=q.val+z.delta;I cap=(lane==3?64:42);
  if(anneal){I t=(checks%cycle_len)*1409LL/cycle_len;cap=t<=400?26:(t>=1210?0:26*(1210-t)/810);}
  if(next>(return_best&&best<d.ref?best:d.ref)+cap||(z.delta>0&&!shake))continue;
  H sig=q.hash;
  for(I x:z.rm)sig^=mix(x+1ull);
  for(I x:z.add)sig^=mix(x+1ull);
  if(known.count(sig))continue;
  for(I e:z.rm){assert(q.on[e]);q.on[e]=0;}
  for(I e:z.add){assert(!q.on[e]);q.on[e]=1;}
  vector<I> u;u.reserve(d.n);
  for(I a:z.pat){
   I j=a/2,l=C[j],r=C[(j+1)%k];
   if(a%2){for(I b=r;b!=l;b=(b+d.n-1)%d.n)u.push_back(q.T[b]);}
   else{for(I b=(l+1)%d.n;;b=(b+1)%d.n){u.push_back(q.T[b]);if(b==r)break;}}
  }
  assert((I)u.size()==d.n);q.T.swap(u);q.val=next;q.hash=sig;q.index();known.insert(sig);
  L touched=0;if(!getenv("FAST_LOG"))for(I e=0;e<d.ne;e++)touched+=q.on[e]&&!ref[e];
  if(touched){closest=min(closest,next-d.ref);largedelta=max(largedelta,touched);recordreturns+=(next==d.ref);}
  ++accept;neutral+=z.delta==0;uphill+=z.delta>0;large+=k>=8;
  if(next<d.ref)++strict;
  if(next<=best){
   L nov=0;for(I j=0;j<d.ne;j++)nov+=q.on[j]&&!ref[j];
   if(next<best||nov>diverse){if(next<best)++strict_copy;save=q.on;best=next;diverse=nov;best_anchor=(first+resets)%d.ns;if(next<d.ref)write();}
  }
  if(chrono::steady_clock::now()-tick>chrono::seconds(120)){write();tick=chrono::steady_clock::now();}
 }
 write();
 for(int i=0;i<3;i++)cerr<<"bench "<<i<<" "<<bench_count[i]<<" "<<bench_sing[i]<<" "<<bench_fallback[i]<<" "<<bench_feasible[i]<<" "<<bench_distinct[i]<<" "<<bench_old[i]<<" "<<bench_new[i]<<"\n";
cout<<checks<<" "<<accept<<" "<<strict<<" "<<best-d.ref<<"\n";
}
