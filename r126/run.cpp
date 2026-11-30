#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <string>
#include <vector>
using namespace std;
using ll=long long;
using Pair=pair<int,int>;using Mat=array<Pair,4>;
void gen(int mask,Mat &m,int pos,vector<Mat>&P){
 if(pos==4){
  int out[]={7,2,1,4,3,6,5,0},n[8];
  for(auto [a,b]:m){if(a%2==0&&b==a+1)return;n[a]=b;n[b]=a;}
  int x=0;
  for(int i=0;i<4;i++){x=out[n[x]];if(!x){if(i==3)P.push_back(m);return;}}
  return;
 }
 int a=__builtin_ctz(mask),rem=mask^(1<<a);
 for(int t=rem;t;t&=t-1){int b=__builtin_ctz(t);m[pos]={a,b};gen(rem^(1<<b),m,pos+1,P);}
}
int main(int argc,char**argv){
 if(argc!=4)return 1;
 ifstream f(argv[1]);int cases;f>>cases;
 if(!f||cases<1)return 2;
 Mat m;vector<Mat>P;gen(255,m,0,P);if(P.size()!=25)return 5;
 ofstream out("summary.json");out<<"{\"part\":"<<argv[2]<<",\"sha256\":\""<<argv[3]<<"\",\"rows\":[";
 for(int z=0;z<cases;z++){
  int n,k,a;f>>n>>k>>a;
  if(!f||n<8||k<4||a<1||n>600)return 3;
  vector<vector<int>> W(n,vector<int>(n));for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){if(!(f>>W[i][j])||W[i][j]<0)return 4;W[j][i]=W[i][j];}
  vector<Pair>E(k);for(auto &[p,q]:E)if(!(f>>p>>q)||p<0||q<0||p>=n||q>=n||p==q)return 6;
  vector<bool>A(k,false);for(int i=0,u;i<a;i++){if(!(f>>u)||u<0||u>=k)return 7;A[u]=true;}
  vector<int>C(k);for(int &u:C)if(!(f>>u)||u<0||u>1)return 10;
  ll trials=0,zeros=0,negative=0,best=numeric_limits<ll>::max();array<int,4>I{},B{};int bt=-1;
  for(int i=0;i<k;i++)for(int j=i+1;j<k;j++)for(int l=j+1;l<k;l++)for(int h=l+1;h<k;h++){
   if(!(A[i]||A[j]||A[l]||A[h]))continue;int sc=C[i]+C[j]+C[l]+C[h];if(sc==0||sc==4)continue;I={i,j,l,h};
   int v[8];ll b=0;for(int t=0;t<4;t++){auto [x,y]=E[I[t]];v[2*t]=x;v[2*t+1]=y;b+=W[x][y];}
   bool ok=true;for(int s=0;s<8;s++)for(int t=s+1;t<8;t++)ok=ok&&(v[s]!=v[t]);if(!ok)continue;
   ++trials;
   for(int t=0;t<int(P.size());t++){ll d=-b;for(auto [x,y]:P[t])d+=W[v[x]][v[y]];zeros+=d==0;negative+=d<0;if(d<best){best=d;B=I;bt=t;}}
  }
  if(bt<0)return 8;if(z)out<<",";
  out<<"{\"case\":"<<z<<",\"trials\":"<<trials<<",\"best\":"<<best<<",\"zero\":"<<zeros<<",\"negative\":"<<negative<<",\"cuts\":[";
  for(int t=0;t<4;t++){if(t)out<<",";out<<B[t];}out<<"],\"pair\":[";
  for(int i=0;i<4;i++){if(i)out<<",";out<<"["<<P[bt][i].first<<","<<P[bt][i].second<<"]";}out<<"]}";
 }
 out<<"]}";return !out;
}
