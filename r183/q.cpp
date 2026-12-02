#include <bits/stdc++.h>
using namespace std;
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream f(argv[1]);int k,b; if(!(f>>k>>b)||k<3||k>22)return 2;
 vector<vector<int>> D(2*k,vector<int>(2*k));
 for(auto &r:D)for(auto &u:r)if(!(f>>u)||u<0)return 2;
 const int inf=1000000000,F=(1<<k)-1,Q=2*k;
 vector<int> d(((F+1)/2)*Q,inf);vector<unsigned char> par(d.size(),255);
 auto id=[&](int m,int a){return (m>>1)*Q+a;};d[id(1,0)]=0;
 for(int m=1;m<=F;m+=2)for(int a=0;a<Q;a++){
  int x=d[id(m,a)];if(x==inf)continue;
  for(int j=1;j<k;j++)if(!(m&(1<<j)))for(int o=0;o<2;o++){
   int a2=2*j+o,m2=m|(1<<j),z=id(m2,a2),cand=x+D[a^1][a2];
   if(cand<d[z])d[z]=cand,par[z]=a;
  }
 }
 pair<int,int> best{inf,-1};
 for(int a=2;a<Q;a++) if(d[id(F,a)]!=inf)best=min(best,{d[id(F,a)]+D[a^1][0],a});
 if(best.first>b)return 3;
 vector<int> u;for(int a=best.second,m=F;a>=0;){
  u.push_back(a);int a2=par[id(m,a)];if(a2==255)a2=-1;m^=1<<(a/2);a=a2;
 }
 if((int)u.size()!=k)return 4;
 reverse(u.begin(),u.end());
 cout<<best.first-b;for(int v:u)cout<<" "<<v;cout<<"\n";
}
