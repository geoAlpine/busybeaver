/* agDS_hyp.c -- agent DS, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Checks the two interface hypotheses of the front-gadget lemma (AGDS §3) on the plain TM from blank.
 * A front START is an END at f (E0, c(f+1)=c(f+2)=1) with first run k' in {4,6,8} and hi-f > 12; n0 = f+k'+1.
 * The front stays "active" from its START (after the END has left f) until the next END at f (in the data: the
 * k = 2 pair-closing END) or the next front START, whichever comes first.
 *   (LE)  every right move from f-1 onto f puts the head in state E;
 *   (RD0) every left move from n0 onto n0-1 puts the head in state D and leaves c(n0) = 0.
 *   (NSTART) every right move from n0-1 onto n0 puts the head in state E on c(n0) = 0 with c(n0+1) = 1 and
 *            c(n0+2..n0+3) != 00 (so the round at n0 is a CASCADE (101) or an END (11));
 *   (NCH) no chain step (C0 or F1) at a cell <= n0+4.
 *   (COV) every END with k = 2 and hi-e > 12 is the END at f of an active front (counted over the whole run).
 * Prints each violation (t, k', f-lo, hi-f, kind, state) up to MAXV, and a summary; also the number of left entries
 * and right returns seen, and the number of k=2 ENDs at f while active together with their right sides.
 * Usage: agDS_hyp STEPS [MAXV]
 */
#include <stdio.h>
#include <stdlib.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<20)
unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); long maxv=argc>2?atol(argv[2]):50;
  int h=T/2,s=0,lo=h,hi=h; long t; int f=-1,n0=0,act=0,kp=0; long nle=0,nrd=0,vle=0,vrd=0,nst=0,k2=0,k2bad=0,nent=0,vns=0,vch=0,vcov=0,nk2all=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    if(s==4&&r==0&&tp[h+1]&&tp[h+2]){ int k=0; while(tp[h+1+k]) k++;
      if((k==4||k==6||k==8) && hi-h>12){ f=h; n0=f+k+1; kp=k; act=1; nst++; }
      if(k==2 && hi-h>12 && !(act==2 && h==f)){ vcov++; if(vcov<=maxv) printf("COV-viol t=%ld e=%d hi-e=%d c(e+6)=%d\n",t,h-lo,hi-h,tp[h+6]); }
      if(k==2) nk2all++;
      if((k==4||k==6||k==8) && hi-h>12){ /* a new START: handled above */ }
      else if(act==2 && h==f && k==2){ k2++; if(!tp[h+6]) k2bad++; act=0; }
      else if(act==2 && h==f){ printf("other END at f: t=%ld k=%d\n",t,k); act=0; }
    }
    int ph=h, ws=s;
    tp[h]=Wr[s][r]; h+=M[s][r]; s=N[s][r]; (void)ws;
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(act==1){ if(ph==f&&h==f-1) act=2; continue; }
    if(act!=2) continue;
    if(ph==f-1&&h==f){ nle++; if(s!=4){ vle++; if(vle<=maxv) printf("LE-viol t=%ld k'=%d f=%d hi-f=%d state=%c\n",t+1,kp,f-lo,hi-f,"ABCDEF"[s]); } }
    if(ph==n0-1&&h==n0){ nent++; if(s!=4||tp[n0]!=0||!tp[n0+1]||(!tp[n0+2]&&!tp[n0+3])){ vns++; if(vns<=maxv) printf("NSTART-viol t=%ld k'=%d state=%c c(n0..n0+3)=%d%d%d%d\n",t+1,kp,"ABCDEF"[s],tp[n0],tp[n0+1],tp[n0+2],tp[n0+3]); } }
    if((ws==2&&r==0)||(ws==5&&r==1)){ if(ph<=n0+4){ vch++; if(vch<=maxv) printf("NCH-viol t=%ld k'=%d chain step at n0%+d\n",t+1,kp,ph-n0); } }
    if(ph==n0&&h==n0-1){ nrd++; if(s!=3||tp[n0]!=0){ vrd++; if(vrd<=maxv) printf("RD0-viol t=%ld k'=%d f=%d hi-f=%d state=%c c(n0)=%d\n",t+1,kp,f-lo,hi-f,"ABCDEF"[s],tp[n0]); } }
  }
  printf("SUMMARY steps=%ld frontstarts=%ld leftentries=%ld LEviol=%ld returns=%ld RD0viol=%ld k2_at_f=%ld k2_with_c6=0:%ld Nentries=%ld NSTARTviol=%ld NCHviol=%ld k2all=%ld COVviol=%ld\n",steps,nst,nle,vle,nrd,vrd,k2,k2bad,nent,vns,vch,nk2all,vcov);
  return 0;
}
