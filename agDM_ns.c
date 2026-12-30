/* agDM_ns.c (agent DM): F06 from blank, N steps. Counts D0 steps at z whose left context is
 *   S1(n): c(z-n-5..z-1) = 1 0 1^n 0 1 1        (forward: creates 0 1^n 0 1 1 0 strictly right, Theorem DM)
 *   S0(m): c(z-m-8..z-1) = 1 0 1^m 0 0 1 0 1 1   (n = m+3; forward: creates 0 1^n 0 1 0 0 strictly right)
 * for every n (resp. m), by parity, and checks the forward claim: G-window present 9 resp. 21 steps later. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u<<20)
static const char *M="1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC";
static int wr[6][2],mv[6][2],nx[6][2]; static uint8_t tp[TAPE];
static long s1[80], s0[80]; static uint64_t pend_t=0; static int pend_n=-1, pend_x=0; static long fwd_ok=0, fwd_bad=0;
int main(int argc,char**argv){
  for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*p=M+q*7+r*3; if(p[0]=='-'){nx[q][r]=-1;continue;} wr[q][r]=p[0]-'0';mv[q][r]=p[1]=='R'?1:-1;nx[q][r]=p[2]-'A';}
  uint64_t N=strtoull(argv[1],0,10); int64_t h=TAPE/2; int q=0; long d0=0, ctx011=0;
  for(uint64_t t=0;t<N;t++){ int r=tp[h];
    if(q==3&&r==0){ d0++;
      if(tp[h-1]==1&&tp[h-2]==1&&tp[h-3]==0){ ctx011++;
        /* S1: going left from h-4: run of 1s of length n, then 0 at h-n-4, then 1 at h-n-5 */
        int n=0; int64_t y=h-4; while(tp[y]==1&&n<70){n++;y--;}
        if(tp[y]==0&&tp[y-1]==1&&n<70){ s1[n]++; if(n>=2&&pend_n<0){pend_n=n;pend_x=1;pend_t=t+n+6;} }
        /* S0: c(h-4)=1, c(h-5)=0, c(h-6)=0, then 1^m, then 0, then 1 */
        if(tp[h-4]==1&&tp[h-5]==0&&tp[h-6]==0){ int m=0; y=h-7; while(tp[y]==1&&m<70){m++;y--;} if(tp[y]==0&&tp[y-1]==1&&m<70){ s0[m]++; if(m>=1&&pend_n<0){pend_n=m+3;pend_x=0;pend_t=t+m+3+14;} } } } }
    tp[h]=wr[q][r]; h+=mv[q][r]; q=nx[q][r];
    if(pend_n>=0&&t+1==pend_t){ int ok=(q==3)&&tp[h+1]==0; for(int i=0;i<pend_n;i++) ok&=tp[h+2+i]==1; ok&=tp[h+pend_n+2]==0&&tp[h+pend_n+3]==1&&tp[h+pend_n+4]==pend_x&&tp[h+pend_n+5]==0; if(ok)fwd_ok++; else fwd_bad++; pend_n=-1; } }
  printf("forward check (state D, window 0 1^n 0 1 x 0 at h+1 after n+6 / n+14 steps): ok %ld bad %ld\n",fwd_ok,fwd_bad);
  printf("D0 steps %ld, with left context 011: %ld\n",d0,ctx011);
  for(int n=0;n<70;n++) if(s1[n]) printf("S1 n=%d (%s): %ld\n",n,n%2?"odd":"even",s1[n]);
  for(int m=0;m<70;m++) if(s0[m]) printf("S0 m=%d (n=m+3 %s): %ld\n",m,(m+3)%2?"odd":"even",s0[m]);
  return 0;}
