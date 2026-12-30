/* agDP_ev.c -- agent DP, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Plain TM from blank; prints macro events from step FROM on:
 *   T p : D reads 0 at p with c(p-1)=0 (a TURN);  N/K/B/C j : E reads 0 at j and the round is END/CASCADE/BOUNCE/CHAIN.
 * Positions are relative to the leftmost visited cell. SHOW=1 also prints the tape (head cell as _ or #).
 * Usage: agDP_ev STEPS FROM [SHOW]
 */
#include <stdio.h>
#include <stdlib.h>
int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<20)
unsigned char tp[T];
// print macro events: turn (D0 with c(p-1)=0), E0 round type
int main(int argc,char**argv){
  long steps=atol(argv[1]); long from=atol(argv[2]); int show=argc>3?atoi(argv[3]):0;
  int h=T/2,s=0,lo=h,hi=h; long t;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(t>=from){
      char e=0;
      if(s==3&&r==0&&tp[h-1]==0) e='T';
      if(s==4&&r==0){ if(tp[h+1]==0) e='C'; else if(tp[h+2]==1) e='N'; else if(tp[h+3]==1) e='K'; else e='B'; }
      if(e){ printf("%ld %c %d",t,e,h-lo); if(show){printf(" ");for(int i=lo;i<=hi;i++) putchar(i==h?(tp[i]?'#':'_'):(tp[i]?'1':'0'));} printf("\n");}
    }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    tp[h]=W[s][r]; h+=M[s][r]; s=N[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
  }
}
