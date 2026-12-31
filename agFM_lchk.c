/* agFM_lchk.c (agent FM): plain F08 TM; checks Lemma L at every step locally and by a full scan every 2^16 steps:
   no two adjacent 0s strictly left of the head with a 1 further left. */
#include <stdio.h>
#include <stdlib.h>
#define NW (1<<24)
static unsigned char c[NW];
int main(int argc,char**argv){
  long long T=atoll(argv[1]); long h=NW/2, lo=h, hi=h; int st=0; /* A..F = 0..5 */
  /* table: wr, mv(+1 R,-1 L), next ; D0 halt */
  int W[6][2]={{1,0},{1,1},{1,1},{0,1},{0,1},{1,0}}, M[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}}, N[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
  long long bad=0, scans=0;
  for(long long t=0;t<T;t++){
    int r=c[h]; if(N[st][r]<0){ printf("HALT t=%lld\n",t); return 0; }
    int w=W[st][r], m=M[st][r]; c[h]=w; int ns=N[st][r];
    if(m>0 && w==0 && !c[h-1]){ /* new pair (h-1,h) strictly left of new head: need no 1 left of h-1 */
      long i; for(i=h-2;i>=lo;i--) if(c[i]) break; if(i>=lo){ bad++; if(bad<5) printf("LOCALBAD t=%lld st=%d\n",t,st);} }
    h+=m; st=ns; if(h<lo)lo=h; if(h>hi)hi=h;
    if(h<10||h>NW-10){ printf("TAPE\n"); break; }
    if((t&0xFFFF)==0){ scans++; long f=-1; for(long i=lo;i<h;i++) if(c[i]){ f=i; break; }
      if(f>=0) for(long i=f;i+1<h;i++) if(!c[i]&&!c[i+1]){ bad++; if(bad<5) printf("SCANBAD t=%lld\n",t); break; } }
  }
  printf("T=%lld bad=%lld scans=%lld width=%ld\n",T,bad,scans,hi-lo+1); return 0; }
