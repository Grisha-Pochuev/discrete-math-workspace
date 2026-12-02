#include <bits/stdc++.h>
using namespace std;
constexpr int INF=1000000000;
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream f(argv[1],ios::binary);
 int n,m,base;f.read((char*)&n,4);f.read((char*)&m,4);f.read((char*)&base,4);
 if(!f||n<1||n>18||m<1||m>80)return 2;
 vector<int>D(n*n);f.read((char*)D.data(),D.size()*4);
 vector<vector<int>> W(m,vector<int>(2*n+1));
 for(auto&a:W)f.read((char*)a.data(),a.size()*4);
 if(!f||f.peek()!=EOF)return 2;
 int all=(1<<n)-1;
 vector<vector<int>> H(m,vector<int>(all+1));
 vector<vector<uint8_t>> endp(m,vector<uint8_t>(all+1));
 vector<vector<uint8_t>> prev(m,vector<uint8_t>((all+1)*n,255));
 for(int h=0;h<m;h++){
  auto const&a=W[h];vector<int> F((all+1)*n,INF);
  for(int j=0;j<n;j++)F[(1<<j)*n+j]=a[1+j];
  for(int mask=1;mask<=all;mask++){
   int c=INF,k=0;
   for(int b=mask;b;b&=b-1){
    int i=__builtin_ctz(b);
    int d0=F[mask*n+i],t=d0+a[1+n+i]-a[0];
    if(t<c)c=t,k=i;
    for(int e=all^mask;e;e&=e-1){
     int j=__builtin_ctz(e),s1=(mask|1<<j)*n+j;
     int d=d0+D[i*n+j];if(d<F[s1])F[s1]=d,prev[h][s1]=i;
    }
   }
   H[h][mask]=c;endp[h][mask]=k;
  }
 }
 vector<int> F(all+1,INF),e(all+1);
 vector<vector<int>> imp(m,vector<int>(all+1));
 F[0]=0;
 for(int h=0;h<m;h++){
  fill(e.begin(),e.end(),INF);
  for(int s=0;s<=all;s++){
   if(F[s]>=INF)continue;
   int t=all^s,q=t;
   do {
    int r=s|q,k=F[s]+H[h][q];
    if(k<e[r])e[r]=k,imp[h][r]=q;
    if(!q)break;q=(q-1)&t;
   }while(true);
  }
  F.swap(e);
 }
 int exact=F[all]-base; if(exact>0)return 5;
 vector<vector<int>> s(m);int mask=all;
 for(int h=m-1;h>=0;h--){
  int t=imp[h][mask],k=endp[h][t];mask^=t;
  while(t){
   s[h].push_back(k);int k0=prev[h][t*n+k];t^=1<<k;k=k0;
  }
  reverse(s[h].begin(),s[h].end());
 }
 if(mask)return 3;
 cout<<"{\"n\":"<<n<<",\"bins\":"<<m<<",\"optimum\":"<<F[all]<<",\"delta\":"<<exact<<",\"parts\":[";
 for(int h=0;h<m;h++){
  if(h)cout<<',';cout<<'[';
  for(size_t j=0;j<s[h].size();j++){if(j)cout<<',';cout<<s[h][j];}cout<<']';
 }
 cout<<"]}\n";
}
