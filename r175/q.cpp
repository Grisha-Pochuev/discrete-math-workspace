#include <bits/stdc++.h>
using namespace std;
struct P{int i,a,j,k,b;};
struct Z{int val,u,a,v,b;};
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream f(argv[1],ios::binary);
 auto read=[&](){int x=0;f.read((char*)&x,4);return x;};
 int n=read(),R=read();
 if(n<6||n>250||R<1||R>2500)return 2;
 int D=2*n;vector<int>A(D*D),old(n);
 for(int &x:A)x=read();
 vector<P>B(R);
 for(auto &b:B)b={read(),read(),read(),read(),read()};
 if(!f||f.peek()!=EOF)return 2;
 auto w=[&](int a,int b){return A[a*D+b];};
 for(int i=0;i<n;i++)old[i]=w(2*i,2*i+1);
 // Cache independent ten-port connectivity for five assigned cut roles and four
 // endpoint orientations. A role permutation stores their relative cyclic ranks.
 array<unsigned char,120*16>C{};
 array<int,5> rank{0,1,2,3,4};
 int words=0;
 do{
  for(int m=0;m<16;m++){
   int a=2*rank[0]+(m&1),j=2*rank[1],b=2*rank[2]+((m>>1)&1);
   int u=2*rank[3]+((m>>2)&1),v=2*rank[4]+((m>>3)&1);
   int M[10];auto connect=[&](int a,int b){M[a]=b;M[b]=a;};
   connect(a,j);connect(j+1,b);connect(a^1,u);connect(u^1,v);connect(v^1,b^1);
   int p=0,k=0;do{p=M[p];p=(p%2)?(p+1)%10:(p+9)%10;k++;}while(p!=0&&k<=10);
   C[16*words+m]=k==5;
  }
  words++;
 }while(next_permutation(rank.begin(),rank.end()));
 auto rel=[](array<int,5> b){
  int order=0;
  for(int i=0;i<5;i++){
   int q=0;for(int j=i+1;j<5;j++)q+=b[j]<b[i];
   order=order*(5-i)+q;
  }
  return order;
 };
 long long cases=0,eligible=0;
 vector<array<int,6>> responses;
 int global=1000000000;
 for(auto [i,a,j,k,b]:B){
  if(i<0||i>=n||j<0||j>=n||k<0||k>=n||i==j||i==k||j==k||a<0||a>1||b<0||b>1)return 3;
  int p=2*i+a,q=2*k+b;
  int add=w(p,2*j)+w(2*j+1,q),cut=old[i]+old[j]+old[k];
  if(2*add>=old[i]+2*old[j]+old[k])return 4;
  array<int,5> best{1000000000,-1,-1,-1,-1};
  for(int u=0;u<n;u++)if(u!=i&&u!=j&&u!=k){
   int l[2];for(int c=0;c<2;c++)l[c]=w(p^1,2*u+c)-old[u];
   for(int v=0;v<n;v++)if(v!=u&&v!=i&&v!=j&&v!=k){
    auto r=rel({i,j,k,u,v});
    for(int c=0;c<2;c++)for(int d=0;d<2;d++){
     cases++;
     if(!C[16*r+(a|(b<<1)|(c<<2)|(d<<3))])continue;
     eligible++;
     int z=add-cut+l[c]+w(2*u+(1-c),2*v+d)+w(2*v+1-d,q^1)-old[v];
     best=min(best,{z,u,c,v,d});
    }
   }
  }
  global=min(global,best[0]);responses.push_back({best[0],best[1],best[2],best[3],best[4],(int)responses.size()});
 }
 cout<<"{\"n\":"<<n<<",\"prefixes\":"<<R<<",\"cases\":"<<cases<<",\"eligible\":"<<eligible<<",\"minimum\":"<<global<<",\"out\":[";
 for(int i=0;i<responses.size();i++){if(i)cout<<",";auto&a=responses[i];cout<<"[";for(int j=0;j<5;j++){if(j)cout<<",";cout<<a[j];}cout<<"]";}
 cout<<"]}\n";
}
