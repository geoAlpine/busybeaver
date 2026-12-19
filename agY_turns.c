/* agY_turns.c (agent Y, 2026-12-19): print head turning points (direction changes) between steps T1 and T2.
 *   ./_build/agY_turns SPEC T1 T2 [MINSPAN]
 * line: t pos(from left end) width state dir-before; only turns whose excursion since the last printed turn >= MINSPAN */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*line=v[1]; long long T1=atoll(v[2]),T2=atoll(v[3]); long MS=c>4?atol(v[4]):0;
  long span=1L<<24; unsigned char*t=calloc(2*span,1); int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long p=span,lo=p,hi=p,lastp=p; int st=0,dir=0;
  for(long long i=1;i<=T2;i++){ int x=t[p]; if(H[st][x]){printf("HALT at %lld\n",i);return 0;}
    int d=D[st][x]; if(d!=dir && i>=T1){ long ex=labs(p-lastp); if(ex>=MS){printf("%lld %ld %ld %c %c\n",i,p-lo,hi-lo+1,'A'+st,dir>0?'R':'L'); lastp=p;} }
    dir=d; t[p]=W[st][x]; p+=d; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; if(lo<2||hi>2*span-2){printf("OVF\n");return 0;} }
}
