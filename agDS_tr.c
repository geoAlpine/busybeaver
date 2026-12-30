/* agDS_tr.c -- agent DS, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Plain TM from blank.  Prints the tape at selected macro events, as cells (head cell shown as _ / #),
 * positions relative to lo (leftmost visited cell).
 * Usage: agDS_tr STEPS FROM MODE [MAXOUT]
 *   MODE L : turns (D0 with c(p-1)=0) at p <= lo+1          (left-end visits)
 *   MODE E : ENDs (E0, c(j+1)=c(j+2)=1) whose first 1-run k is even
 *   MODE A : every END and every turn (use with a narrow FROM..STEPS range)
 *   MODE H : every round (E0) with hi-j <= 24
 */
#include <stdio.h>
#include <stdlib.h>
int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<20)
unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); long from=atol(argv[2]); char mode=argv[3][0];
  long maxout=argc>4?atol(argv[4]):100000; long nout=0;
  int h=T/2,s=0,lo=h,hi=h; long t;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(t>=from){
      char e=0; int k=0;
      if(s==3&&r==0&&tp[h-1]==0) e='T';
      if(s==4&&r==0){ if(tp[h+1]==0) e='C'; else if(tp[h+2]==1) e='N'; else if(tp[h+3]==1) e='K'; else e='B'; }
      if(e=='N'){ k=0; while(tp[h+1+k]) k++; }
      int pr=0;
      if(mode=='L'&&e=='T'&&h<=lo+1) pr=1;
      if(mode=='E'&&e=='N'&&k%2==0) pr=1;
      if(mode=='A'&&(e=='N'||e=='T')) pr=1;
      if(mode=='H'&&e&&e!='T'&&hi-h<=24) pr=1;
      if(pr){ printf("%ld %c%d %d %d ",t,e,k,h-lo,hi-h);
        for(int i=lo;i<=hi;i++) putchar(i==h?(tp[i]?'#':'_'):(tp[i]?'1':'0'));
        putchar('\n'); if(++nout>=maxout) return 0; }
    }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    tp[h]=W[s][r]; h+=M[s][r]; s=N[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
  }
  return 0;
}
