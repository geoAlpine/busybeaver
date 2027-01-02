/* tmq START TARGET MAXSTEPS : plain F08 TM from START (cells, [x] = head, state C); reports the first step s >= 1 at which the
   state is C, the head is at TARGET's head and every cell of the window equals TARGET (cells outside both strings must be 0). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 100000
static unsigned char c[N], g[N];
static long load(const char*T, unsigned char*a, long base, long*h){ long k=0; for(const char*q=T;*q;q++){ if(*q=='['){*h=base+k;continue;} if(*q==']'||*q==' ') continue; a[base+k]=*q-'0'; k++; } return k; }
int main(int argc,char**argv){ long hs=-1, ht=-1, B=N/2; long ks=load(argv[1],c,B,&hs); long ds=hs-B; long kt=load(argv[2],g,0,&ht);
  /* align: the target's head cell sits at the start head + OFF (env OFF) */
  long off=getenv("OFF")?atol(getenv("OFF")):0; long tb=hs+off-ht; static unsigned char G[N]; for(long i=0;i<kt;i++) G[tb+i]=g[i];
  long mx=atol(argv[3]); long lo=B<tb?B:tb, hi=(B+ks>tb+kt?B+ks:tb+kt); int st=2; long h=hs; (void)ds;
  int W[6][2]={{1,0},{1,1},{1,1},{-1,1},{0,1},{1,0}}; int M[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}}; int S[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
  for(long s=1;s<=mx;s++){ int r=c[h]; if(st==3&&r==0){ printf("HALT %ld\n",s); return 0; } c[h]=W[st][r]; h+=M[st][r]; st=S[st][r];
    if(h<=5||h>=N-5){ printf("OOB\n"); return 0; } if(h<lo)lo=h; if(h>hi)hi=h;
    if(st==2 && h==hs+off){ int ok=1; for(long i=lo-2;i<=hi+2&&ok;i++) if(c[i]!=G[i]) ok=0; if(ok){ printf("MATCH %ld\n",s); return 0; } } }
  printf("NOMATCH\n"); return 0; }
