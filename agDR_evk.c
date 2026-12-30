/* agDR (agent DR, 2026-12-31), F06 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC. Build: gcc -O2. */
/* agent DR: list every END (E0 at e, c(e+1)=c(e+2)=1) whose first 1-run k is even: t, e-lo, hi-e, k, window c(e-L..e+R) */
#include <stdio.h>
#include <stdlib.h>
static const int W_[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
static unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); int L=atoi(argv[2]), R=atoi(argv[3]);
  long h=T/2,lo=h,hi=h,t; int s=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0&&tp[h+1]&&tp[h+2]){
      long k=0; while(tp[h+1+k]) k++;
      if(!(k&1)){ printf("%ld %ld %ld %ld ",t,h-T/2,hi-h,k); for(long i=h-L;i<=h+R;i++) putchar(i==h?'_':(i<lo||i>hi?'.':(tp[i]?'1':'0'))); putchar('\n'); }
    }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    tp[h]=W_[s][r]; h+=MV[s][r]; s=NX[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(h<4||h>T-4){printf("overflow\n");return 1;}
  }
  return 0;
}
