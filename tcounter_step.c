/* tcounter_step.c (2026-12-18, bear): at every right record in [T0, T1], print the state, the head offset
 * from the window start, and the window word: the gap lengths between consecutive zeros to the right of the
 * last 1-run of length >= 50 ("|r" = cells after the last zero).    ./tcounter_step SPEC T0 T1 */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v){
  const char *s=v[1]; long long T0=atoll(v[2]), T1=atoll(v[3]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long M=1L<<28; unsigned char*t=calloc(M,1); long p=1000000,hi=p,lo=p; int st=0; long minp=p;
  for(long long i=1;i<=T1;i++){int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x]; if(p<lo)lo=p; if(p<minp)minp=p;
    if(p>hi){hi=p; if(i>=T0){
      long q,run=0,start=lo; for(q=hi;q>=lo;q--){ if(t[q]){if(++run>=50){start=q;break;}} else run=0; }
      printf("%12lld %c back=%ld :",i,'A'+st, minp>=start? (long)(hi-minp) : -1L);
      long last=-1; for(long r=start;r<=hi;r++) if(!t[r]){ if(last>=0) printf("%ld",r-last-1); last=r; }
      printf(" |%ld\n",hi-last); minp=p; }}
  }
}
