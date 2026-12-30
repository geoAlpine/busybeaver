/* agDS_front.c -- agent DS, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Plain TM from blank.  Front events = ENDs (E0, c(e+1)=c(e+2)=1) with even first run k and hi-e > 12.
 * After each front event at f (until the next front event), logs every VISIT to cells >= f:
 * a visit starts when the head steps right onto f and ends when it steps left from f to f-1.
 * For each visit prints:  V t entry_state(at f) content(f..f+L-1) maxreach steps exitstate kEND-list
 * where kEND-list lists the ENDs inside the visit as k@offset.
 * Front events are printed as  F t k f hi-f content(f..f+L-1).
 * Usage: agDS_front STEPS L [FROM]
 */
#include <stdio.h>
#include <stdlib.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<20)
unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); int L=atoi(argv[2]); long from=argc>3?atol(argv[3]):0;
  int h=T/2,s=0,lo=h,hi=h; long t; int f=-1, in=0, mr=0; long te=0; char ends[2000]; int el=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    if(s==4&&r==0&&tp[h+1]&&tp[h+2]){ int k=0; while(tp[h+1+k]) k++;
      if(in && el<1900) el+=sprintf(ends+el," %d@%d",k,h-f);
      if(k%2==0 && hi-h>12 && !in){ f=h; if(t>=from){ printf("F %ld %d %d %d ",t,k,f-lo,hi-f); for(int i=0;i<L;i++) putchar('0'+tp[f+i]); putchar('\n'); } }
      else if(k%2==0 && hi-h>12 && in && t>=from) printf("# front event inside a visit t=%ld k=%d at %d\n",t,k,h-f);
    }
    int ps=s, ph=h;
    tp[h]=Wr[s][r]; h+=M[s][r]; s=N[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(f<0) continue;
    if(!in && h==f && M[ps][r]==1){ in=1; te=t+1; mr=0; el=0; ends[0]=0;
      if(t>=from){ printf("V %ld %c ",t+1,"ABCDEF"[s]); for(int i=0;i<L;i++) putchar('0'+tp[f+i]); } }
    else if(in){ if(h-f>mr) mr=h-f;
      if(ph==f && h==f-1){ in=0; if(t>=from) printf(" %d %ld %c%s\n",mr,t+1-te,"ABCDEF"[s],ends); } }
  }
  return 0;
}
