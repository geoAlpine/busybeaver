/* agCF_recdump.c (agent CF, 2026-12-20): print the whole tape (head = state letter before its cell) at every record on SIDE.
 *   ./_build/agCF_recdump SPEC N SIDE(0=L,1=R) FROM */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]);int side=atoi(v[3]);long long from=atoll(v[4]);
int W[6][2],D[6][2],S[6][2],H[6][2];
for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b;H[q][b]=f[0]=='-';W[q][b]=H[q][b]?0:f[0]-'0';D[q][b]=f[1]=='R'?1:-1;S[q][b]=H[q][b]?0:f[2]-'A';}
long span=1L<<26;unsigned char*t=calloc(2*span,1);long p=span,lo=p,hi=p;int q=0;
for(long long i=1;i<=N;i++){int x=t[p];if(H[q][x]){printf("HALT %lld\n",i);return 0;}
t[p]=W[q][x];p+=D[q][x];q=S[q][x];int rec=0;if(p>hi){hi=p;rec=(side==1);}if(p<lo){lo=p;rec=(side==0);}
if(rec&&i>=from){printf("%lld ",i);for(long r=lo;r<=hi;r++){if(r==p)putchar('A'+q);putchar('0'+t[r]);}putchar('\n');}}
}
