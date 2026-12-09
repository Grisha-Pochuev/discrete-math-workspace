#include<bits/stdc++.h>
using namespace std;using ll=long long;using U=uint64_t;
struct Edge{int a,b,w,t;};using Pair=array<int,2>;
int n;vector<Edge>E;vector<Pair>F;vector<int>C;unordered_map<U,int>ix;vector<int>tag;U seed;
U key(int a,int b){if(a>b)swap(a,b);return (U(a)<<32)|U(b);}
U mix(U x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
U next0(){seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;return seed;}
template<class T> void get(ifstream&f,vector<T>&v,int n1){v.resize(n1);if(!f.read((char*)v.data(),ll(n1)*sizeof(T)))throw runtime_error("truncated");}
int find0(int a,int b){auto p=ix.find(key(a,b));return p==ix.end()?-1:p->second;}
struct M{int a,b,x,y,d,p,r;U id;};
struct S{
 vector<Pair>a,id;vector<int>cid,suc;vector<char>sel;ll w;int k;U sig;
 S(vector<char> c,ll v):a(n,{-1,-1}),id(n,{-2,-2}),cid(n,-1),suc(n,-1),sel(move(c)),w(v),k(0),sig(0){
  auto add=[&](int a0,int b,int z){assert(a0!=b);int i=(a[a0][0]>=0);assert(a[a0][i]<0);a[a0][i]=b;id[a0][i]=z;};
  for(auto q:F){add(q[0],q[1],-1);add(q[1],q[0],-1);}
  ll d=0;
  for(int j=0;j<int(E.size());j++)if(sel[j]){
   auto e=E[j];add(e.a,e.b,j);add(e.b,e.a,j);d+=e.w;sig^=mix(j+18109ULL);
  }
  assert(w==d);
  for(int u=0;u<n;u++)if(cid[u]<0){
   int v=u,pr=-1,cnt=0;
   do {
    assert(v>=0&&cid[v]<0&&a[v][0]>=0&&a[v][1]>=0&&a[v][0]!=a[v][1]);
    cid[v]=k;int b=(a[v][0]==pr?a[v][1]:a[v][0]);suc[v]=b;pr=v;v=b;cnt++;
   }while(v!=u);
   assert(cnt>=3);k++;
  }
 }
 S step(M m)const{
  auto c=sel;assert(c[m.a]&&c[m.b]&&!c[m.x]&&!c[m.y]);
  c[m.a]=c[m.b]=0;c[m.x]=c[m.y]=1;S s(move(c),w+m.d);if(s.k!=m.p||s.sig!=m.id){cerr<<"state "<<k<<" wanted "<<m.p<<" got "<<s.k<<" hash "<<(s.sig==m.id)<<"\n";auto [x,y,t,w2]=E[m.x];cerr<<"edges "<<x<<" "<<y<<" "<<E[m.a].a<<" "<<E[m.a].b<<" "<<E[m.b].a<<" "<<E[m.b].b<<" suc "<<suc[x]<<" "<<suc[y]<<"\n";abort();}return s;
 }
};
vector<M> menu(const S&s,int kind,int cap,int sample,int K,int shape,const unordered_set<U>&seen,ll&draw,ll&viable){
 auto cmp=[](const M&A,const M&B){return tie(A.r,A.id)<tie(B.r,B.id);};
 priority_queue<M,vector<M>,decltype(cmp)>Q(cmp);
 unordered_set<U> ids;
 const int size=sample?sample:int(E.size());int base=int(next0()%E.size());
 for(int p=0;p<size;p++){
  int j=sample?(p%3==0?tag[next0()%tag.size()]:int(next0()%E.size())):(base+p)%E.size();
  if(s.sel[j])continue;
  const auto q=E[j];const int x=q.a,y=q.b;bool same=s.cid[x]==s.cid[y];
  if(kind==-1&&same)continue;
  if((kind==0||kind==1)&&!same)continue;
  for(int i=0;i<2;i++)for(int t=0;t<2;t++){
   const int a=s.id[x][i],b=s.id[y][t];if(a<0||b<0||a==b)continue;
   const int u=s.a[x][i],v=s.a[y][t];if(u==y||v==x||u==v)continue;
   const bool split=same&&((s.suc[x]==u)!=(s.suc[y]==v));int parts=s.k+(same?(split?1:0):-1);
   if(parts>cap||(kind==1&&!split)||(kind==0&&split))continue;
   int h=find0(u,v);draw++;
   if(h<0||h==j||s.sel[h])continue;
   int d=E[j].w+E[h].w-E[a].w-E[b].w;
   U id=s.sig^mix(a+18109ULL)^mix(b+18109ULL)^mix(j+18109ULL)^mix(h+18109ULL);
   if(seen.count(id)||!ids.insert(id).second)continue;
   viable++;
   // Let several different boundary joins through instead of only one cheapest restoration.
   const int pen=(shape==1?0:shape==2?int(mix(id^seed)%17):int(mix(id^seed)%5));
   int rk=32*d+pen-(shape==3&&(E[j].t||E[h].t)?24:0);
   M z={a,b,j,h,d,parts,rk,id};
   if(int(Q.size())<K)Q.push(z);else if(cmp(z,Q.top())){Q.pop();Q.push(z);}
  }
 }
 vector<M>m;while(!Q.empty()){m.push_back(Q.top());Q.pop();}reverse(m.begin(),m.end());return m;
}
int main(int argc,char**argv){
 if(argc!=6)return 2;
 int lane=atoi(argv[2]),duration=atoi(argv[3]),arm=atoi(argv[4]);string out=argv[5];
 ifstream file(argv[1],ios::binary);array<ll,5>header;if(!file.read((char*)header.data(),40))return 3;
 n=header[0];ll base=header[4];get(file,F,header[1]);get(file,E,header[2]);get(file,C,header[3]);
 for(int j=0;j<int(E.size());j++){auto z=E[j];assert(z.a>=0&&z.a<z.b&&z.b<n&&z.w>=0);assert(ix.emplace(key(z.a,z.b),j).second);if(z.t)tag.push_back(j);}
 assert(!tag.empty());for(auto z:F)assert(!ix.count(key(z[0],z[1])));
 seed=27595000815ULL+97261ULL*(1+lane)+92779413ULL*arm;
 vector<char> flags(E.size());for(int j:C)flags[j]=1;
 S best(flags,base),current=best;assert(best.k==1);
 vector<S> pool;pool.push_back(best);unordered_set<U> stored={best.sig},seen;
 ll nTr=0,nGood=0,splits=0,joins=0,kept=0,up=0,spread=0;int maxk=1,bestEdits=0,cycles=0;
 auto now=[](){return chrono::steady_clock::now();};auto until=now()+chrono::seconds(duration);
 auto save=[&](){
  ofstream f(out+".tmp");f<<"{\"arm\":"<<arm<<",\"lane\":"<<lane<<",\"best\":"<<best.w-base<<",\"trials\":"<<nTr<<",\"eligible\":"<<nGood<<",\"splits\":"<<splits<<",\"merges\":"<<joins<<",\"competitive\":"<<kept<<",\"uphill\":"<<up<<",\"maxparts\":"<<maxk<<",\"pool\":"<<pool.size()<<",\"iterations\":"<<cycles<<",\"selected\":[";
  bool first=true;for(int j=0;j<int(best.sel.size());j++)if(best.sel[j]){if(!first)f<<",";first=false;f<<j;}
  f<<"]}\n";f.close();rename((out+".tmp").c_str(),out.c_str());
 };
 auto update=[&](const S&s){
  assert(s.k==1);
  int d=0;for(int j=0;j<int(E.size());j++)d+=s.sel[j]&&!flags[j];
  if(s.w<best.w||(s.w==best.w&&d>bestEdits)){best=s;bestEdits=d;save();}
  if(s.w<=best.w+90&&!stored.count(s.sig)){
   stored.insert(s.sig);
   if(pool.size()<18)pool.push_back(s);else if(d>=12){int i=1+next0()%(pool.size()-1);pool[i]=s;}
  }
 };
 save();
 for(;now()<until;cycles++){
  if(cycles%11==0){
   if(cycles%33==0)seen.clear();
   current=(cycles%22==0?best:pool[next0()%pool.size()]);
  }
  // Controlled allowance is per repaired whole cycle; discounted multi-cycle totals cannot update best.
  int cap=(lane==1?2:lane==2?3:4);
  int sample=(lane==1?0:lane==2?17500:28500);
  const int debt=(lane==1?36:lane==2?116:250);
  if(cycles%3==2){
   auto v=menu(current,0,1,sample?sample:24000,14,lane,seen,nTr,nGood);
   if(!v.empty()){
    int k=(cycles%7==0?next0()%min(size_t(8),v.size()):0);M z=v[k];
    if(z.d<=(cycles%5==1?12:3)&&current.w+z.d<=best.w+debt){
     current=current.step(z);seen.insert(current.sig);up+=z.d>0;update(current);
    }
   }
  }else{
   S root=current;auto b=menu(root,1,cap,sample,22,lane,seen,nTr,nGood);bool done=false;
   for(int a=0;a<min(int(b.size()),lane==1?8:lane==2?6:5)&&now()<until;a++){
    if(a>0&&cycles%4!=0){int k=a+int(next0()%(b.size()-a));swap(b[k],b[a]);}
    auto h=b[a];if(h.d>debt/3)continue;
    S s=root.step(h);seen.insert(s.sig);splits++;maxk=max(maxk,s.k);
    if(cap>=3&&cycles%3!=0){
     for(int level=2;level<cap&&now()<until;level++){
      auto d=menu(s,1,cap,12000,7,lane,seen,nTr,nGood);
      if(d.empty()||d.front().d>debt/3)break;
      M z=d[int(next0()%min(size_t(4),d.size()))];if(z.d>debt/2)break;
      s=s.step(z);seen.insert(s.sig);splits++;maxk=max(maxk,s.k);
     }
    }
    vector<S> L;L.push_back(move(s));
    for(int q=0;q<cap&&now()<until;q++){
     vector<S> X;
     for(const S&z:L){
      auto w=menu(z,-1,cap,0,lane==1?2:lane==2?4:5,lane,seen,nTr,nGood); // exhaustive possible joins in the supplied graph
      for(auto e:w){
       if(z.w+e.d>current.w+debt)continue;
       auto y=z.step(e);seen.insert(y.sig);joins++;
       if(y.k==1){
        if(y.w<=current.w+debt/3&&y.w<=best.w+debt){update(y);kept++;if(y.w<=current.w||(!done&&cycles%5==0)){current=move(y);done=true;}}
       }else X.push_back(move(y));
      }
      if(now()>=until)break;
     }
     if(X.empty())break;
     sort(X.begin(),X.end(),[](auto const&a,auto const&b){return tie(a.w,a.sig)<tie(b.w,b.sig);});
     if(X.size()>(lane==3?6:3))X.erase(X.begin()+(lane==3?6:3),X.end());
     L=move(X);
    }
    if(done&&cycles%4==0)break;
   }
  }
  if(cycles%5==0)save();
  if(best.w<=base-1000000000LL)break;
 }
 assert(best.k==1);save();return 0;
}
