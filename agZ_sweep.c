/* agZ_sweep.c (agent Z, 2026-12-19): print the whole tape (head as state letter before its cell) each time
 * the head comes back to within E cells of the left edge after having been within E cells of the right edge
 * (one line per full sweep), for sweeps with time in [T0, N].
 *   ./_build/agZ_sweep SPEC N T0 E [L|R]   (L: print at left returns, R: at right returns) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ const char*line=v[1]; long long N=atoll(v[2]),T0=atoll(v[3]); int E=atoi(v[4]); char side=c>5?v[5][0]:'L';
  long span=1L<<26; unsigned char*t=calloc(2*span,1);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long p=span,lo=p,hi=p; int st=0; int armed=0;
  for(long long i=1;i<=N;i++){ int x=t[p]; if(H[st][x]){printf("HALT at %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
    if(p>hi)hi=p; if(p<lo)lo=p;
    int nearL=p-lo<E, nearR=hi-p<E;
    if(side=='L'){ if(nearR) armed=1; if(nearL&&armed){armed=0; if(i>=T0){ printf("%lld w=%ld | ",i,hi-lo+1); for(long q=lo;q<=hi;q++){ if(q==p) putchar('A'+st); putchar('0'+t[q]); } printf("\n");}}}
    else { if(nearL) armed=1; if(nearR&&armed){armed=0; if(i>=T0){ printf("%lld w=%ld | ",i,hi-lo+1); for(long q=lo;q<=hi;q++){ if(q==p) putchar('A'+st); putchar('0'+t[q]); } printf("\n");}}}
  }
}
