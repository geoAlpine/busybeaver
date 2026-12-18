/* agA_win.c (agent A): distinct head windows (cells p-K..p+K, head letter marked as <Xb>) from step T0 to N */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HS (1<<22)
static char *keys[HS]; static long long cnts[HS];
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]),T0=atoll(v[3]);int K=atoi(v[4]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<22;unsigned char*t=calloc(2*S,1);long p=S;int st=0;char buf[512];
 for(long long i=0;i<=N;i++){
  if(i>=T0){int n=0;for(long u=p-K;u<=p+K;u++){if(u==p)n+=sprintf(buf+n,"<%c%d>",'A'+st,t[u]);else buf[n++]='0'+t[u];}buf[n]=0;
   unsigned long long h=1469598103934665603ULL;for(int k=0;k<n;k++)h=(h^buf[k])*1099511628211ULL;
   size_t q=h&(HS-1);while(keys[q]&&strcmp(keys[q],buf))q=(q+1)&(HS-1);if(!keys[q])keys[q]=strdup(buf);cnts[q]++;}
  int x=t[p];if(H[st][x]){printf("HALT %lld\n",i);return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];}
 for(size_t q=0;q<HS;q++)if(keys[q])printf("%s %lld\n",keys[q],cnts[q]);
}
