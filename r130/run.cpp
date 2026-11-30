#include <algorithm>
#include <climits>
#include <fstream>
#include <iostream>
#include <vector>
using namespace std;
int main(int ac,char**av){
 if(ac!=4)return 1;ifstream f(av[1]);int cases;if(!(f>>cases))return 2;ofstream o("summary.json");o<<"{\"part\":"<<av[2]<<",\"sha256\":\""<<av[3]<<"\",\"rows\":[";
 for(int z=0;z<cases;z++){
  int n;if(!(f>>n)||n<2||n>19)return 3;int N=2*n;
  vector<vector<int>> W(N,vector<int>(N));for(int i=0;i<N;i++)for(int j=i+1;j<N;j++){if(!(f>>W[i][j])||W[i][j]<0)return 4;W[j][i]=W[i][j];}
  int end=(1<<(n-1))-1;vector<int>D((end+1)*N,INT_MAX/2);vector<int8_t>P(D.size(),-1);D[0]=0;
  for(int s=0;s<=end;s++)for(int i=0;i<N;i++){
   int q=D[s*N+i];if(q==INT_MAX/2)continue;
   for(int m=end^s;m;m&=m-1){
    int b=m&-m,j=__builtin_ctz(b)+1,ns=s|b;
    for(int d=0;d<2;d++){int v=2*j+d,at=ns*N+v,a=q+W[i^1][v];if(a<D[at]){D[at]=a;P[at]=i;}}
   }
  }
  int k=-1,bt=INT_MAX,bs=0;for(int i=1;i<n;i++)bs+=W[2*i-1][2*i];bs+=W[N-1][0];
  for(int i=2;i<N;i++){int a=D[end*N+i]+W[i^1][0];if(a<bt){bt=a;k=i;}}
  if(k<0||bt>bs)return 5;
  vector<int> path;int s=end;k=-1;for(int i=2;i<N;i++)if(D[end*N+i]+W[i^1][0]==bt){k=i;break;}
  while(k){path.push_back(k);int p=P[s*N+k];s^=1<<(k/2-1);k=p;if(k<0)return 6;}
  if(s||path.size()!=static_cast<size_t>(n-1))return 7;reverse(path.begin(),path.end());
  if(z)o<<",";o<<"{\"case\":"<<z<<",\"n\":"<<n<<",\"best\":"<<bt<<",\"base\":"<<bs<<",\"order\":[0";for(int i:path)o<<","<<i;o<<"]}";
 }
 o<<"]}";return !o;
}