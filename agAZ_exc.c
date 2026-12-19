/* agAZ_exc.c: machine #1 from the blank tape.  An excursion = a right move from cell p (transition X) until the head
 * next comes back to p (by a left move from p+1, entering state Y).  Counts (X, Y) over all excursions, and the same
 * restricted to excursions that start at a D1 just above a pair (Lt top 11001 or 11000 below p, i.e. T[p-4..p-1]).
 * env T. */
#include <stdio.h>
#include <stdlib.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
#define N (1<<25)
static unsigned char tp[N]; static unsigned char sx[N], sctx[N];
static long long cnt[12][6], cc[4][12][6];
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"100000");
  int W[6][2],M[6][2],X[6][2],Hh[6][2];
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  long h=N/2; int st=0;
  for(long long t=0;t<T;t++){
    int r=tp[h];
    if(Hh[st][r]){printf("HALT %lld\n",t);return 0;}
    int mv=M[st][r];
    if(mv>0){ sx[h]=2*st+r; int c=0; /* context after the write: cells h-4..h */
      int a4=tp[h-4],a3=tp[h-3],a2=tp[h-2],a1=tp[h-1],a0=W[st][r];
      if(a4&&a3&&!a2&&!a1&&a0) c=1;        /* 11001 */
      else if(a4&&a3&&!a2&&!a1&&!a0) c=2;  /* 11000 */
      else if(a3&&a2&&!a1&&!a0) c=3;       /* top 1100 (pair one lower) */
      sctx[h]=c; }
    tp[h]=W[st][r]; h+=mv; st=X[st][r];
    if(mv<0){ cnt[sx[h]][st]++; cc[sctx[h]][sx[h]][st]++; }
    if(h<8||h>N-8){printf("OOB %lld\n",t);return 1;}
  }
  const char*cn[4]={"all-other","above 11001","above 11000","above 1100"};
  for(int c=0;c<4;c++){ printf("== start context %s\n",cn[c]);
    for(int x=0;x<12;x++){ long long s=0; for(int y=0;y<6;y++) s+=cc[c][x][y]; if(!s) continue;
      printf("start %c%d:",'A'+x/2,x%2); for(int y=0;y<6;y++) if(cc[c][x][y]) printf(" ->%c %lld",'A'+y,cc[c][x][y]); putchar('\n'); } }
  return 0;
}
