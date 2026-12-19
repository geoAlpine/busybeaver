/* agAZ_topw.c: machine #1 from the blank tape; the set of top windows T[h-K..h-1] of the stack Lt over all steps
 * (every factor of Lt is a suffix of such a window at the time its top cell was pushed).  Prints windows containing 11
 * with counts and the (state,read) seen with them.  env T, K (<= 20). */
#include <stdio.h>
#include <stdlib.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
#define N (1<<25)
static unsigned char tp[N];
static long long *cnt; static unsigned *sr;
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"100000"); int K=atoi(getenv("K")?getenv("K"):"12");
  long long T0=atoll(getenv("T0")?getenv("T0"):"346");
  cnt=calloc(1u<<K,sizeof *cnt); sr=calloc(1u<<K,sizeof *sr);
  int W[6][2],M[6][2],X[6][2],Hh[6][2];
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  long h=N/2; int st=0; unsigned mask=(1u<<K)-1;
  for(long long t=0;t<T;t++){
    int r=tp[h];
    if(t>=T0){unsigned w=0; for(int i=K;i>=1;i--) w=w*2+tp[h-i]; cnt[w]++; sr[w]|=1u<<(2*st+r);}
    if(Hh[st][r]){printf("HALT %lld\n",t);return 0;}
    tp[h]=W[st][r]; h+=M[st][r]; st=X[st][r];
    if(h<32||h>N-32){printf("OOB %lld\n",t);return 1;}
  }
  for(unsigned w=0;w<=mask;w++) if(cnt[w]){
    int has=0; for(int i=0;i+1<K;i++) if(((w>>i)&3)==3) has=1;
    if(!has && !getenv("ALL")) continue;
    for(int i=K-1;i>=0;i--) putchar('0'+((w>>i)&1));
    printf(" %lld ",cnt[w]); for(int q=0;q<12;q++) if(sr[w]>>q&1) printf("%c%d,","ABCDEF"[q/2],q%2); putchar('\n');
  }
  return 0;
}
