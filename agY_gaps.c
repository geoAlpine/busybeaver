/* agY_gaps.c (agent Y, 2026-12-19): at every right-end record (head beyond the old right end), print the gap sequence
 * of the tape (numbers of 0s between consecutive 1s), run-length encoded as g^k, plus the 0s after the last 1.
 *   ./_build/agY_gaps SPEC N [EVERY] [SIDE R|L]   (print every EVERY-th record on that side; default 1, R) */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*line=v[1]; long long N=atoll(v[2]); long EV=c>3?atol(v[3]):1; char SD=c>4?v[4][0]:'R';
  long span=1L<<26; unsigned char*t=calloc(2*span,1); int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long p=span,lo=p,hi=p; int st=0; long nrec=0;
  for(long long i=1;i<=N;i++){ int x=t[p]; if(H[st][x]){printf("HALT at %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x]; int rec=0; if(p>hi){hi=p;rec=(SD=='R');} if(p<lo){lo=p;rec=(SD=='L');}
    if(lo<2||hi>2*span-2){printf("OVF\n");return 0;}
    if(rec && (nrec++%EV)==0){ printf("%lld %ld %c |",i,hi-lo+1,'A'+st); long q=lo; while(q<=hi&&!t[q])q++; long last=-1,g=-1,k=0;
      for(;q<=hi;q++) if(t[q]){ if(last>=0){ long gg=q-last-1; if(gg==g)k++; else { if(k) printf(k>1?" %ld^%ld":" %ld",g,k); g=gg;k=1;} } last=q; }
      if(k) printf(k>1?" %ld^%ld":" %ld",g,k); printf(" | tail %ld head %ld\n",hi-last,p-lo); fflush(stdout);} }
}
