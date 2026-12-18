/* agH_rand2.c (agent H): candidate 3: at step T (a home moment) overwrite the left digit cells lo+5i (i=1..NL)
 * and/or the right digit cells lo+R0+2i (i<NR) with random bits, run N steps, report halting.
 *   ./agH_rand2 SPEC T NL R0 NR N SEED MODE */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T=atoll(v[2]); int NL=atoi(v[3]),R0=atoi(v[4]),NR=atoi(v[5]); long long N=atoll(v[6]); srand(atoi(v[7])); int MODE=atoi(v[8]);
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<24; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0;
  for(long long i=0;i<T;i++){ int x=t[p]; t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
  if(MODE&1) for(int i=1;i<=NL;i++) t[lo+5*i]=rand()&1;
  if(MODE&2) for(int i=0;i<NR;i++) t[lo+R0+2*i]=rand()&1;
  if(MODE&4) for(int i=0;i<NR;i++) t[lo+R0+2*i]=1;
  if(MODE&8) { for(long q=lo;q<=hi;q++) putchar(q==p?(char)(0x61+st):(char)(0x30+t[q])); putchar(10); }
  for(long long i=0;i<N;i++){ int x=t[p]; if(H[st][x]){printf("HALT after %lld\n",i);return 1;}
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p<1||p>2*span-2){printf("tape\n");return 2;} }
  printf("no halt in %lld\n",N); return 0; }
