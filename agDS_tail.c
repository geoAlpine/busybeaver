/* agDS_tail.c -- agent DS, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Plain TM from blank.  Tail visits: a visit starts when the head steps (right move) onto cell w = hi-W
 * (hi = rightmost visited cell at that moment) and ends when the head steps left from w to w-1.
 * The window is [w, hi] (hi may grow during the visit).  For each visit prints one line
 *   t_entry  entry_state entry_read  content_at_entry  ->  exit_state(after the left step) content_at_exit  growth  steps  maxleft
 * where content is the window [w, hi_now] as 0/1.  The exit state is the state of the head at w-1 after the step,
 * and "lastsym" = the symbol written at w by that step is part of content.
 * Usage: agDS_tail STEPS W
 */
#include <stdio.h>
#include <stdlib.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<20)
unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); int W=atoi(argv[2]);
  int h=T/2,s=0,lo=h,hi=h; long t; int in=0,w=0,hi0=0; long te=0; char ent[4096];
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    int ps=s, ph=h;
    tp[h]=Wr[s][r]; h+=M[s][r]; s=N[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(!in && M[ps][r]==1 && h==hi-W && hi-W>lo){ in=1; w=h; hi0=hi; te=t+1;
      int n=0; for(int i=w;i<=hi;i++) ent[n++]=tp[i]?'1':'0'; ent[n]=0;
      printf("%ld %c%d %s -> ",te,"ABCDEF"[s],tp[h],ent); }
    else if(in && ph==w && h==w-1){ in=0;
      printf("%c ","ABCDEF"[s]); for(int i=w;i<=hi;i++) putchar(tp[i]?'1':'0');
      printf(" %d %ld\n",hi-hi0,t+1-te); }
  }
  if(in) printf("(open)\n");
  return 0;
}
