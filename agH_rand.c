/* agH_rand.c (agent H): run candidate-3-like machine to T, then overwrite chosen cells by random bits
 * (left digits: cell lo+5i+5, i<NL-1 ; right digits: cell lo+R0+2i, i<NR) and run N more steps; report halting.
 *   ./agH_rand SPEC T NL R0 NR N SEED MODE   (MODE 1: left only, 2: right only, 3: both independently) */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T=atoll(v[2]); int NL=atoi(v[3]),R0=atoi(v[4]),NR=atoi(v[5]); long long N=atoll(v[6]); srand(atoi(v[7])); int MODE=atoi(v[8]);
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<24; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0;
  for(long long i=0;i<T;i++){ int x=t[p]; t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
  if(MODE&1) for(int i=0;i<NL-1;i++) t[lo+5*i+5]=rand()&1;
  if(MODE&2) for(int i=0;i<NR;i++) t[lo+R0+2*i]=rand()&1;
  for(long long i=0;i<N;i++){ int x=t[p]; if(H[st][x]){printf("HALT after %lld\n",i);return 1;}
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p<1||p>2*span-2){printf("tape\n");return 2;} }
  printf("no halt in %lld\n",N); return 0; }
