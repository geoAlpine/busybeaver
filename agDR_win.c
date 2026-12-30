/* agDR (agent DR, 2026-12-31), F06 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC. Build: gcc -O2. */
/* agent DR: from step FROM to TO, print every macro event (T turn, N/K/B/C rounds) whose position lies in [X0,X1] (relative to lo at time FROM... absolute index),
 * together with the window c(X0..X1). X given as offsets from hi at time FROM: X0=hi-A, X1=hi-B. */
#include <stdio.h>
#include <stdlib.h>
static const int W_[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
static unsigned char tp[T];
int main(int argc,char**argv){
  long from=atol(argv[1]), to=atol(argv[2]); int A=atoi(argv[3]), B=atoi(argv[4]);
  long h=T/2,lo=h,hi=h,t,x0=0,x1=0; int s=0;
  for(t=0;t<to;t++){
    int r=tp[h];
    if(t==from){ x0=hi-A; x1=hi-B; }
    if(t>=from && h>=x0-1 && h<=x1){
      char e=0;
      if(s==3&&r==0&&tp[h-1]==0) e='T';
      if(s==4&&r==0){ if(tp[h+1]==0) e='C'; else if(tp[h+2]==1) e='N'; else if(tp[h+3]==1) e='K'; else e='B'; }
      if(e){ printf("%ld %c %ld ",t,e,h-x0); for(long i=x0;i<=x1;i++) putchar(i==h?'_':(tp[i]?'1':'0')); putchar('\n'); }
    }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    tp[h]=W_[s][r]; h+=MV[s][r]; s=NX[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
  }
  return 0;
}
