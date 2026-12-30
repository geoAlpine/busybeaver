/* agDR (agent DR, 2026-12-31), F06 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC. Build: gcc -O2. */
/* agent DR: front locality. Front f = position of the last even-k END. For every write that CHANGES a cell at x > f,
 * histogram of x-f (cap 255), and print the first few changes with x-f > W together with t, hi-f. */
#include <stdio.h>
#include <stdlib.h>
static const int W_[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
static unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); int W=atoi(argv[2]);
  long h=T/2,lo=h,hi=h,t,f=-1; int s=0; long hist[256]={0}; int shown=0; int pa=-1;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0&&tp[h+1]&&tp[h+2]){ long k=0; while(tp[h+1+k]) k++; if(!(k&1)) f=h; }
    if(s==3&&r==0&&h<=lo+1&&tp[h-1]==0){ long y=h+1; int a=0; if(tp[y]&&!tp[y+1]&&tp[y+2]&&!tp[y+3]){ y+=4; while(tp[y]&&tp[y+1]&&!tp[y+2]&&tp[y+3]&&!tp[y+4]){a++;y+=5;} }
      if(a>pa){ if(pa>=0) printf("EPOCH t=%ld a=%d\n",t,a); pa=a; f=hi+1; } }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    int w=W_[s][r];
    if(f>=0 && h>f && w!=r){ long d=h-f; hist[d>255?255:d]++; if(d>W && shown<40){ shown++; printf("t=%ld x-f=%ld hi-f=%ld hi-x=%ld state=%c\n",t,d,hi-f,hi-h,'A'+s);} }
    tp[h]=w; h+=MV[s][r]; s=NX[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(h<4||h>T-4){printf("overflow\n");return 1;}
  }
  for(int i=0;i<256;i++) if(hist[i]) printf("%d:%ld ",i,hist[i]); printf("\n");
  return 0;
}
