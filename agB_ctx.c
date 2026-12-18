/* agB_ctx.c: distinct local contexts (left K cells, state, symbol, right K cells) seen from step T0 to N, with counts (C) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MX 400000
static unsigned long long key[MX]; static long cnt[MX]; static int nk;
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]),T0=atoll(v[3]);int K=atoi(v[4]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S;int st=0;
 for(long long i=0;i<N;i++){int x=t[p];
  if(i>=T0){unsigned long long k=st; for(int u=-K;u<=K;u++) k=k*2+t[p+u];
   int lo=0,hi=nk; /* linear hash */ unsigned long long h=(k*0x9E3779B97F4A7C15ULL)>>40; (void)lo;(void)hi;
   static int tab[1<<24]; static int init=0; if(!init){memset(tab,-1,sizeof tab);init=1;}
   unsigned long long hh=h&((1<<24)-1); while(tab[hh]>=0&&key[tab[hh]]!=k) hh=(hh+1)&((1<<24)-1);
   if(tab[hh]<0){ if(nk>=MX){printf("MX\n");return 1;} tab[hh]=nk; key[nk]=k; cnt[nk++]=0;} cnt[tab[hh]]++; }
  if(H[st][x]){printf("HALT\n");return 0;} t[p]=W[st][x];p+=M[st][x];st=X[st][x];}
 for(int j=0;j<nk;j++){unsigned long long k=key[j]; char b[64]; int L=2*K+1; for(int u=L-1;u>=0;u--){b[u]='0'+(k&1);k>>=1;} int sst=k;
  printf("%10ld %.*s %c%c %.*s\n",cnt[j],K,b,'A'+sst,b[K],K,b+K+1);}
}
