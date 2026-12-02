#include <bits/stdc++.h>
using namespace std;
struct Tri{int cost;unsigned short i,j,k;unsigned char ori;};
struct Dbl{int cost;unsigned short a,b;unsigned char ori;};
int main(int argc,char**argv){
 if(argc!=2)return 2;
 ifstream f(argv[1],ios::binary);
 auto get=[&](){int x=0;f.read((char*)&x,4);return x;};
 int n=get();if(n<5||n>250)return 2;
 int P=2*n;vector<int>A(P*P),alias(P),old(n);
 for(int &x:alias)x=get();for(int &x:A)x=get();
 if(!f||f.peek()!=EOF)return 2;
 auto w=[&](int a,int b){return A[a*P+b];};
 for(int j=0;j<n;j++)old[j]=w(2*j,2*j+1);
 auto wire=[](int*M,int a,int b,int i,int j,int k,int f,int c){
  auto E=[&](int a,int b){M[a]=b;M[b]=a;};
  E(a,b+f);E(a+1,b+(1-f));
  int x=c&1,y=(c>>1)&1,z=(c>>2)&1;
  E(i+x,j+y);E(j+1-y,k+z);E(k+1-z,i+1-x);
 };
 unsigned short table[1024]{};
 auto rank=[](const array<int,5>&q){
  int t=0,b=1;for(int a=0;a<5;a++)for(int j=a+1;j<5;j++,b*=2)if(q[a]>q[j])t+=b;
  return t;
 };
 array<int,5> g{0,1,2,3,4};
 do{
  if(g[0]>g[1]||g[2]>g[3]||g[3]>g[4])continue;
  for(int m=0;m<16;m++){
   int M[10];wire(M,2*g[0],2*g[1],2*g[2],2*g[3],2*g[4],m>>3,m&7);
   int u=0,k=0;do {u=M[u];u=(u&1)?(u+1)%10:(u+9)%10;k++;}while(u!=0&&k<=10);
   if(k==5)table[rank(g)]|=1u<<m;
  }
 }while(next_permutation(g.begin(),g.end()));
 vector<Tri>T;
 for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)for(int k=j+1;k<n;k++){
  int remove=old[i]+old[j]+old[k],u=2*i,v=2*j,b=2*k;
  for(int m=0;m<8;m++){
   int x=m&1,y=(m>>1)&1,z=(m>>2)&1;
   int t=w(u+x,v+y)+w(v+1-y,b+z)+w(b+1-z,u+1-x)-remove;
   T.push_back({t,(unsigned short)i,(unsigned short)j,(unsigned short)k,(unsigned char)m});
  }
 }
 vector<Dbl>B;
 for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)for(int o=0;o<2;o++){
  int t=w(2*i,2*j+o)+w(2*i+1,2*j+1-o)-old[i]-old[j];
  B.push_back({t,(unsigned short)i,(unsigned short)j,(unsigned char)o});
 }
 sort(T.begin(),T.end(),[](Tri a,Tri b){return tie(a.cost,a.i,a.j,a.k,a.ori)<tie(b.cost,b.i,b.j,b.k,b.ori);});
 sort(B.begin(),B.end(),[](Dbl a,Dbl b){return tie(a.cost,a.a,a.b,a.ori)<tie(b.cost,b.a,b.b,b.ori);});
 auto restores=[&](const array<int,5>&cut,int a,int b){
  int p=alias[a],q=alias[b];
  if(p==q)return true;
  for(int i:cut){
   int u=alias[2*i],v=alias[2*i+1];
   if((p==u&&q==v)||(p==v&&q==u))return true;
  }
  return false;
 };
 long long quotes=0,distinct=0,connected=0,genuine=0,brows=0;
 array<int,8> best{1000000000,-1,-1,-1,-1,-1,-1,-1};
 for(auto b:B){
  if(b.cost+T[0].cost>=best[0])break;
  brows++;
  for(auto t:T){
   int delta=t.cost+b.cost;
   if(delta>=best[0])break;
   quotes++;
   array<int,5> q{b.a,b.b,t.i,t.j,t.k};int a=b.a,c=b.b;
   if(a==t.i||a==t.j||a==t.k||c==t.i||c==t.j||c==t.k)continue;
   distinct++;
   if(!(table[rank(q)]&(1u<<((b.ori<<3)|t.ori))))continue;
   connected++;
   int x=t.ori&1,y=(t.ori>>1)&1,z=(t.ori>>2)&1,i=2*t.i,j=2*t.j,k=2*t.k;
   if(restores(q,2*a,2*c+b.ori)||restores(q,2*a+1,2*c+1-b.ori)||restores(q,i+x,j+y)||restores(q,j+1-y,k+z)||restores(q,k+1-z,i+1-x))continue;
   genuine++;
   best={delta,b.a,b.b,b.ori,t.i,t.j,t.k,t.ori};
  }
 }
 if(best[1]<0)return 5;
 cout<<"{\"n\":"<<n<<",\"pair_rows\":"<<B.size()<<",\"triple_rows\":"<<T.size()<<",\"tested_pair_rows\":"<<brows<<",\"scored_pairs\":"<<quotes<<",\"distinct_below\":"<<distinct<<",\"connected_below\":"<<connected<<",\"record_updates\":"<<genuine<<",\"best\":[";
 for(int i=0;i<8;i++){if(i)cout<<",";cout<<best[i];}cout<<"]}\n";
}
