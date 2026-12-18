/* tcounter_window.c (2026-12-18, bear): the zero-gap word of the whole tape at right records.
 *   ./tcounter_window SPEC N EVERY */
#include <stdio.h>
#include <stdlib.h>
/* at right records every `every` steps: the 1-run lengths between consecutive zeros on the whole tape */
int main(int c, char **v){
  const char *s=v[1]; long long N=atoll(v[2]), every=atoll(v[3]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<27; unsigned char*t=calloc(2*span,1); long p=span,hi=span,lo=span; int st=0; long long next=every;
  for(long long i=1;i<=N;i++){int x=t[p]; if(H[st][x]){printf("HALT at %lld\n",i);return 0;} t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
    if(p<lo)lo=p;
    if(p>hi){hi=p; if(i>=next){next+=every; printf("%12lld %c hi-lo=%ld :",i,'A'+st,hi-lo);
      long last=-1; for(long q=lo;q<=hi;q++) if(!t[q]){ if(last>=0) printf(" %ld",q-last-1); else printf(" [%ld]",q-lo); last=q;} printf(" |%ld\n",hi-last); }}
  }
  printf("RUN %lld\n",N);
}
