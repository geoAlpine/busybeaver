/* agAZ_ret.c: machine #1 from the blank tape.  At every excursion return (left move from p+1 into p, new state Y,
 * head reads T[p]) whose window T[p-6..p] contains 11 (a pair at most 6 cells below or at the head), counts
 * (start transition X of the excursion, Y, T[p-6..p]).  env T. */
#include <stdio.h>
#include <stdlib.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
#define N (1<<25)
static unsigned char tp[N], sx[N];
static long long cnt[12][6][128];
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"100000");
  int W[6][2],M[6][2],X[6][2],Hh[6][2];
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  long h=N/2; int st=0;
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Hh[st][r]){printf("HALT %lld\n",t);return 0;}
    int mv=M[st][r]; if(mv>0) sx[h]=2*st+r;
    tp[h]=W[st][r]; h+=mv; st=X[st][r];
    if(mv<0){ int w=0; for(int i=6;i>=0;i--) w=w*2+tp[h-i]; int has=0; for(int i=0;i<6;i++) if(((w>>i)&3)==3) has=1; if(has) cnt[sx[h]][st][w]++; }
    if(h<8||h>N-8){printf("OOB %lld\n",t);return 1;}
  }
  for(int x=0;x<12;x++)for(int y=0;y<6;y++)for(int w=0;w<128;w++) if(cnt[x][y][w]){
    printf("X=%c%d Y=%c win(p-6..p)=",'A'+x/2,x%2,'A'+y); for(int i=6;i>=0;i--) putchar('0'+((w>>i)&1)); printf(" %lld\n",cnt[x][y][w]); }
  return 0;
}
