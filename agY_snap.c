/* agY_snap.c (agent Y, 2026-12-19): print the whole tape (head shown as state letter before its cell) at every step in [T1,T2]
 * whose number is in the list given, or at every direction change if MODE=t.  ./_build/agY_snap SPEC T1 T2 MODE(a|t) [LO HI] [MINSPAN]   MINSPAN: in mode t, only turns at least that far from the last printed turn */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ const char*line=v[1]; long long T1=atoll(v[2]),T2=atoll(v[3]); char mode=v[4][0]; long LO=c>5?atol(v[5]):-1,HI=c>6?atol(v[6]):-1,MS=c>7?atol(v[7]):0; long lastp=-1;
  long span=1L<<24; unsigned char*t=calloc(2*span,1); int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long p=span,lo=p,hi=p; int st=0,dir=0;
  for(long long i=0;i<=T2;i++){ int x=t[p]; if(H[st][x]){printf("HALT at %lld\n",i);return 0;}
    int d=D[st][x];
    if(i>=T1 && (mode=='a' || (d!=dir && labs(p-lastp)>=MS))){ lastp=p; printf("%8lld %c ",i,'A'+st); long a=LO>=0?lo+LO:lo, b=HI>=0?lo+HI:hi; for(long q=a;q<=b;q++){ if(q==p) putchar('A'+st); putchar('0'+t[q]); } putchar('\n'); }
    dir=d; t[p]=W[st][x]; p+=d; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
}
