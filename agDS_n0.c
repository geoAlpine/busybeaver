/* agDS_n0.c -- agent DS, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Front gadget boundary trace.  A front event is an END (E0, c(e+1)=c(e+2)=1) with even first run k' and hi-e > 12;
 * let f = e and n0 = f+k'+1 (the first zero after the run).  From the front event until the head next steps left
 * from f to f-1 AFTER having been right of f (i.e. the end of visit V1), every crossing of the boundary between
 * n0-1 and n0 is logged:
 *    >S x   : head steps right from n0-1 to n0, now in state S, cell n0 holds x
 *    <S x   : head steps left from n0 to n0-1, now in state S, cell n0 holds x (after the write)
 * The line ends with the content f..f+12 at the end of V1 and the visit count.
 * Output per front event:  t k' f hi-f | crossings | content
 * (act=1: the END itself is still running; tracking starts when it leaves f to the left.)
 * FULL=1: track from each front event until the next one, also logging left entries onto f as  L<state>.
 * Usage: agDS_n0 STEPS [FROM [FULL]]
 */
#include <stdio.h>
#include <stdlib.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<20)
unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); long from=argc>2?atol(argv[2]):0; int full=argc>3?atoi(argv[3]):0;
  int h=T/2,s=0,lo=h,hi=h; long t; int f=-1,n0=0,act=0,wasin=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    if(s==4&&r==0&&tp[h+1]&&tp[h+2]&&(act==2||!act||full)){ int k=0; while(tp[h+1+k]) k++;
      if(k%2==0 && hi-h>12 && t>=from && (!act || (full && act==2))){ if(act) printf(" | next\n"); f=h; n0=f+k+1; act=1; wasin=0; printf("%ld %d %d %d |",t,k,f-lo,hi-f); } }
    int ph=h;
    tp[h]=Wr[s][r]; h+=M[s][r]; s=N[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(!act) continue;
    if(act==1){ if(ph==f&&h==f-1) act=2; continue; }
    if(h>f) wasin=1;
    if(ph==n0-1&&h==n0) printf(" >%c%d","ABCDEF"[s],tp[n0]);
    if(ph==n0&&h==n0-1) printf(" <%c%d","ABCDEF"[s],tp[n0]);
    if(full && ph==f-1 && h==f) printf(" L%c","ABCDEF"[s]);
    if(!full && wasin && ph==f && h==f-1){ act=0; printf(" | "); for(int i=0;i<=12;i++) putchar('0'+tp[f+i]); putchar('\n'); }
  }
  return 0;
}
