#include <bits/stdc++.h>
using namespace std;
using I=long long;
constexpr I INF=(1LL<<60);
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream f(argv[1],ios::binary);
 int n,mode;f.read((char*)&n,4);f.read((char*)&mode,4);if(n<2||n>2500||mode<0||mode>1)return 2;
 vector<int> W(n*n);f.read((char*)W.data(),n*n*4);if(!f||f.peek()!=EOF)return 2;
 auto cost=[&](int i,int j){return (mode||i==j)?I(W[(i-1)*n+j-1])*(n+1)+(i==j):2000000000LL;};
 vector<I> u(n+1),v(n+1);vector<int> p(n+1),q(n+1);
 for(int i=1;i<=n;i++){
  p[0]=i;int j0=0;vector<I> m(n+1,INF);vector<char> has(n+1);
  do{
   has[j0]=1;int ix=p[j0],j1=0;I d=INF;
   for(int j=1;j<=n;j++)if(!has[j]){
    I a=cost(ix,j)-u[ix]-v[j];
    if(a<m[j])m[j]=a,q[j]=j0;
    if(m[j]<d)d=m[j],j1=j;
   }
   for(int j=0;j<=n;j++){if(has[j])u[p[j]]+=d,v[j]-=d;else m[j]-=d;}
   j0=j1;
  }while(p[j0]!=0);
  do{int j1=q[j0];p[j0]=p[j1];j0=j1;}while(j0);
 }
 vector<int> s(n+1);for(int j=1;j<=n;j++)s[p[j]]=j;
 I prime=0,all=0,d=0;
 for(int i=1;i<=n;i++){
  prime+=W[(i-1)*n+s[i]-1];all+=cost(i,s[i]);d+=u[i]+v[i];
  for(int j=1;j<=n;j++)if(u[i]+v[j]>cost(i,j))return 3;
 }
 if(all!=d)return 3;
 auto emit=[&](const auto&a,int off){cout<<'[';for(int i=1;i<=n;i++){if(i>1)cout<<',';cout<<a[i]-off;}cout<<']';};
 cout<<"{\"n\":"<<n<<",\"primary\":"<<prime<<",\"value\":"<<all<<",\"s\":";emit(s,1);
 cout<<",\"u\":";emit(u,0);cout<<",\"v\":";emit(v,0);cout<<"}\n";
}
