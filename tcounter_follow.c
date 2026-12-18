/* tcounter_follow.c (2026-12-18, bear): follow one machine on a full byte tape; log returns to the left end
 * and a STATUS line every 2^33 steps.   ./tcounter_follow SPEC N TAPECELLS   (see TCOUNTER_2026-12-18.md) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* full tape (no dropping), byte per cell.  Event: the head comes back to within 2000 cells of the left end.
   At each such event print the step, the position of the right end, and the gap word of the left part
   (1-run lengths between zeros, the long runs written in full). */
int main(int c, char **v){
  const char *s=v[1]; long long N=atoll(v[2]); long M=atol(v[3]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  unsigned char*t=calloc(M,1); if(!t){puts("nomem");return 1;}
  long p=100000, lo=p, hi=p; int st=0, near=1;
  for(long long i=1;i<=N;i++){
    int x=t[p]; if(H[st][x]){printf("HALT at step %lld state %c pos-lo %ld\n",i,'A'+st,p-lo); return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
    if(p<lo)lo=p; if(p>hi){hi=p; if(hi>=M-2){printf("TAPE FULL at %lld\n",i);return 0;}}
    int nr = (p < lo+2000);
    if(nr && !near){
      printf("%14lld  width=%ld  left:",i,hi-lo);
      long last=-1; int k=0;
      for(long q=lo;q<=hi && k<40;q++) if(!t[q]){ if(last>=0){printf(" %ld",q-last-1);k++;} else printf(" [%ld]",q-lo); last=q;}
      printf("\n"); fflush(stdout);
    }
    near=nr;
    if((i & ((1LL<<33)-1))==0){ long z=0; for(long q=lo;q<=hi;q++) if(!t[q]) z++; printf("%14lld  STATUS width=%ld pos-lo=%ld zeros=%ld state=%c\n",i,hi-lo,p-lo,z,'A'+st); fflush(stdout);}
  }
  printf("RUN %lld width=%ld\n",N,hi-lo);
}
