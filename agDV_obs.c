/* agDV_obs.c -- agent DV, 2026-12-31.  F06 plain TM from blank.  Observations for the tower theorem (AGDV §3-§4).
 * Core start (left entry onto b): E0 at b, c(b+1)=1, and at least 6 pairs (00|11) end at b-1 (the counter C).  At each core start,
 * parse [b, ...) into even tokens  0 1 0 1^(2k+1)  /  0 1^(2k+3)  (k = 0..3);  z = the first cell that does not begin
 * an even token (the "bottom").  Until the next core start, check the bottom contract at z:
 *   every left move from z onto z-1 ends in state D with c(z) = 0;  every right move onto z is in state E with c(z)=0.
 * At every front START (END at f, first run k' in {4,6,8}, hi-f > 12; AGDS §3.1) report f - z.
 * Usage: agDV_obs STEPS [VERBOSE [FROM]]   (core starts are taken only from step FROM on)
 */
#include <stdio.h>
#include <stdlib.h>
int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]); int verb=argc>2?atoi(argv[2]):0; long from=argc>3?atol(argv[3]):0;
  int h=T/2,s=0,lo=h,hi=h; long t; int z=-1, b=-1, ntok=0;
  long cores=0, rin=0, rin_bad=0, lout=0, lout_bad=0, starts=0; long fz[64]={0};
  long ntN[16]={0}; long first=-1; int valid=0, cleft=0; long e0[3]={0}, k2[3]={0}, tinv=0, ovf=0;
  /* class 0: valid segment, cell in [b,z-1] (covered by Theorem TW); 1: valid segment, cell >= z (bottom) or < b; 2: invalid time */
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0){
      { int c = !valid?2 : (h>=b&&h<z)?0:1; e0[c]++; if(tp[h+1]&&tp[h+2]&&!tp[h+3]) k2[c]++; }
      int ok = tp[h+1]==1;   /* a token starts at h */
      int dd=0; if(ok) while(h-2-2*dd>=lo && tp[h-2-2*dd]==tp[h-1-2*dd]) dd++;
      if(ok&&t>=from&&dd>=6){   /* left entry onto b: C = (00|11)^dd ends at b-1 (dd >= 6; left of a token inside the tower there are at most 4 equal pairs) */
        cores++; if(first<0) first=t; b=h;
        int p=h; ntok=0;
        for(;;){ if(p>hi||tp[p]!=0||!tp[p+1]) break;
          int r1=0; while(tp[p+1+r1]) r1++;
          if(r1>=3&&(r1&1)&&r1<=9){ p+=1+r1; ntok++; continue; }
          if(r1==1){ int r2=0; while(tp[p+3+r2]) r2++; if((r2&1)&&r2<=7&&p+3+r2<=hi+1){ p+=3+r2; ntok++; continue; } }
          break; }
        z=p; valid=1;
        { int d=0; while(h-2-2*d-2>=lo && tp[h-2-2*d-2]==tp[h-2-2*d-1]) d++; cleft=h-2-2*d; }   /* C = (00|11)^(d+1) on [cleft, b-1] */
      }
      if(tp[h+1]&&tp[h+2]){ int k=0; while(tp[h+1+k]) k++; if((k==4||k==6||k==8)&&hi-h>12){ starts++; int n0=h+k+1, q=n0, nt=0;
          for(;;){ if(q>hi||tp[q]!=0||!tp[q+1]) break; int r1=0; while(tp[q+1+r1]) r1++;
            if(r1>=3&&(r1&1)&&r1<=9){ q+=1+r1; nt++; continue; }
            if(r1==1){ int r2=0; while(tp[q+3+r2]) r2++; if((r2&1)&&r2<=7&&q+3+r2<=hi+1){ q+=3+r2; nt++; continue; } }
            break; }
          if(nt<16) ntN[nt]++; if(verb) printf("  N: tokens %d, hi - zN = %d\n",nt,hi-q);
          int d=h-z; if(d<-31)d=-31; if(d>31)d=31; fz[d+32]++;
          if(verb) printf("START t=%ld f-b=%d f-z=%d k'=%d hi-f=%d ntok=%d\n",t,h-b,h-z,k,hi-h,ntok); } }
    }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    int nh=h+M[s][r]; int ns=N[s][r]; tp[h]=W[s][r];
    if(z>=0){
      if(h==z&&nh==z-1){ lout++; if(!(ns==3&&tp[z]==0)){ lout_bad++; valid=0; if(verb>1) printf("Lbad t=%ld state %c c(z)=%d\n",t,"ABCDEF"[ns],tp[z]); } }
      if(h==z-1&&nh==z){ rin++; if(!(ns==4&&tp[z]==0)){ rin_bad++; valid=0; if(verb>1) printf("Rbad t=%ld state %c c(z)=%d\n",t,"ABCDEF"[ns],tp[z]); } }
    }
    if(valid&&nh<cleft){ valid=0; ovf++; }
    if(!valid) tinv++;
    h=nh; s=ns;
    if(h<lo)lo=h; if(h>hi)hi=h;
  }
  printf("first core start t=%ld, core starts %ld\n",first,cores);
  printf("bottom contract: right moves onto z %ld (bad %ld); left moves off z %ld (bad %ld)\n",rin,rin_bad,lout,lout_bad);
  printf("C overflows (head left of C while valid) %ld; steps outside valid segments %ld\n",ovf,tinv);
  printf("E0 steps: covered %ld, bottom/outside %ld, invalid time %ld;  k=2 ENDs: covered %ld, bottom/outside %ld, invalid time %ld\n",e0[0],e0[1],e0[2],k2[0],k2[1],k2[2]);
  printf("N = [n0,zN) token counts at front STARTs:"); for(int i=0;i<16;i++) if(ntN[i]) printf(" %d:%ld",i,ntN[i]); printf("\n");
  printf("front STARTs %ld; f - z histogram:",starts); for(int i=0;i<64;i++) if(fz[i]) printf(" %d:%ld",i-32,fz[i]); printf("\n");
  return 0;
}
