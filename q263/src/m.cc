#include <bits/stdc++.h>
using namespace std;
using I=int64_t; using L=__int128_t;
int N;
template<class T> vector<T> op(string f){ifstream s(f,ios::binary|ios::ate);assert(s&&s.tellg()%sizeof(T)==0);vector<T>r(s.tellg()/sizeof(T));s.seekg(0);s.read((char*)r.data(),r.size()*sizeof(T));assert(s);return r;}
I key(int a,int b){if(a>b)swap(a,b);return I(a)*N+b;}
struct Arc{int to,w;I id;};
struct S{int end,d;vector<int> c;vector<I> a;};
int main(int ac,char**av){
 assert(ac==7||ac==8);int arm=stoi(av[1]),seed=stoi(av[2]),trials=stoi(av[3]); int lim=getenv("CHAIN_DEPTH")?atoi(getenv("CHAIN_DEPTH")):84; int seconds=getenv("CHAIN_SECONDS")?atoi(getenv("CHAIN_SECONDS")):25; assert(1<=lim&&lim<=192&&seconds>=1); string out=av[4];
 int shard=getenv("LANE_SHARD")?atoi(getenv("LANE_SHARD")):0;
 int shards=getenv("LANE_SHARDS")?atoi(getenv("LANE_SHARDS")):1;
 int gain=getenv("LANE_GAIN")?atoi(getenv("LANE_GAIN")):1;
 int bw=getenv("LANE_WIDTH")?atoi(getenv("LANE_WIDTH")):8;
 assert(0<=shard&&shard<shards&&shards<=20&&gain>=1&&gain<=3&&bw>=4&&bw<=32);
 mt19937 gen(seed);
 ifstream f(av[5],ios::binary);
 auto read=[&](auto &v,size_t n){v.resize(n);if(n)f.read((char*)v.data(),n*sizeof(v[0]));assert(f);};
 vector<int> h;read(h,6);vector<I> ref;read(ref,1);
 N=h[1];const int nf=h[2],ne=h[3],ns=h[4],nc=h[5],slot=stoi(av[6]);
 assert(h[0]==0x2432&&N>4&&N<=1000000&&nf>=0&&nc>=1&&nf+nc==N&&ne>=nc&&ne<=4000000&&ns>=1&&ns<=16&&slot>=0&&slot<ns);
 vector<array<int,2>> ff;vector<int> u,v,C;vector<uint8_t>edgeTag;read(ff,nf);read(u,ne);read(v,ne);read(C,ne);read(edgeTag,ne);
 vector<vector<int>> bank(ns);for(auto& x:bank)read(x,nc);assert(f.peek()==EOF);
 const bool frozenRestore=getenv("NO_RESTORE")&&atoi(getenv("NO_RESTORE"))==1;
 vector<char> rootPool(ne),locked(ne);
 for(int x=0;x<ne;x++)rootPool[x]=edgeTag[x]==1;
 if(frozenRestore){
    assert(slot==2);
    for(int x:bank[0])if(!binary_search(bank[slot].begin(),bank[slot].end(),x))locked[x]=1;
    assert(count(locked.begin(),locked.end(),1)==20);
 }
 vector<I>E,F;E.reserve(ne);F.reserve(nf);
 for(int j=0;j<ne;j++){assert(0<=u[j]&&u[j]<v[j]&&v[j]<N&&C[j]>=0&&edgeTag[j]<3);E.push_back(key(u[j],v[j]));}
 assert(is_sorted(E.begin(),E.end())&&adjacent_find(E.begin(),E.end())==E.end());
 for(auto [a,b]:ff){assert(0<=a&&a<N&&0<=b&&b<N&&a!=b);F.push_back(key(a,b));}
 auto route=[&](const vector<int>& x,I offset){
   assert(is_sorted(x.begin(),x.end())&&adjacent_find(x.begin(),x.end())==x.end());
   vector<array<int,2>> A(N,{-1,-1});I sc=0;
   auto link=[&](int a,int b){assert(A[a][1]<0&&A[b][1]<0&&A[a][0]!=b&&A[b][0]!=a);
     (A[a][0]<0?A[a][0]:A[a][1])=b;(A[b][0]<0?A[b][0]:A[b][1])=a;};
   for(int j:x){assert(0<=j&&j<ne);sc+=C[j];link(u[j],v[j]);}
   assert(sc==ref[0]+offset);
   for(auto [a,b]:ff)link(a,b);
   vector<char> seen(N);vector<int> t;int a=0,old=A[0][0];
   for(int i=0;i<N;i++){assert(0<=a&&a<N&&!seen[a]);seen[a]=1;t.push_back(a);auto [v,w]=A[a];assert(v>=0&&w>=0&&(v==old||w==old));int b=v==old?w:v;old=a;a=b;}
   assert(a==0);return t;
 };
 const int offset=slot==2?5:0;
 auto T=route(bank[slot],offset);auto base=route(bank[0],0);
 assert(T.size()==size_t(N)&&E.size()==C.size());sort(F.begin(),F.end());assert(adjacent_find(F.begin(),F.end())==F.end());
 vector<int>P(N,-1),W(N,-1),active;vector<char> rootOK(N);vector<array<int,2>>B(N,{-1,-1});
 for(int j=0;j<N;j++){assert(0<=T[j]&&T[j]<N&&P[T[j]]<0);P[T[j]]=j;}
 auto baseEdge=[&](int a,int b){int i=abs(P[a]-P[b]);return i==1||i==N-1;};
 for(I e:F)assert(0<=e/N&&e/N<e%N&&e%N<N&&baseEdge(e/N,e%N));
 for(size_t s=0;s<E.size();s++){I e=E[s];int a=e/N,b=e%N;assert(0<=a&&a<b&&b<N&&C[s]>=0);
  if(!baseEdge(a,b)||binary_search(F.begin(),F.end(),e))continue;
  int i=P[a],j=P[b];if((j+1)%N==i){swap(i,j);swap(a,b);}
  assert((i+1)%N==j&&W[i]<0);W[i]=C[s];rootOK[i]=rootPool[s];B[a][1]=B[b][0]=i;active.push_back(i);
 }
 assert(active.size()+F.size()==size_t(N));
 vector<vector<Arc>> G(N),GG(N);
 size_t moves=0,guides=0;
 for(size_t s=0;s<E.size();s++){
  I e=E[s];int a=e/N,b=e%N;
  if((B[a][0]<0&&B[a][1]<0)||(B[b][0]<0&&B[b][1]<0)||baseEdge(a,b))continue;
  if(!locked[s]&&(edgeTag[s]!=2||(arm&32768))){G[a].push_back({b,C[s],e});G[b].push_back({a,C[s],e});++moves;}
  if(edgeTag[s]!=2||(arm&65536)){GG[a].push_back({b,C[s],e});GG[b].push_back({a,C[s],e});++guides;}
 }
 cerr<<"edge_spaces "<<moves<<" "<<guides<<"\n";
  vector<I> reference, current;
 assert(base.size()==size_t(N));
 for(int i=0;i<N;i++){reference.push_back(key(base[i],base[(i+1)%N]));current.push_back(key(T[i],T[(i+1)%N]));}
 sort(reference.begin(),reference.end());sort(current.begin(),current.end());
 vector<I> change;set_symmetric_difference(reference.begin(),reference.end(),current.begin(),current.end(),back_inserter(change));
 vector<char> marked(N),hot(N);
 for(I e:change){int a=e/N,b=e%N;marked[a]=marked[b]=hot[a]=hot[b]=1;}
 for(int v=0;v<N;v++)if(marked[v]){for(auto e:G[v])hot[e.to]=1;}
 vector<char> portal(N);
 for(int i=0;i<ne;i++)if(edgeTag[i]==2&&!baseEdge(u[i],v[i])){
  portal[u[i]]=portal[v[i]]=1;
 }
 cerr<<"portals "<<count(portal.begin(),portal.end(),1)<<"\n";
 vector<pair<int,bool>> anchors;
 vector<int> ordering(ne,-1);
 int quotaMissing=0;
 for(int j=0;j<ne;j++)if(rootPool[j]){
  assert(!binary_search(F.begin(),F.end(),E[j]));
  int a=P[u[j]],b=P[v[j]],i=-(j+1);
  if((a+1)%N==b)i=a;else if((b+1)%N==a)i=b;
  else ++quotaMissing;
  ordering[j]=anchors.size();
  anchors.emplace_back(i,false);anchors.emplace_back(i,true);
 }
 assert(anchors.size()==60000 && quotaMissing<=1024);
 auto phys=[&](int i){ return i<0? E[-i-1] : key(T[i],T[(i+1)%N]); };
 trials=min(trials,int((anchors.size()+shards-1-shard)/shards));shuffle(anchors.begin(),anchors.end(),gen);
 uint64_t fp=14695981039346656037ull;
 for(int k=0;k<256;k++){auto [p,r]=anchors[shard+k*shards];fp=(fp+2*phys(p)+r)*1099511628211ull;}
 cerr<<"root_fingerprint "<<fp<<"\n";
 cerr<<"anchor_pool "<<anchors.size()<<" preserved "<<30000-quotaMissing<<"\n";
 int skipped=0;
 vector<I> pi(N);
 int mul=getenv("POT_MUL")?atoi(getenv("POT_MUL")):0;
 assert(0<=mul&&mul<=4);
 if(ac==8){ifstream pf(av[7]);for(I &p:pi){pf>>p;assert(pf);}I vv;assert(!(pf>>vv));}
 cerr<<"potential "<<mul<<"\n";
 vector<int> minStep(N,100000000);
 for(int v=0;v<N;v++)for(auto e:GG[v])for(int j:B[e.to])if(j>=0){
  int w=e.w-W[j];minStep[v]=min(minStep[v],w);
 }
 auto ringCount=[&](const S&s,int cut,I add){
  array<int,193> c,uf;
  int m=s.c.size();
  copy(s.c.begin(),s.c.end(),c.begin());
  if(cut>=0)c[m++]=cut;
  sort(c.begin(),c.begin()+m);
  iota(uf.begin(),uf.begin()+m,0);
  auto find=[&](int a){while(a!=uf[a])a=uf[a];return a;};
  auto at=[&](int a){return (lower_bound(c.begin(),c.begin()+m,P[a])-c.begin()+m-1)%m;};
  int rings=0;
  auto unite=[&](I e){int a=find(at(e/N)),b=find(at(e%N));if(a!=b)uf[a]=b;else ++rings;};
  for(I e:s.a)unite(e);unite(add);return rings;
 };
 auto conn=[&](const S&s,I close){return ringCount(s,-1,close)==1;};
 I topologyChecks=0,topologyRings=0;
 array<I,193> reached={},closed={},connected={},joined={};I reverseTries=0,jointChecks=0,jointPass=0;I checks=0,expanded=0,sel=0;
 int best=INT_MAX, longest=0,bestlen=0,deepBest=INT_MAX,deepLen=0,bestFrom=0,deepFrom=0;vector<int>bc,dc;vector<I>ba,da;
 const bool paired=getenv("LANE_PAIR")&&atoi(getenv("LANE_PAIR"))==1;
 struct Rec{int score; vector<int> cuts;vector<I> links;vector<int> ends;};
 vector<Rec> posParts,negParts,perRoot;
 vector<int> pairCuts;vector<I> pairAdds;
 I pairOptions=0,pairDisjoint=0,pairWhole=0,pairGood=0,partAccept=0;
 int pairBest=INT_MAX,partMin=INT_MAX,partMax=INT_MIN;
 auto has=[](const auto&a,auto x){return find(a.begin(),a.end(),x)!=a.end();};
 auto deadline=chrono::steady_clock::now()+chrono::seconds(seconds);
 int tested=0;vector<int> stamp(N,-1),price(N);int width=bw; vector<int> tag(N,-1),value(N),curTag(N,-1),curCost(N);I relaxations=0,caps=0; int epoch=0;
 map<pair<vector<I>,vector<I>>,I> unique20;
 auto record=[&](const S&s,I e,I c){
  if(s.c.size()<20)return;
  pair<vector<I>,vector<I>> p;
  for(int r:s.c)p.first.push_back(key(T[r],T[(r+1)%N]));
  p.second=s.a;p.second.push_back(e);
  sort(p.first.begin(),p.first.end());sort(p.second.begin(),p.second.end());
  auto a=unique20.emplace(move(p),c);assert(a.first->second==c);
 };
 const I checkCap=getenv("LANE_CHECKS")?stoll(getenv("LANE_CHECKS")):numeric_limits<I>::max();
 for(;tested<trials && checks<checkCap && chrono::steady_clock::now()<deadline;tested++){
  auto [j,rev]=anchors[shard+tested*shards];if(j<0){++skipped;continue;}int a=T[j],b=T[(j+1)%N];if(a>b)swap(a,b);if(rev)swap(a,b);
  for(auto e:G[a]){stamp[e.to]=tested;price[e.to]=e.w;}

  vector<int> front;
  if(arm&16){
   for(auto e:GG[a]){tag[e.to]=tested;value[e.to]=e.w;front.push_back(e.to);}
   for(int step=1;step<=2;step++){
    ++epoch; vector<int> next;
    // Freeze predecessor values at each layer so a relaxation never propagates twice.
    vector<pair<int,int>> incoming;for(int u:front)incoming.emplace_back(u,step==1?value[u]:curCost[u]);
    sort(incoming.begin(),incoming.end(),[](auto u,auto v){return tie(u.second,u.first)<tie(v.second,v.first);});
    int ops=0;
    for(auto [w,c]:incoming){
     for(int r:B[w]){
      if(r<0)continue;
      int u=T[r]==w?T[(r+1)%N]:T[r];
      for(auto e:GG[u]){
       if(++ops>60000)break;
       int z=e.to, d=e.w-W[r]+c;
       if(curTag[z]!=epoch){curTag[z]=epoch;curCost[z]=d;next.push_back(z);}
       else curCost[z]=min(curCost[z],d);
      }
      if(ops>60000)break;
     }
     if(ops>60000)break;
    }
    relaxations+=min(ops,60000);
    caps+=(ops>60000);
    for(int u:next){if(tag[u]!=tested){tag[u]=tested;value[u]=curCost[u];}else value[u]=min(value[u],curCost[u]);}
    front=move(next);
   }
  }
  unordered_map<int,vector<S>> reverseBank;
  if(arm&128){
   vector<S> back{{a,-W[j],{j},{}}};
   for(int depth=1;depth<=8&&!back.empty();depth++){
    if(depth==2||depth==4||depth==8)for(const auto&t:back)reverseBank[t.end].push_back(t);
    if(depth==8)break;
    vector<S> cand;
    for(const S&t:back)for(auto e:G[t.end]){
     if(has(t.a,e.id))continue;
     for(int r:B[e.to]){
      if(r<0||has(t.c,r))continue;
      int d=t.d+e.w-W[r],w=T[r]==e.to?T[(r+1)%N]:T[r];
      ++reverseTries;if(d>80)continue;
      S u=t;u.end=w;u.d=d;u.c.push_back(r);u.a.push_back(e.id);cand.push_back(move(u));
     }
    }
    auto rank=[&](const S&c){return c.d+min(400,minStep[c.end])/4;};
    sort(cand.begin(),cand.end(),[&](const S&x,const S&y){return tuple(rank(x),x.d,x.end,x.c)<tuple(rank(y),y.d,y.end,y.c);});
    back.clear();unordered_set<int>endSector;
    for(auto &c:cand)if(endSector.insert(P[c.end]/128).second){
      back.push_back(move(c));if(back.size()==4)break;
    }
   }
  }
  perRoot.clear();
  vector<S> q{{b,-W[j],{j},{}}};
  for(int k=1;k<=lim&&!q.empty();k++){
   reached[k]+=q.size();longest=max(longest,k);
   vector<tuple<int,int,int,Arc,int>> pool;
   for(int z=0;z<(int)q.size();z++){
    const S&s=q[z];int v=s.end;

    if(paired&&k>=2&&k<=24&&a!=v&&stamp[v]==tested&&!has(s.a,key(a,v))){
     int cd=s.d+price[v];
     if(-120<=cd&&cd<=80){
      Rec w{cd,s.c,s.a,{}};w.links.push_back(key(a,v));
      sort(w.cuts.begin(),w.cuts.end());sort(w.links.begin(),w.links.end());
      bool adj=false;
      for(int z=0;z<k;z++){
       if((w.cuts[z]+1)%N==w.cuts[(z+1)%k])adj=true;
       w.ends.push_back(T[w.cuts[z]]);w.ends.push_back(T[(w.cuts[z]+1)%N]);
      }
      if(!adj){
       sort(w.ends.begin(),w.ends.end());
       auto rk=[](const Rec&t){return tuple(t.score,t.cuts.size(),t.cuts);};
       auto found=find_if(perRoot.begin(),perRoot.end(),[&](const Rec&d){return (d.score<0)==(cd<0)&&d.cuts.size()/4==w.cuts.size()/4;});
       if(found==perRoot.end())perRoot.push_back(move(w));
       else if(rk(w)<rk(*found))*found=move(w);
      }
     }
    }
    if(k>=4&&a!=v&&stamp[v]==tested&&!has(s.a,key(a,v))){
     ++closed[k];int delta=s.d+price[v];
     if(delta<=max(80,best==INT_MAX?80:best+20)&&conn(s,key(a,v))){
      connected[k]++; record(s,key(a,v),delta); if(k>=20&&delta<deepBest){deepBest=delta;deepLen=k;deepFrom=1;dc=s.c;da=s.a;da.push_back(key(a,v));}
      if(delta<best){best=delta;bestlen=k;bestFrom=1;bc=s.c;ba=s.a;ba.push_back(key(a,v));}
     }
    }
    if((arm&128)&&k>=3&&k<lim&&!reverseBank.empty()){
     for(auto e:G[v]){
      auto found=reverseBank.find(e.to);
      if(found==reverseBank.end()||has(s.a,e.id))continue;
      for(const S& t:found->second){
       ++jointChecks;
       int delta=s.d+t.d+W[j]+e.w,k2=k+int(t.c.size())-1;
       if(delta>80||k2>lim||k2<4||has(t.a,e.id))continue;
       if(any_of(t.c.begin()+1,t.c.end(),[&](int c){return has(s.c,c);})||
          any_of(t.a.begin(),t.a.end(),[&](I x){return has(s.a,x);}))continue;
       S u=s;u.c.insert(u.c.end(),t.c.begin()+1,t.c.end());u.a.insert(u.a.end(),t.a.begin(),t.a.end());
       if(conn(u,e.id)){
        ++jointPass;++joined[k2];++connected[k2];record(u,e.id,delta);
        if(k2>=20&&delta<deepBest){deepBest=delta;deepLen=k2;deepFrom=2;dc=u.c;da=u.a;da.push_back(e.id);}
        if(delta<best){best=delta;bestlen=k2;bestFrom=2;bc=u.c;ba=u.a;ba.push_back(e.id);}
       }
      }
     }
    }
    if(k==lim)continue;
    int checked=0;
    for(auto e:G[v]){
     if((++checked&1023)==0&&chrono::steady_clock::now()>deadline)break;
     if(has(s.a,e.id))continue;
     for(int r:B[e.to]){
      if(r<0||has(s.c,r))continue;
      ++checks;
      int d=s.d+e.w-W[r], last=s.c.back();
      if(!(arm&1) && 2*e.w-W[last]-W[r]>8)continue;
      if(d>80)continue;
      int w=T[r]==e.to?T[(r+1)%N]:T[r];
      int bonus=(arm&2?min(0,minStep[w]):0);
      pool.emplace_back(4*(d+bonus)-int(mul*pi[w]/64)+gain*(arm&4?(arm&16?(tag[w]==tested?min(400,value[w]):400):(stamp[w]==tested?min(400,price[w]):400)):0),d,z,e,r);++expanded;
     }
    }
   }
   auto cmp=[](const auto&u,const auto&v){return tie(get<0>(u),get<1>(u),get<2>(u),get<3>(u).id,get<4>(u))<tie(get<0>(v),get<1>(v),get<2>(v),get<3>(v).id,get<4>(v));};
   vector<S>next;
   if((arm&8192)&&(k==7||((arm&16384)&&(k==9||k==13)))&&k+2<=lim){
    const size_t intermediate=4*width;
    if(pool.size()>intermediate){nth_element(pool.begin(),pool.begin()+intermediate,pool.end(),cmp);pool.resize(intermediate);}
    sort(pool.begin(),pool.end(),cmp);
   }else if((arm&256)&&(!(arm&512)||k>=((arm&1024)?6:10))){
    const int base=((arm&1024)?2:4)*width;
    if(pool.size()>size_t(base)){nth_element(pool.begin(),pool.begin()+base,pool.end(),cmp);pool.resize(base);}
    if(pool.size()>size_t(width)){
     auto score=[&](auto &cand){
      auto &[rank,d,z,e,r]=cand;
      int rings=ringCount(q[z],r,e.id);++topologyChecks;topologyRings+=rings;
      rank+=48*rings;
     };
     if(arm&2048){
      sort(pool.begin(),pool.end(),cmp);
      decltype(pool) heap;
      heap.reserve(width);
      for(auto cand:pool){
       // The tuple before the nonnegative penalty is a lower bound,
       // including secondary keys used to break a tie in the first key.
       if(heap.size()==size_t(width)&&!cmp(cand,heap.front()))break;
       score(cand);
       if(heap.size()==size_t(width)){
        if(!cmp(cand,heap.front()))continue;
        pop_heap(heap.begin(),heap.end(),cmp);heap.back()=cand;
       }else heap.push_back(cand);
       push_heap(heap.begin(),heap.end(),cmp);
      }
      assert(heap.size()==size_t(width));
      pool=move(heap);
     }else{
      for(auto &cand:pool)score(cand);
      nth_element(pool.begin(),pool.begin()+width,pool.end(),cmp);pool.resize(width);
     }
    }
    sort(pool.begin(),pool.end(),cmp);
   }else if(!(arm&64)||pool.size()<=size_t(width)){
    if(pool.size()>size_t(width)){nth_element(pool.begin(),pool.begin()+width,pool.end(),cmp);pool.resize(width);}
    sort(pool.begin(),pool.end(),cmp);
   }else{
    // Keep the four lowest-ranked candidates and reserve the rest for new end sectors.
    const int base=width/2;
    nth_element(pool.begin(),pool.begin()+base,pool.end(),cmp);
    sort(pool.begin(),pool.begin()+base,cmp);
    auto sector=[&](const auto&x){auto e=get<3>(x);int r=get<4>(x);int w=T[r]==e.to?T[(r+1)%N]:T[r];return P[w]/128;};
    static vector<int> ib((N+127)/128,-1);
    vector<int> reset;
    for(int i=0;i<base;i++){int j=sector(pool[i]);if(ib[j]==-1)reset.push_back(j);ib[j]=-2;}
    vector<int> buckets;
    for(int i=base;i<int(pool.size());i++){
     auto k=sector(pool[i]);auto j=ib[k];
     if(j==-2)continue;
     if(j==-1){ib[k]=i;buckets.push_back(k);reset.push_back(k);}
     else if(cmp(pool[i],pool[j]))ib[k]=i;
    }
    vector<int> good;for(int k:buckets)good.push_back(ib[k]);
    sort(good.begin(),good.end(),[&](int i,int j){return cmp(pool[i],pool[j]);});
    auto choose=vector(pool.begin(),pool.begin()+base);
    vector<char> selected(pool.size());
    for(int k:good){if(choose.size()>=size_t(width))break;choose.push_back(pool[k]);selected[k]=1;}
    if(choose.size()<size_t(width)){
     vector<int> rest;for(int i=base;i<(int)pool.size();i++)if(!selected[i])rest.push_back(i);
     sort(rest.begin(),rest.end(),[&](int i,int j){return cmp(pool[i],pool[j]);});
     for(int k:rest){if(choose.size()>=size_t(width))break;choose.push_back(pool[k]);}
    }
    for(int j:reset)ib[j]=-1;
    pool=move(choose);
   }
   for(auto &[rank,d,z,e,r]:pool){
    S s=q[z];s.end=T[r]==e.to?T[(r+1)%N]:T[r];s.d=d;s.c.push_back(r);s.a.push_back(e.id);
    next.push_back(move(s));++sel;
   }
   q=move(next);
  }

  if(paired){
   auto meet=[](const vector<int>&a,const vector<int>&b){
    size_t i=0,j=0;while(i<a.size()&&j<b.size()){
      if(a[i]==b[j])return true;
      if(a[i]<b[j])++i;else ++j;
    }
    return false;
   };
   auto rank=[](const Rec&t){return tuple(t.score,t.cuts.size(),t.cuts);};
   auto keep=[&](Rec w){
    auto &bank=w.score<0?negParts:posParts;
    if(any_of(bank.begin(),bank.end(),[&](const Rec&x){return x.cuts==w.cuts&&x.links==w.links;}))return;
    if(bank.size()==128 && rank(w)>=rank(bank.back()))return;
    if(bank.size()==128)bank.pop_back();
    auto i=lower_bound(bank.begin(),bank.end(),w,[&](const Rec&a,const Rec&b){return rank(a)<rank(b);});
    bank.insert(i,move(w));++partAccept;
   };
   for(const auto &w:perRoot){
    partMin=min(partMin,w.score);partMax=max(partMax,w.score);
    int considered=0;
    for(auto &bank:{&negParts,&posParts})for(const Rec&z:*bank){
     if(considered>=32 || pairOptions>=1500000)break;
     int val=w.score+z.score,k=w.cuts.size()+z.cuts.size();
     if(val>80)break;
     if(k>lim)continue;
     ++pairOptions;++considered;++checks;
     if(meet(w.ends,z.ends))continue;
     ++pairDisjoint;
     S q{-1,val,w.cuts,w.links};
     q.c.insert(q.c.end(),z.cuts.begin(),z.cuts.end());
     q.a.insert(q.a.end(),z.links.begin(),z.links.end());
     I last=q.a.back();q.a.pop_back();
     if(!conn(q,last))continue;
     ++pairWhole;
     if(val<=0)++pairGood;
     if(val<pairBest){pairBest=val;pairCuts=q.c;pairAdds=q.a;pairAdds.push_back(last);}
     record(q,last,val);++connected[k];
     if(k>=20&&val<deepBest){deepBest=val;deepLen=k;deepFrom=3;dc=q.c;da=q.a;da.push_back(last);}
     if(val<best){best=val;bestlen=k;bestFrom=3;bc=q.c;ba=q.a;ba.push_back(last);}
    }
   }
   for(auto w:perRoot)keep(move(w));
  }
  if(best<-offset)break;
 }
 if(pairBest<INT_MAX){ofstream p(out+".pair",ios::binary);for(int i:pairCuts){I x=key(T[i],T[(i+1)%N]);p.write((char*)&x,8);}for(I x:pairAdds)p.write((char*)&x,8);assert(p);}
 cerr<<"pair "<<pairOptions<<' '<<pairDisjoint<<' '<<pairWhole<<' '<<pairGood<<' '<<partAccept<<' '<<pairBest<<' '<<partMin<<' '<<partMax<<"\n";
 cerr<<"skipped "<<skipped<<"\n";
 cerr<<"profile "<<lim<<' '<<bw<<' '<<gain<<' '<<shard<<' '<<shards<<' '<<slot<<"\n";
 cerr<<"orig "<<bestFrom<<' '<<deepFrom<<"\n";
 cerr<<"jh";for(int k=1;k<=lim;k++)cerr<<' '<<joined[k];cerr<<"\n";
 cerr<<"join "<<reverseTries<<' '<<jointChecks<<' '<<jointPass<<"\n";
 cerr<<"topology "<<topologyChecks<<' '<<topologyRings<<"\n";
 cerr<<"precompute "<<relaxations<<' '<<caps<<"\n";
 cout<<arm<<' '<<seed<<' '<<tested<<' '<<checks<<' '<<expanded<<' '<<sel<<' '<<longest<<' '<<best<<' '<<bestlen<<"\n";
 for(int k=1;k<=lim;k++)cout<<k<<' '<<reached[k]<<' '<<closed[k]<<' '<<connected[k]<<"\n";
 if(deepBest<INT_MAX){
   cerr<<"deep "<<deepBest<<' '<<deepLen<<"\n";
   ofstream f(out+".deep",ios::binary);for(int i:dc){I k=key(T[i],T[(i+1)%N]);f.write((char*)&k,8);}for(I k:da)f.write((char*)&k,8);assert(f);
 }
 if(best<INT_MAX){
  ofstream f(out,ios::binary);for(int i:bc){I k=key(T[i],T[(i+1)%N]);f.write((char*)&k,8);}for(I k:ba)f.write((char*)&k,8);assert(f);
 }
{
  ofstream f0(out+".unique");
  for(auto&[obj,d]:unique20){
   f0<<d<<' '<<obj.first.size();
   for(I z:obj.first)f0<<' '<<z;for(I z:obj.second)f0<<' '<<z;
   f0<<'\n';
  }
  assert(f0);
 }
}
