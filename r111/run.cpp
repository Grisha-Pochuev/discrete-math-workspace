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
 DP(const vector<vector<int>>&w,int begin):h(1<<(static_cast<int>(w.size())-4)),m(w.size()-4),d(h*m,INF),p(h*m,-1){
  for(int j=0;j<m;j++)d[(1<<j)*m+j]=w[begin][j+4];
  for(int s=1;s<h;s++)for(int x=s;x;x&=x-1){
   int j=__builtin_ctz(x), a=s^(1<<j), idx=s*m+j;
   for(int y=a;y;y&=y-1){int k=__builtin_ctz(y);ll v=d[a*m+k]+w[k+4][j+4];if(v<d[idx]){d[idx]=v;p[idx]=k;}}
  }
 }
 vector<pair<ll,int>> end(const vector<vector<int>>&w,int start,int finish)const{
  vector<pair<ll,int>> e(h,{INF,-1});e[0]={w[start][finish],-1};
  for(int s=1;s<h;s++)for(int x=s;x;x&=x-1){int j=__builtin_ctz(x);ll z=d[s*m+j]+w[j+4][finish];if(z<e[s].first)e[s]={z,j};}
  return e;
 }
 vector<int> path(int s,int last,int a,int z)const{
  vector<int> r={z};
  for(;s;){if(last<0)return {};r.push_back(last+4);int k=p[s*m+last];s^=1<<last;last=k;}
  r.push_back(a); reverse(r.begin(),r.end());return r;
 }
};
int main(int argc,char**argv){
 if(argc!=4)return 2;
 ifstream f(argv[1]);int count=0,n=0;
 if(!(f>>count>>n)||count<1||n!=20)return 3;
 vector<string> out;
 for(int i=0;i<count;i++){
  ll base;if(!(f>>base))return 4;
  vector<vector<int>> w(n,vector<int>(n));for(auto &r:w)for(auto &v:r)if(!(f>>v)||v<0)return 5;
  ll c=0;for(int i=4;i<=10;i++)c+=w[i][i+1];for(int i=12;i<=18;i++)c+=w[i][i+1];c+=w[0][4]+w[11][1]+w[2][12]+w[19][3];if(c!=base)return 8;
  DP a(w,0),b(w,3);vector<vector<int>> paths;array<ll,2> best={INF,INF};
  for(int k=0;k<2;k++){
   const int x=k==0?1:2,y=k==0?2:1,full=a.h-1;
   auto F=a.end(w,0,x),G=b.end(w,3,y);int bi=-1;
   for(int s=0;s<=full;s++){ll u=F[s].first+G[full^s].first;if(u<best[k]){best[k]=u;bi=s;}}
   if(bi<0)return 6;
   paths.push_back(a.path(bi,F[bi].second,0,x));paths.push_back(b.path(full^bi,G[full^bi].second,3,y));
  }
  if(best[0]>base)return 7;
  auto vj=[](const vector<int>&v){string s="[";for(size_t i=0;i<v.size();i++){if(i)s+=",";s+=to_string(v[i]);}return s+"]";};
  out.push_back("{\"case\":"+to_string(i)+",\"base\":"+to_string(base)+",\"best\":["+to_string(best[0])+","+to_string(best[1])+"],\"paths\":["+vj(paths[0])+","+vj(paths[1])+","+vj(paths[2])+","+vj(paths[3])+"]}");
 }
 int extra;if(f>>extra)return 9;
 ofstream o("summary.json");o<<"{\"part\":"<<argv[2]<<",\"sha256\":\""<<argv[3]<<"\",\"count\":"<<count<<",\"rows\":[";
 for(int i=0;i<count;i++){if(i)o<<",";o<<out[i];}o<<"]}\n";return !o;
}
