#include<bits/stdc++.h>
using namespace std;using ll=long long;using U=uint64_t;
struct E0{int a,b,w,t;};using Pair=array<int,2>;
int n;vector<E0>E;vector<Pair>F;vector<int>C,tag;vector<vector<int>>adjg;unordered_map<U,int>ix;U rng;
U ky(int a,int b){if(a>b)swap(a,b);return (U(a)<<32)|U(b);}
U mix(U x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
U roll(){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return rng;}
int at(int a,int b){auto i=ix.find(ky(a,b));return i==ix.end()?-1:i->second;}
template<class T> void get(ifstream&f,vector<T>&v,int m){v.resize(m);if(!f.read((char*)v.data(),ll(m)*sizeof(T)))throw runtime_error("truncated");}
vector<int> order(const vector<char>&s){
 vector<Pair> A(n,{-1,-1});auto set=[&](int a,int b){auto&r=A[a];if(r[0]<0)r[0]=b;else{assert(r[1]<0&&r[0]!=b);r[1]=b;}};
 for(auto [a,b]:F){set(a,b);set(b,a);}
 for(int j=0;j<int(E.size());j++)if(s[j]){auto z=E[j];set(z.a,z.b);set(z.b,z.a);}
 vector<int> out;out.reserve(n);vector<char> seen(n);
 int z=0,pr=-1;while(!seen[z]){seen[z]=1;out.push_back(z);auto [a,b]=A[z];assert(a>=0&&b>=0);int c=(a!=pr?a:b);pr=z;z=c;}
 assert(z==0&&out.size()==size_t(n));return out;
}
struct Move {int k=0,d=INT_MAX,spread=0;array<int,8>a{},r{};U sig=0;};
struct S{vector<char> f;ll score;int novelty;U id;};
int main(int argc,char**argv){
 if(argc!=6)return 2;
 int lane=atoi(argv[2]),duration=atoi(argv[3]),arm=atoi(argv[4]);string out=argv[5];
 ifstream file(argv[1],ios::binary);array<ll,5>header;if(!file.read((char*)header.data(),40))return 3;
 n=header[0];ll base=header[4];get(file,F,header[1]);get(file,E,header[2]);get(file,C,header[3]);
 adjg.resize(n);ix.reserve(E.size()*2);
 for(int j=0;j<int(E.size());j++){auto z=E[j];assert(z.a>=0&&z.a<z.b&&z.b<n&&z.w>=0);assert(ix.emplace(ky(z.a,z.b),j).second);if(z.t)tag.push_back(j);adjg[z.a].push_back(z.b);adjg[z.b].push_back(z.a);}
 assert(!tag.empty());for(auto z:F)assert(!ix.count(ky(z[0],z[1])));
 rng=31796098623ULL+79261ULL*(1+lane)+78779413ULL*arm;
 vector<char> flags(E.size());U ss=0;ll startsum=0;for(int j:C){flags[j]=1;ss^=mix(j+1);startsum+=E[j].w;}assert(startsum==base);
 S best{flags,base,0,ss},cur=best;vector<S>pool={best};unordered_set<U>tabu,known={ss};
 auto now=[](){return chrono::steady_clock::now();};auto until=now()+chrono::seconds(duration);
 ll iter=0,accept=0,up=0,large=0,restarts=0;ll tried[9]={},solved[9]={};int peak=0;vector<int> R,point(n),slot(n);
 auto save=[&](){
  ofstream f(out+".tmp");f<<"{\"arm\":"<<arm<<",\"lane\":"<<lane<<",\"best\":"<<best.score-base<<",\"score\":"<<cur.score-base<<",\"iterations\":"<<iter<<",\"accepted\":"<<accept<<",\"uphill\":"<<up<<",\"large\":"<<large<<",\"peak\":"<<peak<<",\"restarts\":"<<restarts<<",\"solved\":[";
  for(int j=0;j<9;j++){if(j)f<<",";f<<solved[j];}
  f<<"],\"tried\":[";for(int j=0;j<9;j++){if(j)f<<",";f<<tried[j];}f<<"],\"selected\":[";
  bool first=true;for(int j=0;j<int(best.f.size());j++)if(best.f[j]){if(!first)f<<",";first=false;f<<j;}
  f<<"]}\n";f.close();assert(!rename((out+".tmp").c_str(),out.c_str()));
 };
 save();
 for(;now()<until;iter++){
  int phase=(iter/32)%9;
  int lim=lane==1?21:125;
  if(phase>=6)lim=phase==6?lim/2:phase==7?lim/4:0;
  if(iter%288==0||cur.score>best.score+lim){cur=pool[iter%576==0?0:roll()%pool.size()];if(cur.score>best.score+lim)cur=best;restarts++;if(iter%1152==0)tabu.clear();}
  R=order(cur.f);for(int j=0;j<n;j++){point[R[j]]=j;slot[j]=at(R[j],R[(j+1)%n]);}
  Move win;int coef=phase<6?(lane==1?9:4):16, ntry=lane==1?220:280;
  int kick=phase<6?int((iter+arm)%3):0;
  if(lane==3&&phase<5){kick=1+int(iter%3);}
  ll bestKey=LLONG_MAX;
  for(int trial=0;trial<ntry;trial++){
   int dec=roll()%100;int k=dec<15?2:dec<43?3:dec<63?4:dec<80?5:dec<92?6:dec<98?7:8;
   if(lane==3&&trial%6==0)k=7+int(roll()%2);
   if(iter%3==0&&trial<5)k=7+int(roll()%2);
   int pos[8],rm[8],a0[8],b0[8];
   auto q=E[trial%3?tag[roll()%tag.size()]:roll()%E.size()];
   pos[0]=(point[q.a]+n-int(roll()%2))%n;pos[1]=(point[q.b]+n-int(roll()%2))%n;
   auto nonadj=[&](int a,int b){int d=abs(a-b);return 1<d&&d<n-1;};
   if(slot[pos[0]]<0||slot[pos[1]]<0||!nonadj(pos[0],pos[1]))continue;
   bool good=true;
   for(int j=2;j<k;j++){
    bool got=false;
    for(int t=0;t<15;t++){
     int g=(t%3==0)?j-1:int(roll()%j);
     int p=R[(pos[g]+int(roll()%2))%n];if(adjg[p].empty())continue;
     int v=adjg[p][roll()%adjg[p].size()];int h=(point[v]+n-int(roll()%2))%n;
     bool ok=slot[h]>=0;for(int c=0;c<j;c++)ok=ok&&nonadj(h,pos[c]);
     if(ok){pos[j]=h;got=true;break;}
    }
    if(!got){good=false;break;}
   }
   if(!good)continue;
   sort(pos,pos+k);int cost0=0,oldNovel=0;
   for(int i=0;i<k;i++){rm[i]=slot[pos[i]];a0[i]=R[pos[i]];b0[i]=R[(pos[i]+1)%n];cost0+=E[rm[i]].w;oldNovel+=!flags[rm[i]];}
   // The final arc choices form one connected path through all fragments;
   // the unchanged wraparound fragment then closes exactly one cycle.
   constexpr int INF=1000000000;
   int inside=k-1,n0=2*inside,p[16],e[16][16],ww[16][16];
   for(int j=0;j<inside;j++){p[2*j]=b0[j];p[2*j+1]=a0[j+1];}
   p[14]=a0[0];p[15]=b0[k-1];
   auto grade=[&](int h)->int{return coef*E[h].w+int(flags[h])*(1+kick)-int(E[h].t)*kick;};
   int outok=0,inok=0,internal=0;
   for(int i=0;i<16;i++)if(i<n0||i>=14)for(int j=0;j<16;j++)if(j<n0||j>=14){
    int h=(i==j||i/2==j/2)?-1:at(p[i],p[j]);if(h>=0&&cur.f[h])h=-1;e[i][j]=h;ww[i][j]=h<0?INF:grade(h);
    if(h>=0){outok+=(i==14&&j<n0);inok+=(i<n0&&j==15);internal+=(i<n0&&j<n0);}
   }
   tried[k]++;
   if(!outok||!inok||internal<2*(inside-1))continue;
   int dp[128][14],back[128][14];const int limit=1<<inside;
   for(int b=0;b<limit;b++)fill(dp[b],dp[b]+n0,INF);
   for(int j=0;j<n0;j++){dp[1<<(j/2)][j]=ww[14][j];back[1<<(j/2)][j]=-1;}
   for(int mask=1;mask<limit-1;mask++)for(int j=0;j<n0;j++){
    int q0=dp[mask][j];if(q0>=INF)continue;
    int k0=mask^(limit-1);
    while(k0){
     int bit=__builtin_ctz(k0);k0&=k0-1;
     for(int s:{bit*2,bit*2+1})if(ww[j^1][s]<INF){
      int v0=q0+ww[j^1][s],newmask=mask|(1<<bit);
      if(v0<dp[newmask][s]){dp[newmask][s]=v0;back[newmask][s]=j;}
     }
    }
   }
   int q0=INF,to=-1,mask=limit-1;
   for(int j=0;j<n0;j++)if(dp[mask][j]<INF&&ww[j^1][15]<INF&&dp[mask][j]+ww[j^1][15]<q0){q0=dp[mask][j]+ww[j^1][15];to=j;}
   if(to<0)continue;
   solved[k]++;Move d;d.k=k;d.a[k-1]=e[to^1][15];int j=to;
   for(int i=k-2;i>=0;i--){
    int g=back[mask][j];mask^=1<<(j/2);d.a[i]=(g<0?e[14][j]:e[g^1][j]);j=g;
   }
   d.d=-cost0;d.spread=-oldNovel;d.sig=cur.id;
   for(int i=0;i<k;i++){d.r[i]=rm[i];d.d+=E[d.a[i]].w;d.spread+=!flags[d.a[i]];d.sig^=mix(d.a[i]+1)^mix(d.r[i]+1);}
   if(cur.score+d.d>best.score+lim||(tabu.count(d.sig)&&d.d>=0))continue;
   ll key=coef*ll(d.d)-ll(d.spread)*(1+kick);
   if(phase<6&&lane==3&&d.d<=24&&d.spread>=2)key-=int(roll()%15);
   if(key<bestKey){bestKey=key;win=d;}
  }
  if(!win.k){if(iter%7==0){cur=(iter%14==0?best:pool[roll()%pool.size()]);restarts++;}continue;}
  if(win.d>0&&phase>=6&&phase<8&&roll()%4)continue;
  for(int j=0;j<win.k;j++)cur.f[win.r[j]]=0;
  for(int j=0;j<win.k;j++){assert(!cur.f[win.a[j]]);cur.f[win.a[j]]=1;}
  cur.score+=win.d;cur.novelty+=win.spread;assert(cur.novelty>=0);cur.id=win.sig;tabu.insert(cur.id);accept++;up+=win.d>0;large+=win.k>=6;peak=max(peak,int(cur.score-base));
  if(cur.score<best.score||(cur.score==best.score&&cur.novelty>best.novelty)){
   order(cur.f);best=cur;pool[0]=best;save();
  }
  if(cur.score<=best.score+lim&&cur.novelty>=16&&known.insert(cur.id).second){
   if(pool.size()<10)pool.push_back(cur);else pool[1+roll()%(pool.size()-1)]=cur;
  }
  if(iter%12==0)save();
 }
 assert(order(best.f).size()==size_t(n));save();return 0;
}
