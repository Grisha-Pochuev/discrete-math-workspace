#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <string>
#include <vector>
using namespace std;
using ll=long long;
constexpr ll INF=numeric_limits<ll>::max()/4;
struct DP {
 int h, m; vector<ll> d; vector<signed char> p;
 DP(const vector<vector<int>>&w,int begin):h(1<<(static_cast<int>(w.size())-6)),m(w.size()-6),d(h*m,INF),p(h*m,-1){
  for(int j=0;j<m;j++)d[(1<<j)*m+j]=w[begin][j+6];
  for(int s=1;s<h;s++)for(int x=s;x;x&=x-1){
   int j=__builtin_ctz(x), a=s^(1<<j), idx=s*m+j;
   for(int y=a;y;y&=y-1){int k=__builtin_ctz(y);ll v=d[a*m+k]+w[k+6][j+6];if(v<d[idx]){d[idx]=v;p[idx]=k;}}
  }
 }
 vector<pair<ll,int>> end(const vector<vector<int>>&w,int start,int finish)const{
  vector<pair<ll,int>> e(h,{INF,-1});e[0]={w[start][finish],-1};
  for(int s=1;s<h;s++)for(int x=s;x;x&=x-1){int j=__builtin_ctz(x);ll z=d[s*m+j]+w[j+6][finish];if(z<e[s].first)e[s]={z,j};}
  return e;
 }
 vector<int> path(int s,int last,int a,int z)const{
  vector<int> r={z};
  for(;s;){if(last<0)return {};r.push_back(last+6);int k=p[s*m+last];s^=1<<last;last=k;}
  r.push_back(a); reverse(r.begin(),r.end());return r;
 }
};
using Pattern=array<pair<int,int>,3>;
void generate(int mask,Pattern& p,int ix,vector<Pattern>& out){
 if(ix==3){
  int mate[6];for(auto [a,b]:p){mate[a]=b;mate[b]=a;}
  int ex[]={5,2,1,4,3,0};
  int at=0;for(int z=0;z<3;z++){at=ex[mate[at]];if(!at){if(z==2)out.push_back(p);return;}}
  return;
 }
 int a=__builtin_ctz(mask);int rem=mask^(1<<a);
 for(int bits=rem;bits;bits&=bits-1){int b=__builtin_ctz(bits);p[ix]={a,b};generate(rem^(1<<b),p,ix+1,out);}
}
int main(int argc,char**argv){
 if(argc!=4)return 2;
 ifstream f(argv[1]);int count=0,n=0;
 if(!(f>>count>>n)||count<1||n!=18)return 3;
 vector<Pattern> P;Pattern pt;generate(63,pt,0,P);if(P.size()!=8)return 9;
 const int F=(1<<12)-1;vector<string> out;
 for(int i=0;i<count;i++){
  ll base;if(!(f>>base))return 4;
  vector<vector<int>> w(n,vector<int>(n));for(auto &r:w)for(auto &v:r)if(!(f>>v)||v<0)return 5;
  ll c=0;for(int k=0;k<3;k++){int u=6+4*k;c+=w[2*k][u]+w[u][u+1]+w[u+1][u+2]+w[u+2][u+3]+w[u+3][2*k+1];}if(c!=base)return 8;
  vector<DP> d; for(int a=0;a<5;a++)d.emplace_back(w,a);
  vector<vector<pair<ll,int>>> ew(36);
  for(int a=0;a<5;a++)for(int b=a+1;b<6;b++)ew[6*a+b]=d[a].end(w,a,b);
  vector<ll> costs; ll best=INF;array<int,3> maskBest={0,0,F};Pattern winner;
  for(auto pp:P){
   ll local=INF;array<int,3> chosen={0,0,F};int a=6*pp[0].first+pp[0].second,b=6*pp[1].first+pp[1].second,c=6*pp[2].first+pp[2].second;
   for(int s=0;s<=F;s++){int r=F^s; for(int t=r;;t=(t-1)&r){int u=r^t;
    ll v=ew[a][s].first+ew[b][t].first+ew[c][u].first;if(v<local){local=v;chosen={s,t,u};}if(t==0)break;
   }}
   costs.push_back(local);if(local<best){best=local;maskBest=chosen;winner=pp;}
  }
  if(best>base)return 7;
  string row="{\"case\":"+to_string(i)+",\"base\":"+to_string(base)+",\"best\":"+to_string(best)+",\"costs\":[";
  for(size_t a=0;a<costs.size();a++){if(a)row+=",";row+=to_string(costs[a]);}row+="],\"paths\":[";
  for(int k=0;k<3;k++){auto [a,b]=winner[k];int s=maskBest[k];auto v=d[a].path(s,ew[6*a+b][s].second,a,b);if(v.size()<2)return 6;
   if(k){row+=",";}row+="[";for(size_t j=0;j<v.size();j++){if(j)row+=",";row+=to_string(v[j]);}row+="]";
  }
  out.push_back(row+"]}");
 }
 int extra;if(f>>extra)return 9;
 ofstream o("summary.json");o<<"{\"part\":"<<argv[2]<<",\"sha256\":\""<<argv[3]<<"\",\"count\":"<<count<<",\"rows\":[";
 for(int i=0;i<count;i++){if(i)o<<",";o<<out[i];}o<<"]}\n";return !o;
}
