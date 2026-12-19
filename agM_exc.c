/* agM_exc.c (agent M): candidate 5. Between consecutive B0 events in [T0,T1): histogram of the rightmost head
   position (absolute) reached. */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T0=atoll(v[1]),T1=atoll(v[2]); static long long hist[4096];
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S;int st=0; long mx=-100000;
 for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
  if(st==1&&x==0){ if(i>=T0 && mx>-100000) hist[mx-(p-S)+2048]++; mx=-100000; }
  t[p]=W[st][x];p+=M[st][x];st=X[st][x]; if(p-S>mx)mx=p-S;}
 for(int k=0;k<4096;k++) if(hist[k]) printf("%d %lld\n",k-2048,hist[k]);
}
