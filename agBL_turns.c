/* agBL_turns.c -- agent BL. Machine #1. Blank run; between steps T0 and T1 print every right-to-left turn far enough
 * right (pos >= PMIN): time, cell, state after the turn, and the raw cells [pos-L, pos+R] (head cell marked).
 *   T0=.. T1=.. PMIN=.. L=.. R=.. ./_build/agBL_turns    (cells are absolute: blank start at 1<<25) */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT];
int main(void){ long long T0=atoll(getenv("T0")), T1=atoll(getenv("T1")); long PMIN=atol(getenv("PMIN")); int L=getenv("L")?atoi(getenv("L")):30, R=getenv("R")?atoi(getenv("R")):30;
  long h=NT/2; int q=0, lastmv=0;
  for(long long t=0;t<=T1;t++){ int r=tp[h]; if(Nx[q][r]<0){ printf("HALT %lld\n",t); return 0; }
    int mv=M[q][r]; int turn = (lastmv>0 && mv<0);
    if(turn && t>=T0 && h>=PMIN){ printf("t=%lld pos=%ld %c%d ",t,h,'A'+q,r); for(long u=h-L;u<=h+R;u++){ if(u==h) putchar('['); putchar('0'+tp[u]); if(u==h) putchar(']'); } puts(""); }
    tp[h]=W[q][r]; h+=mv; q=Nx[q][r]; lastmv=mv; }
  return 0; }
