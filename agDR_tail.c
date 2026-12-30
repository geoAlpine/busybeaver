/* agDR (agent DR, 2026-12-31), F06 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC. Build: gcc -O2. */
/* agent DR: right-end tail census. At every E0 (round start) at e >= hi-W, print hi-e, round type, and suffix c(hi-W..hi) */
#include <stdio.h>
#include <stdlib.h>
static const int W_[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
static unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); int W=atoi(argv[2]); long from=argc>3?atol(argv[3]):0;
  long h=T/2,lo=h,hi=h,t; int s=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(t>=from && s==4&&r==0&&h>=hi-W){
      char e; if(!tp[h+1]) e='C'; else if(tp[h+2]) e='N'; else if(tp[h+3]) e='K'; else e='B';
      printf("%ld %ld %c ",t,hi-h,e); for(long i=hi-W;i<=hi+1;i++) putchar(i==h?'_':(tp[i]?'1':'0')); putchar('\n');
    }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    tp[h]=W_[s][r]; h+=MV[s][r]; s=NX[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(h<4||h>T-4){printf("overflow\n");return 1;}
  }
  return 0;
}
