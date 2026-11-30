#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
using namespace std;
int main(int argc,char**argv){
 if(argc!=4)return 2;
 ifstream f(argv[1]); int count=0,n=0;
 if(!(f>>count>>n)||count<1||n<4||n>20)return 3;
 vector<string> rows;
 const int m=n-2,maxmask=1<<m,full=maxmask-1;
 const long long INF=numeric_limits<long long>::max()/4;
 for(int i=0;i<count;i++){
   long long lb,base;
   if(!(f>>lb>>base))return 4;
   vector<vector<int>> w(n,vector<int>(n));
   for(auto &a:w)for(auto &v:a)if(!(f>>v)||v<0)return 5;
   long long check=0;for(int j=0;j+1<n;j++)check+=w[j][j+1];
   if(check!=base||lb>base)return 6;
   vector<long long> dp(static_cast<size_t>(maxmask)*m,INF);
   vector<signed char> p(dp.size(),-1);
   for(int j=0;j<m;j++)dp[(1<<j)*m+j]=w[0][j+1];
   for(int mask=1;mask<maxmask;mask++)for(int bits=mask;bits;bits&=bits-1){
     const int j=__builtin_ctz(bits),old=mask^(1<<j);
     if(!old)continue;
     auto &best=dp[mask*m+j];
     for(int t=old;t;t&=t-1){int k=__builtin_ctz(t);long long x=dp[old*m+k]+w[k+1][j+1];
       if(x<best){best=x;p[mask*m+j]=static_cast<signed char>(k);}
     }
   }
   long long best=INF;
   int last=-1;
   for(int j=0;j<m;j++)if(auto v=dp[full*m+j]+w[j+1][n-1];v<best){best=v;last=j;}
   if(best<lb||best>base||last<0)return 7;
   vector<int> path{n-1};int mask=full;
   while(mask){if(last<0)return 8;path.push_back(last+1);int k=p[mask*m+last];mask^=1<<last;last=k;}
   path.push_back(0);reverse(path.begin(),path.end());
   string row="{\"case\":"+to_string(i)+",\"lower\":"+to_string(lb)+",\"base\":"+to_string(base)+",\"best\":"+to_string(best)+",\"path\":[";
   for(int j=0;j<n;j++){if(j)row+=",";row+=to_string(path[j]);}row+="]}";
   rows.push_back(row);
 }
 int extra;if(f>>extra)return 9;
 ofstream o("summary.json");o<<"{\"part\":"<<argv[2]<<",\"sha256\":\""<<argv[3]<<"\",\"count\":"<<count<<",\"rows\":[";
 for(int i=0;i<count;i++){if(i)o<<",";o<<rows[i];}o<<"]}\n";return !o;
}
