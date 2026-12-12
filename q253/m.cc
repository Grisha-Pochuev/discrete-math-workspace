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
  if(!f||h[0]!=0x2432||n<5||n>1000000||ne<nc||ne>4000000||nc+nf!=n||ns<2||ns>16)throw runtime_error("header");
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
namespace exact {using I=int64_t; constexpr I inf=1000000000000000LL;
struct E{int a,b,w,key;};
struct Search{
 int n=0,m=0,c=0,maxN=0, quota=0; std::vector<uint8_t> novel;I steps=0, boundpr=0,cyclepr=0,deadpr=0,inc=inf,tours=0;bool outside=false;
 std::vector<int>group,deg,pick,best;std::vector<E>edge;std::vector<std::vector<int>> neighbors;
 int get(const std::vector<int>&f,int x){while(f[x]!=x)x=f[x];return x;}
 void run(std::vector<int> res,std::vector<int> parent,std::vector<uint8_t>open,I base,int left,int qneed=0){
  if(outside)return;if(++steps>maxN){outside=true;return;}
  if(qneed>left)return;
  if(left==0){tours++;if(base<inc){inc=base;best=pick;}return;}
  int chosen=-1,br=std::numeric_limits<int>::max(); I bd=0;
  std::vector<int> v0;
  for(int k=0;k<n;k++)if(res[k]){
   int low=std::numeric_limits<int>::max(),low2=low;
   std::vector<int> opts;
   for(int id:neighbors[k])if(open[id]){
    E e=edge[id];int v=e.a^e.b^k;if(res[v]<=0)continue;
    if(left>1&&get(parent,group[k])==get(parent,group[v]))continue;
    opts.push_back(id);
    if(e.w<low){low2=low;low=e.w;}else low2=std::min(low2,e.w);
   }
   if(int(opts.size())<res[k]){deadpr++;return;}
   bd+=low;if(res[k]==2)bd+=low2;
   int p=opts.size();if(res[k]==2)p=p*(p-1)/2;
   if(p<br){br=p;chosen=k;v0=std::move(opts);}
  }
  if(base+(bd/2+(bd%2>0))>=inc){boundpr++;return;}
  if(chosen<0){deadpr++;return;}
  std::sort(v0.begin(),v0.end(),[&](int a,int b){return edge[a].w<edge[b].w;});
  for(int z:neighbors[chosen])open[z]=0;
  auto try0=[&](int z,int w){
   auto a=res, p=parent;int cnt=left;int len=0;int nextneed=qneed;I wx=base;
   for(int j:{z,w})if(j>=0){
    auto e=edge[j];int u=e.a,v=e.b;
    int p0=get(p,group[u]),p1=get(p,group[v]);
    if(p0==p1&&cnt>1){cyclepr++;return;}
    if(p0!=p1)p[p0]=p1;
    if(a[u]<1||a[v]<1){deadpr++;return;}
    a[u]--;a[v]--;cnt--;wx+=e.w;len++; if(nextneed>0&&novel[j])--nextneed;
   }
   pick.push_back(z);if(w>=0)pick.push_back(w);
   run(std::move(a),std::move(p),open,wx,cnt,nextneed);
   while(len--)pick.pop_back();
  };
  if(res[chosen]==1)for(int z:v0){try0(z,-1);if(outside)break;}
  else for(int i=0;i<int(v0.size());i++){for(int j=i+1;j<int(v0.size());j++){try0(v0[i],v0[j]);if(outside)break;}if(outside)break;}
 }
};

}
#include <unordered_set>
#include <chrono>
int main(int argc,char**argv){
 if(argc!=8)return 2;
 Data d(argv[1]);string output=argv[2];int lane=stoi(argv[3]),exp=stoi(argv[4]),seconds=stoi(argv[5]); if(lane<0||lane>3||exp<0||seconds<=0)return 3;
 int arm=stoi(argv[6]); assert(0<=arm&&arm<3); int seed=(exp+lane/2)%d.ns, mode=3; int budget[3]={0,12,30}; int cap=budget[arm]; int limit=(lane==0?18:lane==1?22:lane==2?30:36)+2*(exp%3);
 if(mode<0||mode>5||seed<0||seed>=d.ns||limit<3)return 3;
 State q(d);q.load(d.seeds[seed]);assert(q.val==d.ref);
 mt19937_64 rng(9304151ull+39713ull*mode+261ull*seed+2309ull*exp);
 const int n=d.n;
 vector<char> used(n),live(d.n);vector<I> where(n,-1),C;C.reserve(96);
 vector<int> active;active.reserve(96);
 vector<I> cold=d.spec;if(cold.empty())cold=d.outer;if(cold.empty())return 4;
 vector<I> saved=d.seeds[seed],bref=d.seeds[0];
 vector<char> ref(d.ne),bestmask(d.ne),escape(d.ne);
 for(I e:bref)ref[e]=true;for(I e:saved)bestmask[e]=true;
 L checks=0,closed=0,capped=0,visits=0,negative=0,ties=0,improved=0,walk_ties=0,best=0,bestNovel=0;
 L active_sum=0,edge_sum=0,up=0,recover=0,esc=0,escVal=0,eligible=0,rst=0,stuck=0;int maxk=0;vector<I> chosen_best,cut_best;
 unordered_set<H> visited{q.hash};
 auto now=chrono::steady_clock::now();
 auto deadline=now+chrono::seconds(seconds);auto pulse=now;

 struct Receipt {
  bool present=false, entered=false;
  L predecessor=0, step=0, epoch=0;
  H ph=0,ch=0;
  vector<I> rm,ad;
 };
 Receipt bestreceipt, escReceipt;
 auto serialize=[&](ofstream&f,const Receipt &r){
  if(!r.present){f<<"null";return;}
  auto list=[&](const vector<I>&v){
   f<<"[";for(size_t j=0;j<v.size();j++){if(j)f<<",";f<<v[j];}f<<"]";
  };
  f<<"{\"predecessor_delta\":"<<r.predecessor<<",\"iteration\":"<<r.step<<",\"epoch\":"<<r.epoch
   <<",\"predecessor_hash\":\""<<r.ph<<"\",\"child_hash\":\""<<r.ch<<"\",\"entered\":"<<(r.entered?"true":"false")
   <<",\"rm\":";
  list(r.rm);f<<",\"ad\":";list(r.ad);f<<"}";
 };

 array<L,3> visits_ce{0,0,0};
 vector<I> commonIds;
 {
  ifstream f(argv[7],ios::binary|ios::ate);
  if(!f||f.tellg()<4||f.tellg()%4)throw runtime_error("common mask bytes");
  size_t n=f.tellg()/4;f.seekg(0);readv(f,commonIds,n);
  if(!is_sorted(commonIds.begin(),commonIds.end())||adjacent_find(commonIds.begin(),commonIds.end())!=commonIds.end()||commonIds.front()<0||commonIds.back()>=d.ne)
   throw runtime_error("common mask IDs");
 }
 vector<uint8_t> common(d.ne,0);for(I e:commonIds)common[e]=1;
 struct Common {
  bool valid=false,accepted=false; H hash=0; L price=0,iter=0; I changed=0,linked=0;vector<I> rm,ad;Receipt trace;
 };
 array<Common,3> ce;
 auto keep_common=[&](int cls,bool accepted,int changed,int linked,const Receipt* trace){
  Common&r=ce[cls];L price=q.val-d.ref;
  if(r.valid&&(r.price<price||(r.price==price&&r.hash<=q.hash)))return;
  r.valid=true;r.accepted=accepted;r.price=price;r.hash=q.hash;r.iter=checks;r.changed=changed;r.linked=linked;r.rm.clear();r.ad.clear();if(trace)r.trace=*trace;
  for(I e=0;e<d.ne;e++){
   if(ref[e]&&!q.on[e])r.rm.push_back(e);
   if(!ref[e]&&q.on[e])r.ad.push_back(e);
  }
  assert(r.rm.size()==r.ad.size());
 };
 auto observe=[&](bool accepted,int linked,const Receipt* trace){
  int touched=0;for(I e:commonIds)touched+=(bool(ref[e])!=bool(q.on[e]));
  int c=touched>0;
  if(accepted){++visits_ce[c];if(c&&linked>=5)++visits_ce[2];}
  keep_common(c,accepted,touched,linked,nullptr);
  if(accepted&&c&&linked>=5)keep_common(2,true,touched,linked,trace);
 };
 auto write_common=[&](){
  ofstream f(output+".common.tmp");
  auto arr=[&](const vector<I>&v){ f<<"[";for(size_t i=0;i<v.size();i++){if(i)f<<",";f<<v[i];}f<<"]";};
  f<<"{\"classes\":[";
  for(int j=0;j<3;j++){
   if(j)f<<",";
   auto&r=ce[j];if(!r.valid){f<<"null";continue;}
   f<<"{\"delta\":"<<r.price<<",\"hash\":\""<<r.hash<<"\",\"accepted\":"<<(r.accepted?"true":"false")
    <<",\"iteration\":"<<r.iter<<",\"changed_fixed_mask\":"<<r.changed<<",\"linked_fixed_mask\":"<<r.linked<<",\"rm\":";
   arr(r.rm);f<<",\"ad\":";arr(r.ad);f<<",\"trace\":";serialize(f,r.trace);f<<"}";
  }
  f<<"],\"accepted_counts\":["<<visits_ce[0]<<","<<visits_ce[1]<<","<<visits_ce[2]<<"],\"iteration\":"<<checks<<"}\n";
  f.close();
  if(rename((output+".common.tmp").c_str(),(output+".common").c_str())!=0)throw runtime_error("publish fixed measurements");
 };
 auto write=[&](){
  ofstream f(output+".tmp");
  f<<"{\"shape\":["<<d.n<<","<<d.ne<<","<<d.nc<<"],\"mode\":"<<lane<<",\"run\":"<<exp<<",\"seed\":"<<seed<<",\"iteration\":"<<checks<<",\"accepted\":"<<walk_ties<<",\"large\":"<<checks<<",\"resets\":"<<rst<<",\"arm\":"<<arm<<",\"eligible\":"<<eligible<<",\"uphill\":"<<up<<",\"recovered\":"<<recover<<",\"escape_score\":"<<escVal<<",\"escape_portals\":"<<esc<<",\"exact_cases\":"<<closed
   <<",\"capped_cases\":"<<capped<<",\"nodes\":"<<visits<<",\"ties\":"<<ties<<",\"negative\":"<<negative
   <<",\"walk_ties\":"<<walk_ties<<",\"improvements\":"<<improved<<",\"delta\":"<<best<<",\"fragment_sum\":"<<active_sum
   <<",\"candidate_sum\":"<<edge_sum<<",\"max_fragments\":"<<maxk<<",\"new_cold_in_best\":"<<bestNovel<<",\"rm\":[";
  bool comma=false;for(int j=0;j<d.ne;j++)if(ref[j]&&!bestmask[j]){if(comma)f<<',';comma=true;f<<j;}
  f<<"],\"ad\":[";comma=false;for(int j=0;j<d.ne;j++)if(!ref[j]&&bestmask[j]){if(comma)f<<',';comma=true;f<<j;}
  f<<"],\"er\":["; comma=false;
  if(esc)for(I j=0;j<d.ne;j++)if(ref[j]&&!escape[j]){if(comma)f<<',';comma=true;f<<j;}
  f<<"],\"ea\":["; comma=false;
  if(esc)for(I j=0;j<d.ne;j++)if(!ref[j]&&escape[j]){if(comma)f<<',';comma=true;f<<j;}
  f<<"],\"best_receipt\":";serialize(f,bestreceipt);f<<",\"escape_receipt\":";serialize(f,escReceipt);f<<"}\n";f.close();
  if(rename((output+".tmp").c_str(),output.c_str())!=0)throw runtime_error("publish");
  write_common();
 };
 write();
 while(chrono::steady_clock::now()<deadline) {
  if(stuck>2200){q.load(d.seeds[(seed+rst)%d.ns]);++rst;stuck=0;} ++stuck;
  int nb=limit+(rng()%5)-2;nb=max(nb,4);
  C.clear();
  auto take=[&](int p){p=(p+n)%n;if(q.eat[p]>=0&&!used[p]&&int(C.size())<nb){C.push_back(p);used[p]=true;}};
  auto endpoint=[&](int v){
   int p=q.pos[v],q0=(p+n-1)%n;
   if(q.eat[p]<0||(q.eat[q0]>=0&&rng()%2))swap(p,q0);
   take(p);
   if(mode>=4&&rng()%4==0)take(q0);
  };
  // Build a joint three-cut proposal from a new edge and two partner
  // connections before opening any slot. A complete move still must
  // satisfy the exact connectivity check in the unchanged search.
  if(mode!=0 && lane>=0) {
   struct Pack{L w;I p,q,r;};
   vector<Pack> bank;bank.reserve(180);
   for(int h=0;h<5;h++){
    int e=cold[rng()%cold.size()];if(q.on[e])continue;
    int u=d.u[e],v=d.v[e];
    for(int pu:{q.pos[u],(q.pos[u]+n-1)%n})for(int pv:{q.pos[v],(q.pos[v]+n-1)%n}){
     if(pu==pv||q.eat[pu]<0||q.eat[pv]<0)continue;
     int a=q.T[pu]^q.T[(pu+1)%n]^u,b=q.T[pv]^q.T[(pv+1)%n]^v;
     auto l=d.head[a],r=d.head[a+1];
     if(l==r)continue;
     for(int s=0;s<min(10,r-l);s++){
      int f=d.edges[l+rng()%(r-l)];if(q.on[f]||f==e)continue;
      int x=d.u[f]^d.v[f]^a;
      for(int pt:{q.pos[x],(q.pos[x]+n-1)%n}){
       if(pt==pu||pt==pv||q.eat[pt]<0)continue;
       int t=q.T[pt]^q.T[(pt+1)%n]^x;
       int g=d.get(t,b);if(g<0||q.on[g]||g==e||g==f)continue;
       L w=1ll*d.w[e]+d.w[f]+d.w[g]-d.w[q.eat[pu]]-d.w[q.eat[pv]]-d.w[q.eat[pt]];
       int novel=(d.tag[e]==1)+(d.tag[f]==1)+(d.tag[g]==1);
       // Retain a tail of positive-priced packages; they can be
       // complemented by additional cut positions in the larger move.
       w=3*w-5*novel+int(rng()%13);
       if(bank.size()<1500)bank.push_back({w,pu,pv,pt});
      }
     }
    }
   }
   if(!bank.empty()){
    int m=min(10,(int)bank.size());
    partial_sort(bank.begin(),bank.begin()+m,bank.end(),[](auto a,auto b){return a.w<b.w;});
    auto p=bank[rng()%m];
    take(p.p);take(p.q);take(p.r);
   }
  }
  if(mode!=0) {
   int supports=(mode==1?1:mode==2?2:mode==3?3:4);
   for(int j=0;j<supports;j++){
    const auto&bank=(j==0||mode==2)?cold:d.outer;
    int e=bank.empty()?cold[rng()%cold.size()]:bank[rng()%bank.size()];
    if(q.on[e])e=cold[rng()%cold.size()];
    endpoint(d.u[e]);endpoint(d.v[e]);
   }
  }
  if(C.empty())take(q.vari[rng()%q.vari.size()]);
  while(int(C.size())<nb){
   int before=C.size();
   for(int t=0;t<40&&int(C.size())<nb;t++){
    int j=C[rng()%C.size()],v=q.T[(j+(rng()&1))%n],a=d.head[v],b=d.head[v+1];
    if(a==b||rng()%10==0){take(q.vari[rng()%q.vari.size()]);continue;}
    if(lane==0){int e=d.edges[a+rng()%(b-a)],w=d.u[e]^d.v[e]^v;endpoint(w);continue;}
    pair<L,I> cand[72]; I cn=0;
    const I len=b-a,mn=min<I>(len,lane==1?16:32),off=rng()%len;
    for(I r=0;r<mn;r++){
     I e=d.edges[a+(off+r)%len];if(q.on[e])continue;
     I w=d.u[e]^d.v[e]^v,p=q.pos[w];
     for(I x:{p,(p+n-1)%n}){
      I c=q.eat[x];if(c<0||used[x])continue;
      I h=q.T[x]^q.T[(x+1)%n]^w;
      L score=3ll*d.w[e]-3ll*d.w[c]-I(d.tag[e]==1)*15+I(rng()%19);
      if(lane>=2){
       I lo=d.head[h],hi=d.head[h+1],best=95,ret=120;
       for(I s=0;s<min<I>(6,hi-lo);s++){
        I l=d.edges[lo+rng()%(hi-lo)];if(q.on[l])continue;
        I t=d.u[l]^d.v[l]^h,y=q.pos[t],r0=q.eat[y],r1=q.eat[(y+n-1)%n];
        if(r0<0&&r1<0)continue;
        I wide=max(r0>=0?d.w[r0]:0,r1>=0?d.w[r1]:0);
        best=min(best, max(-45,d.w[l]-wide));
        if(used[y]||used[(y+n-1)%n])ret=min(ret,d.w[l]);
       }
       score+=2ll*best+min(ret,95);
      }
      if(cn<72)cand[cn++]={score,x};
     }
    }
    if(cn==0)continue;
    int top=min<I>(cn,lane==1?6:16);
    partial_sort(cand,cand+top,cand+cn);
    I r=lane==1?rng()%top:min<I>(rng()%top,rng()%top);
    take(cand[r].second);
   }
   if((int)C.size()==before)take(q.vari[rng()%q.vari.size()]);
  }
  for(int p:C)used[p]=false;
  std::sort(C.begin(),C.end());int k=C.size();
  exact::Search S;S.c=k;S.maxN=(lane==0?5800:lane==1?7300:lane==2?9800:12500);
  vector<I> V;V.reserve(2*k);
  L old=0;vector<I> rm;rm.reserve(k);
  auto touch=[&](I u,int group){
   int y=where[u];
   if(y<0){y=V.size();V.push_back(u);where[u]=y;S.deg.push_back(1);S.group.push_back(group);}
   else{assert(S.group[y]==group&&S.deg[y]==1);S.deg[y]=2;}
  };
  for(int j=0;j<k;j++){
   int e=q.eat[C[j]];assert(e>=0);rm.push_back(e);old+=d.w[e];
   touch(q.T[(C[j]+1)%n],j);touch(q.T[C[(j+1)%k]],j);
  }
  S.n=V.size();S.neighbors.resize(S.n);
  for(int j=0;j<S.n;j++){
   I u=V[j];
   for(int p=d.head[u];p<d.head[u+1];p++){
    int id=d.edges[p],v=d.u[id]^d.v[id]^u,b=where[v];
    if(b>j&&S.group[b]!=S.group[j]){
     int z=S.edge.size();S.edge.push_back({j,b,d.w[id],id});S.neighbors[j].push_back(z);S.neighbors[b].push_back(z);
    }
   }
  }
  for(I u:V)where[u]=-1;
  S.m=S.edge.size();assert(S.m>=k);
  vector<int> par(k);std::iota(par.begin(),par.end(),0);
  int qneed=(lane==0?(checks%5<=1?0:(checks%5==2?1:2)):(checks%5<4?0:1));
  for(auto&e:S.edge)S.novel.push_back(d.tag[e.key]==1&&!q.on[e.key]);
  if(std::count(S.novel.begin(),S.novel.end(),1)<qneed){++checks;continue;}
  ++eligible;
  int livecap=cap;
  if(lane==3){I t=checks%12001;livecap=t<4200?cap:t>10200?0:I(1LL*cap*(10200-t)/6000);}
  S.inc=(qneed?livecap:0)-(q.val-d.ref)+1;
  S.run(S.deg,par,vector<uint8_t>(S.m,1),-old,k,qneed);
  ++checks;active_sum+=k;edge_sum+=S.m;maxk=max(maxk,k);visits+=S.steps;
  if(S.outside)++capped;else ++closed;
  if(S.inc<0)++negative;
  if(S.inc==0)++ties;
  if(!S.best.empty()){
   L ncold=0;L d0=-old;
   vector<I> ids;
   for(int z:S.best){int e=S.edge[z].key;ids.push_back(e);d0+=d.w[e];ncold+=(d.tag[e]==1&&!q.on[e]);}
   assert(d0==S.inc&&ids.size()==rm.size());
   vector<char> cand(q.on.begin(),q.on.end());
   for(I e:rm)cand[e]=false;
   for(I e:ids)cand[e]=true;
   int cc=0,base_cold=0,diff=0;
   for(I e:d.spec){cc+=cand[e];base_cold+=q.on[e];}
   H hash0=q.hash;for(I e:rm)hash0^=mix(e+1ull);for(I e:ids){hash0^=mix(e+1ull);diff+=!q.on[e];}
   L next=q.val+d0-d.ref;
   bool save_escape=next>0&&(cc>esc||(cc==esc&&next<escVal));
   bool save_best=next<best||(next==best&&cc>bestNovel);
   bool entered=diff>=2&&!visited.count(hash0)&&(next<q.val-d.ref||(next==0&&q.val>d.ref)||(ncold>=1&&(cc>=base_cold)&&(arm==0||next<=livecap))) && (d0<0||next==0||rng()%7==0);
   Receipt receipt;
   if(save_best||save_escape){
    receipt.present=true;receipt.entered=entered;receipt.predecessor=q.val-d.ref;receipt.step=checks;receipt.epoch=rst;
    receipt.ph=q.hash;receipt.ch=hash0;
    for(I e:rm)if(q.on[e]&&!cand[e])receipt.rm.push_back(e);
    for(I e:ids)if(!q.on[e]&&cand[e])receipt.ad.push_back(e);
    auto normalize=[](vector<I>&v){sort(v.begin(),v.end());v.erase(unique(v.begin(),v.end()),v.end());};
    normalize(receipt.rm);normalize(receipt.ad);
    L delta=0;H hh=q.hash;
    for(I e:receipt.rm){delta-=d.w[e];hh^=mix(e+1ull);}
    for(I e:receipt.ad){delta+=d.w[e];hh^=mix(e+1ull);}
    assert(receipt.rm.size()==receipt.ad.size()&&delta==d0&&hh==hash0);
   }
   if(entered){
    vector<I> seq;seq.reserve(d.nc);
    for(I e=0;e<d.ne;e++)if(cand[e])seq.push_back(e);
    int commonLinked=0; Receipt commonTrace;
    {
     vector<I> p(V.size()),cost(V.size(),0);vector<char> mark(V.size());
     iota(p.begin(),p.end(),0);
     auto root=[&](I x){while(x!=p[x])x=p[x];return x;};
     auto join=[&](I x,I y){p[root(x)]=root(y);};
     auto index=[&](I u){auto j=find(V.begin(),V.end(),u);assert(j!=V.end());return I(j-V.begin());};
     for(I e:rm)if(!cand[e])join(index(d.u[e]),index(d.v[e]));
     for(int e:S.best){auto z=S.edge[e];if(!q.on[z.key])join(z.a,z.b);}
     for(I e:rm)if(!cand[e]){auto k=root(index(d.u[e]));++cost[k];mark[k]|=common[e];}
     for(int e:S.best){auto z=S.edge[e];if(!q.on[z.key])mark[root(z.a)]|=common[z.key];}
     for(int z=0;z<(int)V.size();z++)if(mark[z])commonLinked=max(commonLinked,int(cost[z]));
    }
    if(commonLinked>=5){
     commonTrace.present=true;commonTrace.entered=true;commonTrace.predecessor=q.val-d.ref;
     commonTrace.step=checks;commonTrace.epoch=rst;commonTrace.ph=q.hash;commonTrace.ch=hash0;
     for(I e:rm)if(!cand[e])commonTrace.rm.push_back(e);
     for(I e:ids)if(!q.on[e])commonTrace.ad.push_back(e);
     sort(commonTrace.rm.begin(),commonTrace.rm.end());sort(commonTrace.ad.begin(),commonTrace.ad.end());
    }
    assert(seq.size()==d.nc);
    L was=q.val;up+=next>0&&d0>0;recover+=was>d.ref&&next<=0;stuck=0;q.load(seq);assert(q.hash==hash0&&q.val==was+d0);
    visited.insert(hash0);++walk_ties;observe(true,commonLinked,&commonTrace);
   }
   if(save_escape){escape=cand;esc=cc;escVal=next;escReceipt=receipt;}
   if(save_best){best=next;bestNovel=cc;bestmask=cand;bestreceipt=receipt;if(best<0){++improved;write();}}

  }
  if(chrono::steady_clock::now()-pulse>chrono::seconds(20)){write();pulse=chrono::steady_clock::now();}
 }
 write();
 cout<<checks<<" "<<closed<<" "<<capped<<" "<<best<<"\n";
}

