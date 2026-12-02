#include <bits/stdc++.h>
using namespace std;
using I=long long;
constexpr I INF=(1LL<<55);
using A4=array<int,4>;
struct Assignment{I cost;vector<I> u,v;vector<int> s;};
Assignment assign(const vector<vector<int>>& W){
 int n=W.size();
 vector<I> u(n+1),v(n+1);vector<int> p(n+1),q(n+1);
 for(int i=1;i<=n;i++){
  p[0]=i;int j0=0;vector<I> m(n+1,INF);vector<char> has(n+1);
  do{
   has[j0]=1;int ix=p[j0],j1=0;I d=INF;
   for(int j=1;j<=n;j++)if(!has[j]){
    I a=W[ix-1][j-1]-u[ix]-v[j];
    if(a<m[j])m[j]=a,q[j]=j0;
    if(m[j]<d)d=m[j],j1=j;
   }
   for(int j=0;j<=n;j++){if(has[j])u[p[j]]+=d,v[j]-=d;else m[j]-=d;}
   j0=j1;
  }while(p[j0]!=0);
  do{int j1=q[j0];p[j0]=p[j1];j0=j1;}while(j0);
 }
 vector<int> s(n);for(int j=1;j<=n;j++)s[p[j]-1]=j-1;
 I all=0,d=0;
 for(int i=1;i<=n;i++){
  all+=W[i-1][s[i-1]];d+=u[i]+v[i];
  for(int j=1;j<=n;j++)if(u[i]+v[j]>W[i-1][j-1])abort();
 }
 if(all!=d)abort();
 u.erase(u.begin());v.erase(v.begin());return {all,u,v,s};
}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream f(argv[1],ios::binary);
 int n,mode,base;
 f.read((char*)&n,4);f.read((char*)&mode,4);f.read((char*)&base,4);
 if(n<5||n>45||mode<0||mode>1)return 2;
 vector<int> L(n),R(n),M(n*n),W((n-4)*n);
 for(auto c:{&L,&R,&M,&W})f.read((char*)c->data(),c->size()*4);
 if(!f||f.peek()!=EOF||*min_element(W.begin(),W.end())<0)return 2;
 auto block=[&](int a,int b,int c,int d){I x=I(L[a])+M[a*n+b]+M[b*n+c]+M[c*n+d]+R[d]-base;if(x%2)abort();return x/2;};
 if(block(0,1,2,3)!=0)return 2;
 I best=0;long long filtered=0,needed=0;bool first=true;
 vector<int> result(n);iota(result.begin(),result.end(),0);
 auto emit=[&](const auto& a){cout<<'[';bool first=true;for(auto u:a){if(!first)cout<<',';first=false;cout<<u;}cout<<']';};
 cout<<"{\"n\":"<<n<<",\"proofs\":[";
 for(int x=0;x<n;x++)for(int y=0;y<n;y++)if(y!=x)for(int u=0;u<n;u++)if(u!=x&&u!=y){
  for(int v=mode?0:3;v<(mode?n:4);v++){
   if(v==x||v==y||v==u)continue;
   I r=block(x,y,u,v);if(r>=0)continue;
   filtered++;
   vector<int> B;for(int u0=0;u0<n;u0++)if(u0!=x&&u0!=y&&u0!=u&&u0!=v)B.push_back(u0);
   vector<int> mins(n-4,INT_MAX);
   vector<vector<int>> C(n-4,vector<int>(n-4));
   I a=0;
   for(int i=0;i<n-4;i++){
    int m=INT_MAX;
    for(int j=0;j<n-4;j++)m=min(m,C[i][j]=W[i*n+B[j]]),mins[j]=min(mins[j],C[i][j]);
    a+=m;
   }
   I b=accumulate(mins.begin(),mins.end(),0LL);
   if(r+max(a,b)>=0)continue;
   needed++;
   auto z=assign(C);
   if(!first)cout<<',';first=false;
   cout<<"[["<<x<<','<<y<<','<<u<<','<<v<<"],"<<z.cost<<',';emit(z.u);cout<<',';emit(z.v);cout<<"]";
   if(z.cost+r<best){
    best=z.cost+r;result={x,y,u,v};
    for(int k:z.s)result.push_back(B[k]);
   }
  }
 }
 cout<<"],\"primary\":"<<best<<",\"filtered\":"<<filtered<<",\"needed\":"<<needed<<",\"s\":";emit(result);cout<<"}\n";
}
