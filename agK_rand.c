/* agK_rand.c (agent K): candidate 1.  Run to step T (should be a home moment), then overwrite the left digit
 * pairs (cells lo+2k, lo+2k+1, k=1..NL) with random 01/11 and the right digit triples (cells lo+R0+3i.., i<NR)
 * with random 100/000 (MODE bit1 left, bit2 right; bit4: extra right words NX beyond NR set random),
 * run N more steps; report halting and every time the head reaches a new left end (reorganization).
 *   ./agK_rand SPEC T NL R0 NR N SEED MODE */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T=atoll(v[2]); int NL=atoi(v[3]),R0=atoi(v[4]),NR=atoi(v[5]); long long N=atoll(v[6]); srand(atoi(v[7])); int MODE=atoi(v[8]);
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<26; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0;
  for(long long i=0;i<T;i++){ int x=t[p]; t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
  printf("at T: state %c head %ld width %ld\n",'A'+st,p-lo,hi-lo);
  if(MODE&1) for(int k=1;k<=NL;k++){ t[lo+2*k]=rand()&1; t[lo+2*k+1]=1; }
  if(MODE&2) for(int i=0;i<NR;i++){ t[lo+R0+3*i]=rand()&1; t[lo+R0+3*i+1]=0; t[lo+R0+3*i+2]=0; }
  for(long q=lo;q<=hi;q++) putchar(q==p?(char)('a'+st):(char)('0'+t[q])); putchar(10);
  long lo0=lo; long long treorg=-1, PR1=getenv("PR1")?atoll(getenv("PR1")):-5, PR2=getenv("PR2")?atoll(getenv("PR2")):1000000; int done2=0;
  for(long long i=0;i<N;i++){ int x=t[p]; if(H[st][x]){printf("HALT after %lld\n",i);return 1;}
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p<1||p>2*span-2){printf("tape\n");return 2;}
    if(p<lo){lo=p; treorg=i; printf("reorg at %lld\n",i);} if(p>hi)hi=p;
    if(treorg>=0 && st==0 && (i-treorg==PR1 || (i-treorg>PR2 && !done2))){ if(i-treorg>PR2) done2=1; printf("+%lld ",i-treorg); for(long q=lo;q<=hi;q++) putchar(q==p?(char)('a'+st):(char)('0'+t[q])); putchar(10);} }
  printf("no halt in %lld (width %ld, left grew %ld)\n",N,hi-lo,lo0-lo); return 0; }
