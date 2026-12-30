/* agDP_q.c -- agent DP, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Tests property (Q) on the run from blank (plain TM, one step at a time).
 * At every END (state E reads 0 at e, c(e+1)=c(e+2)=1) let k = length of the 1-run starting at e+1,
 * z1 = e+k+1 its closing 0, and let the zeros right of z1 be z1<z2<... (cells up to hi+2; blank = 0).
 * The first "parity switch" is the first i with z_{i+1}-z_i odd; tau = z_i (the last zero before it).
 * (Q): if k is even, then tau >= hi-10 (the switch lies in the right-end tail).
 * Prints: number of ENDs by parity of k; for even k the histogram of k, of hi-tau and of tau-z1;
 * the number of (Q) violations; and for odd k the histogram of the switch index i (as a contrast).
 * Usage: agDP_q STEPS
 */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
static unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]);
  long h=T/2,lo=h,hi=h,t; int s=0;
  long tot[2]={0}, kh[64]={0}, hh[64]={0}, dz[256]={0}, viol=0, oddsw[64]={0}, mindz=1<<30;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0&&tp[h+1]&&tp[h+2]){
      long k=0; while(tp[h+1+k]) k++;
      long z1=h+1+k, prev=z1, tau=-1; int idx=1, sw=-1;
      for(long i=z1+1;i<=hi+2;i++) if(!tp[i]){ if((i-prev)&1){ tau=prev; sw=idx; break;} prev=i; idx++; }
      if(tau<0) tau=hi+2;
      int kp=k&1; tot[kp]++;
      if(!kp){
        kh[k<63?k:63]++; long a=hi-tau; hh[a<0?0:(a>63?63:a)]++;
        long d=tau-z1; dz[d>255?255:d]++; if(k==2 && d<mindz) mindz=d;
        if(tau<hi-10){ viol++; if(viol<20) printf("VIOLATION t=%ld e=hi-%ld k=%ld tau=hi-%ld\n",t,hi-h,k,hi-tau); }
      } else if(tau<hi-10) oddsw[sw<63?sw:63]++; else oddsw[0]++;
    }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    tp[h]=W[s][r]; h+=MV[s][r]; s=NX[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(h<4||h>T-4){printf("tape overflow\n");return 1;}
  }
  printf("steps=%ld ENDs: k odd %ld, k even %ld; (Q) violations %ld\n",steps,tot[1],tot[0],viol);
  printf("even k, k:"); for(int i=0;i<64;i++) if(kh[i]) printf(" %d:%ld",i,kh[i]); printf("\n");
  printf("even k, hi-tau:"); for(int i=0;i<64;i++) if(hh[i]) printf(" %d:%ld",i,hh[i]); printf("\n");
  printf("even k, tau-z1:"); for(int i=0;i<256;i++) if(dz[i]) printf(" %d:%ld",i,dz[i]); printf("\n");
  printf("k=2: min tau-z1 = %ld\n",mindz);
  printf("odd k, index of first switch before the tail (0 = none):"); for(int i=0;i<64;i++) if(oddsw[i]) printf(" %d:%ld",i,oddsw[i]); printf("\n");
  return 0;
}
