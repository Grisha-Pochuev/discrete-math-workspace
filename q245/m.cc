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
 Candidate v;if(end<2)return v;
 for(I mask=lim-1;end!=0;){
  v.pat.push_back(end);I p=prev[at(mask,end,state)];assert(p>=0);mask^=1<<(end/2);end=p/K;state=p%K;
 }
 v.pat.push_back(0);reverse(v.pat.begin(),v.pat.end());assert((I)v.pat.size()==k);
 for(I i=0;i<k;i++){
  I j=id[v.pat[i]][v.pat[(i+1)%k]],e=q.eat[C[i]];assert(e>=0&&j>=0);
  v.rm.push_back(e);v.add.push_back(j);v.delta+=L(d.w[j])-d.w[e];
 }
 auto tmp=v.add;sort(tmp.begin(),tmp.end());
 assert(adjacent_find(tmp.begin(),tmp.end())==tmp.end());v.ok=true;return v;
}
int main(int argc,char**argv){
 if(argc!=6)return 2;
 string file=argv[1],dst=argv[2];I lane=stoi(argv[3]),exp=stoi(argv[4]),sec=stoi(argv[5]);assert(lane>=0&&lane<4&&exp>=0&&sec>0);
 Data d(file);State q(d);const I family=(lane==2?1:lane); const I first=(exp+family*3)%d.ns;
 q.load(d.seeds[first]);assert(q.val==d.ref);
 vector<uint8_t> save=q.on,ref(d.ne);for(I e:d.seeds[0])ref[e]=1;
 mt19937_64 rng(718325013ull+10519ull*exp+70423ull*family);
 auto until=chrono::steady_clock::now()+chrono::seconds(sec),tick=chrono::steady_clock::now();
 L best=d.ref,checks=0,valid=0,accept=0,neutral=0,uphill=0,strict=0,skipped=0,resets=0,diverse=0,large=0;
 L path_steps=0,paired_attempts=0,paired_feasible=0,path_joins=0,strict_copy=0,neutral_at_best=0; I best_anchor=first;unordered_set<H> known{q.hash};
 auto write=[&](){
  ofstream f(dst+".tmp");
  f<<"{\"shape\":["<<d.n<<","<<d.ne<<","<<d.nc<<"],\"run\":"<<exp<<",\"mode\":"<<lane<<",\"iteration\":"<<checks
   <<",\"paired_attempts\":"<<paired_attempts<<",\"paired_feasible\":"<<paired_feasible<<",\"path_steps\":"<<path_steps<<",\"path_joins\":"<<path_joins<<",\"strict_promotions\":"<<strict_copy<<",\"feasible\":"<<valid<<",\"accepted\":"<<accept<<",\"large\":"<<large<<",\"ties\":"<<neutral<<",\"uphill\":"<<uphill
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
 while(chrono::steady_clock::now()<until){
  ++checks;
  if(checks%18013==0){
   ++resets;
   I x=(first+resets)%d.ns;q.load(d.seeds[x]);assert(q.val==d.ref);known.clear();known.insert(q.hash);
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
  if(!q.on[e]){
   I u=d.u[e],v=d.v[e],a=rec(u),b=rec(v);
   if(a>=0&&b>=0&&a!=b){
    add_cut(a);add_cut(b);fr.push_back(mate(a,u));fr.push_back(mate(b,v));
    forced=e;
   }
  }
  if(C.empty()){I j=q.vari[rng()%q.vari.size()];add_cut(j);fr.push_back(q.T[j]);fr.push_back(q.T[(j+1)%d.n]);}
  const bool paired=(lane>=2);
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
  if(forced2>=0)++paired_attempts;
  auto z=optimize(d,q,C,forced,forced2,2,shake,rng);
  paired_feasible+=(forced2>=0&&z.ok);
  if(!z.ok){++skipped;continue;}++valid;
  L next=q.val+z.delta;I cap=(lane==3?64:42);
  if(next>d.ref+cap||(z.delta>0&&!shake))continue;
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
  ++accept;neutral+=z.delta==0;uphill+=z.delta>0;large+=k>=8;
  if(next<d.ref)++strict;
  if(next<=best){
   L nov=0;for(I j=0;j<d.ne;j++)nov+=q.on[j]&&!ref[j];
   if(next<best||nov>diverse){if(next<best)++strict_copy;save=q.on;best=next;diverse=nov;best_anchor=(first+resets)%d.ns;if(next<d.ref)write();}
  }
  if(chrono::steady_clock::now()-tick>chrono::seconds(120)){write();tick=chrono::steady_clock::now();}
 }
 write();cout<<checks<<" "<<accept<<" "<<strict<<" "<<best-d.ref<<"\n";
}
