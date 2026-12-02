#include <bits/stdc++.h>
using namespace std;
constexpr int INF=1000000000;
struct Slot { int mask,price,a,b,c; };
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream f(argv[1],ios::binary);
 int n,m,base;f.read((char*)&n,4);f.read((char*)&m,4);f.read((char*)&base,4);
 if(!f||n<1||n>18||m<1||m>80)return 2;
 vector<int>D(n*n);f.read((char*)D.data(),D.size()*4);
 vector<vector<int>> W(m,vector<int>(2*n+2));
 for(auto&a:W)f.read((char*)a.data(),a.size()*4);
 if(!f||f.peek()!=EOF)return 2;
 int all=(1<<n)-1;
 vector<vector<Slot>> H(m);
 for(int h=0;h<m;h++){
  auto const&a=W[h];if(a[0]<1||a[0]>3)return 2;
  H[h].push_back({0,0,-1,-1,-1});
  for(int j=0;j<n;j++)H[h].push_back({1<<j,a[2+j]+a[2+n+j]-a[1],j,-1,-1});
  if(a[0]>=2)for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){
   int u=a[2+i]+D[i*n+j]+a[2+n+j]-a[1],v=a[2+j]+D[j*n+i]+a[2+n+i]-a[1];
   H[h].push_back({(1<<i)|(1<<j),min(u,v),u<=v?i:j,u<=v?j:i,-1});
  }
  if(a[0]>=3)for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)for(int k=j+1;k<n;k++){
   array<int,3> v{i,j,k},pv=v;int ans=INF;
   do {
    int t=a[2+v[0]]+D[v[0]*n+v[1]]+D[v[1]*n+v[2]]+a[2+n+v[2]]-a[1];
    if(t<ans)ans=t,pv=v;
   } while(next_permutation(v.begin(),v.end()));
   H[h].push_back({(1<<i)|(1<<j)|(1<<k),ans,pv[0],pv[1],pv[2]});
  }

 }
 vector<int> F(all+1,INF),e(all+1);
 vector<vector<unsigned short>> imp(m,vector<unsigned short>(all+1));
 F[0]=0;
 for(int h=0;h<m;h++){
  fill(e.begin(),e.end(),INF);
  for(int s=0;s<=all;s++){
   if(F[s]>=INF)continue;
   for(int a=0;a<H[h].size();a++){
    const auto &u=H[h][a];if(s&u.mask)continue;
    int j=s|u.mask,v=F[s]+u.price;
    if(v<e[j])e[j]=v,imp[h][j]=a;
   }
  }
  F.swap(e);
 }
 int exact=F[all]-base; if(F[all]>=INF)return 5;
 vector<vector<int>> s(m);int mask=all;
 for(int h=m-1;h>=0;h--){
  auto u=H[h][imp[h][mask]];mask^=u.mask;
  if(u.a>=0)s[h].push_back(u.a);if(u.b>=0)s[h].push_back(u.b);if(u.c>=0)s[h].push_back(u.c);
 }
 if(mask)return 3;
 cout<<"{\"n\":"<<n<<",\"bins\":"<<m<<",\"optimum\":"<<F[all]<<",\"delta\":"<<exact<<",\"parts\":[";
 for(int h=0;h<m;h++){
  if(h)cout<<',';cout<<'[';
  for(size_t j=0;j<s[h].size();j++){if(j)cout<<',';cout<<s[h][j];}cout<<']';
 }
 cout<<"]}\n";
}
