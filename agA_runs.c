/* agA_runs.c: sample every K steps; for runs lying entirely more than D cells left / right of the head,
 * count (side, symbol, length) and also the number of distinct "region" orders. */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]),K=atoll(v[3]);int D=atoi(v[4]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 static long long cnt[2][2][300];
 for(long long i=0;i<=N;i++){int x=t[p];if(H[st][x]){printf("HALT %lld\n",i);return 0;}
  t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;
  if(i%K==0){long a=lo,b=hi;while(a<=b&&!t[a])a++;while(b>=a&&!t[b])b--;
   for(long u=a;u<=b;){long e=u;while(e<=b&&t[e]==t[u])e++;long L=e-u; if(L>299)L=299;
     if(e-1 < p-D) cnt[0][t[u]][L]++; else if(u > p+D) cnt[1][t[u]][L]++; u=e;}}}
 for(int sd=0;sd<2;sd++)for(int sy=0;sy<2;sy++){printf("%s %d-runs:",sd?"RIGHT":"LEFT ",sy);for(int L=1;L<300;L++)if(cnt[sd][sy][L])printf(" %d:%lld",L,cnt[sd][sy][L]);printf("\n");}
}
