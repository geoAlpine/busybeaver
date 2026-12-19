/* agCF_leftmin.c (agent CF, 2026-12-20): excursion depths.  At every right record print: step, width, the leftmost absolute
 * position visited since the previous right record (the turning point of the excursion), right end minus it, left end.
 *   ./_build/agCF_leftmin SPEC N FROM   (for t use the mirror machine 1LB1RF_1RC1LB_1RF1RD_1RE0LD_1RB---_1RA0RA) */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]);long long from=atoll(v[3]);
int W[6][2],D[6][2],S[6][2],H[6][2];
for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b;H[q][b]=f[0]=='-';W[q][b]=H[q][b]?0:f[0]-'0';D[q][b]=f[1]=='R'?1:-1;S[q][b]=H[q][b]?0:f[2]-'A';}
long span=1L<<26;unsigned char*t=calloc(2*span,1);long p=span,lo=p,hi=p;int q=0;long mn=p,mx=p;
for(long long i=1;i<=N;i++){int x=t[p];if(H[q][x]){printf("HALT %lld\n",i);return 0;}
t[p]=W[q][x];p+=D[q][x];q=S[q][x];if(p<mn)mn=p;if(p>mx)mx=p;
if(p<lo)lo=p;
if(p>hi){hi=p; if(i>=from) printf("%lld %ld %ld %ld %ld\n",i,hi-lo,mn-span,hi-mn,lo-span); mn=p;}
}}
