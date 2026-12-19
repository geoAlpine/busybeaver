/* agAZ_rfac.c: machine #1 from the blank tape; the set of windows T[h+1..h+K] (right of the head) over all steps.
 * The right tape is a stack under the moves, so every factor of it is a prefix of such a window at some time.
 * Prints each window as the word read from the far end towards the head (T[h+K] first).  env T, K (<= 24). */
#include <stdio.h>
#include <stdlib.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
#define N (1<<25)
static unsigned char tp[N]; static unsigned char *seen;
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"100000"); int K=atoi(getenv("K")?getenv("K"):"12");
  seen=calloc(1u<<K,1); long long T0=atoll(getenv("T0")?getenv("T0"):"0");
  int W[6][2],M[6][2],X[6][2],Hh[6][2];
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  long h=N/2; int st=0;
  for(long long t=0;t<=T;t++){
    if(t>=T0){unsigned w=0; for(int i=K;i>=1;i--) w=w*2+tp[h+i]; seen[w]=1;}   /* first bit read = T[h+K] = MSB */
    int r=tp[h]; if(Hh[st][r]){printf("HALT %lld\n",t);return 0;}
    tp[h]=W[st][r]; h+=M[st][r]; st=X[st][r];
    if(h<32||h>N-32){printf("OOB %lld\n",t);return 1;}
  }
  for(unsigned w=0;w<(1u<<K);w++) if(seen[w]){for(int i=K-1;i>=0;i--)putchar('0'+((w>>i)&1));putchar('\n');}
  return 0;
}
