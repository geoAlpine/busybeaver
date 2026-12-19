/* agCF_deepdump.c (agent CF, 2026-12-20): at every right record whose excursion went below THR cells from the left end,
 * print step, depth, width and the leftmost LEN cells.   ./_build/agCF_deepdump SPEC N THR LEN */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]);long thr=atol(v[3]);long len=atol(v[4]);
int W[6][2],D[6][2],S[6][2],H[6][2];
for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b;H[q][b]=f[0]=='-';W[q][b]=H[q][b]?0:f[0]-'0';D[q][b]=f[1]=='R'?1:-1;S[q][b]=H[q][b]?0:f[2]-'A';}
long span=1L<<27;unsigned char*t=calloc(2*span,1);long p=span,lo=p,hi=p;int q=0;long mn=p;
for(long long i=1;i<=N;i++){int x=t[p];if(H[q][x]){printf("HALT %lld\n",i);return 0;}
t[p]=W[q][x];p+=D[q][x];q=S[q][x];if(p<mn)mn=p;if(p<lo)lo=p;
if(p>hi){hi=p; if(mn-lo<thr){printf("%lld %ld %ld ",i,mn-lo,hi-lo);for(long r=lo;r<lo+len&&r<=hi;r++)putchar('0'+t[r]);putchar('\n');} mn=p;}
}}
