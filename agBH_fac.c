/* agBH_fac.c -- agent BH. Machine #1 from blank, T steps (env T), tape sampled every S steps (env S, default 9973).
 * Records: (1) the longest run of 1s ever seen on a sampled tape; (2) for every occurrence of 1111 on a sampled tape,
 * whether the tape to its right is (with 1111 at p..p+3):  "R0"  = 0 (111 0)^m 1 $ ... i.e. p-1..: 0 1111 (0111)^m 01 $
 * (the F-tail), or other; other occurrences are printed (first 30) with their context, and the head position/state. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT];
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000"); long long S=atoll(getenv("S")?getenv("S"):"9973");
  long h=NT/2, lo=h, hi=h; int q=0; int maxrun=0; long ftail=0, other=0, samples=0; int npr=0;
  for(long long t=0;t<T;t++){
    if(t%S==0){ samples++; int run=0;
      for(long u=lo;u<=hi+1;u++){ if(tp[u]){ run++; if(run>maxrun) maxrun=run; } else run=0; }
      for(long p=lo;p+3<=hi;p++) if(tp[p]&&tp[p+1]&&tp[p+2]&&tp[p+3]&&!tp[p-1]){
        /* test p+4.. = (0111)^m 01 then blank to hi */
        long u=p+4; while(u+3<=hi+3 && tp[u]==0&&tp[u+1]==1&&tp[u+2]==1&&tp[u+3]==1) u+=4;
        int ok = tp[u]==0&&tp[u+1]==1; if(ok) for(long z=u+2;z<=hi+1;z++) if(tp[z]){ ok=0; break; }
        if(ok) ftail++; else { other++; if(npr<30){ npr++; printf("t=%lld head=%ld state=%c p=%ld: ",t,h-p,"ABCDEF"[q],p-lo);
            for(long z=p-12;z<p+40&&z<=hi+1;z++){ if(z==p) putchar('['); putchar('0'+tp[z]); if(z==p+3) putchar(']'); } puts(""); } } }
    }
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT %lld\n",t); return 2; }
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r]; if(h>hi) hi=h; if(h<lo) lo=h; if(h<2||h>NT-3){ puts("tape"); return 3; }
  }
  printf("samples %ld maxrun1 %d  1111-occurrences: Ftail %ld other %ld\n",samples,maxrun,ftail,other);
  return 0; }
