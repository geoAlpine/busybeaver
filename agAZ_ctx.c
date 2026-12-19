/* agAZ_ctx.c: machine #1 from the blank tape.  At every step where the top of the stack Lt is 11, 110, 1100 (pair at
 * h-2..h-1, h-3..h-2, h-4..h-3 with zeros above), count (top pattern, state, read, right window T[h+1..h+R]).
 * Also counts the factor 11000 and 111 appearing at the top of Lt (h-5..h-1 / h-3..h-1).  env T, R. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
#define N (1<<25)
static unsigned char tp[N];
static long long cnt[3][6][2][1<<12];
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"100000"); int R=atoi(getenv("R")?getenv("R"):"8");
  int W[6][2],M[6][2],X[6][2],Hh[6][2];
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  long h=N/2; int st=0; long long c11000=0,c111=0;
  for(long long t=0;t<T;t++){
    int r=tp[h];
    int pat=-1;
    if(tp[h-2]&&tp[h-1]) pat=0; else if(tp[h-3]&&tp[h-2]&&!tp[h-1]) pat=1; else if(tp[h-4]&&tp[h-3]&&!tp[h-2]&&!tp[h-1]) pat=2;
    if(tp[h-5]&&tp[h-4]&&!tp[h-3]&&!tp[h-2]&&!tp[h-1]){ c11000++; if(getenv("SHOW")) printf("11000 at t=%lld st=%c%d\n",t,"ABCDEF"[st],r);}
    if(tp[h-3]&&tp[h-2]&&tp[h-1]) c111++;
    if(pat>=0){int w=0; for(int i=1;i<=R;i++) w=w*2+tp[h+i]; cnt[pat][st][r][w]++;}
    if(Hh[st][r]){printf("HALT %lld\n",t);return 0;}
    tp[h]=W[st][r]; h+=M[st][r]; st=X[st][r];
    if(h<8||h>N-8){printf("OOB %lld\n",t);return 1;}
  }
  printf("c11000 %lld c111 %lld\n",c11000,c111);
  const char*pn[3]={"11","110","1100"};
  for(int p=0;p<3;p++)for(int f=0;f<6;f++)for(int b=0;b<2;b++){
    long long tot=0; int nw=0; for(int w=0;w<(1<<R);w++) if(cnt[p][f][b][w]){tot+=cnt[p][f][b][w];nw++;}
    if(!tot) continue;
    printf("top=%-4s %c%d total %lld windows %d:",pn[p],'A'+f,b,tot,nw);
    for(int w=0;w<(1<<R);w++) if(cnt[p][f][b][w]){putchar(' ');for(int i=R-1;i>=0;i--)putchar('0'+((w>>i)&1));}
    putchar('\n');
  }
  return 0;
}
