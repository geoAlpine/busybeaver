/* agBV_turn.c (2026-12-20, agent BV): stand-alone simulator of one TURN of the E1 excursion, written from the machine table.
 * Tape: 1000 (the swept tail of the previous token) at cells o..o+3, then the stdin word X, then blank; state A at o+4.
 * Runs until the head leaves left of o (LEFT), or is at o in state C with 1011 at o..o+3 (K = interface K of AGBT), or
 * halts (HALT), or cap (argv[1]).  Prints result, state, steps, the farthest cell read (index into X).  Env PT=1 prints the tape. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const int WR[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define N (1<<22)
static unsigned char t[N+16]; static char ln[1<<20];
int main(int ac,char**av){ long cap=ac>1?atol(av[1]):100000000; int pt=getenv("PT")!=0;
 while(fgets(ln,sizeof ln,stdin)){ long L=strcspn(ln,"\r\n"); ln[L]=0; memset(t,0,N); long o=8;
  t[o]=1;t[o+1]=0;t[o+2]=0;t[o+3]=0; for(long i=0;i<L;i++) t[o+4+i]=ln[i]-'0';
  long h=o+4; int q=0; long s; long mx=h; const char*res="CAP";
  for(s=0;s<cap;s++){ if(h<o){res="LEFT";break;}
   if(h==o && q==2 && t[o]==1 && t[o+1]==0 && t[o+2]==1 && t[o+3]==1){res="K";break;}
   int r=t[h]; if(NX[q][r]<0){res="HALT";break;} t[h]=WR[q][r]; h+=MV[q][r]; q=NX[q][r]; if(h>mx)mx=h; if(h>=N){res="FAR";break;}}
  printf("%s st=%c s=%ld read=%ld (X len %ld)",res,"ABCDEF"[q],s,mx-o-4,L);
  if(pt){printf(" T=");for(long u=o;u<=mx+1;u++){ if(u==h)putchar('[');putchar('0'+t[u]); if(u==h)putchar(']');}}
  printf("\n");}
}
