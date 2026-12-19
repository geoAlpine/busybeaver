/* agBH_run1.c -- agent BH. Machine #1 from blank, T steps (env T).  After every write of a 1, measures the run of 1s
 * through the written cell; prints the maximum run ever and the first times each run length >= 4 is reached. */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<27)
static unsigned char tp[NT];
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000");
  long h=NT/2; int q=0; int maxrun=0; long long n4=0;
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT %lld\n",t); return 2; }
    int w=W[q][r]; tp[h]=w;
    if(w==1&&r==0){ long a=h,b=h; while(tp[a-1]) a--; while(tp[b+1]) b++; int run=b-a+1;
      if(run>=4) n4++; if(run>maxrun){ maxrun=run; printf("run %d first at t=%lld (state %c wrote)\n",run,t,"ABCDEF"[q]); } }
    h+=M[q][r]; q=Nx[q][r]; if(h<2||h>NT-3){ puts("tape"); return 3; }
  }
  printf("T=%lld maxrun %d  runs>=4 created %lld\n",T,maxrun,n4); return 0; }
