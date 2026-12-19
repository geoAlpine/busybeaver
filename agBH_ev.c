/* agBH_ev.c -- agent BH. Machine #1 from blank, T steps.  Counts the local events EV1-EV3 of agBH_kloc on the real run
 * (configurations, at every step), and prints the first few with context. */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<27)
static unsigned char tp[NT];
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000"); long h=NT/2; int q=0; long long ev[4]={0}; int pr=0;
  for(long long t=0;t<T;t++){ int r=tp[h]; if(Nx[q][r]<0){ printf("HALT %lld\n",t); return 2; }
    unsigned char *c=tp+h; int e=0;
    if(q==4&&c[0]==0&&c[1]&&c[2]&&c[3]&&c[4]&&c[5]) e=1;
    else if(q==1&&c[0]&&c[1]&&c[2]&&c[3]&&c[4]) e=2;
    if(q==1&&c[-1]&&c[0]&&c[1]&&c[2]&&!c[3]&&!c[4]&&!c[5]) e=3;
    if(e){ ev[e]++; if(pr<12){ pr++; printf("EV%d t=%lld: ",e,t); for(int i=-15;i<25;i++){ if(i==0) putchar('['); putchar('0'+c[i]); if(i==0) putchar(']'); } puts(""); } }
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r]; if(h<2||h>NT-3){ puts("tape"); return 3; } }
  printf("T=%lld EV1 %lld EV2 %lld EV3 %lld\n",T,ev[1],ev[2],ev[3]); return 0; }
