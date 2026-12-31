/* agFC_tm.c (agent FC, 2026-12-31): plain F08 TM; checks the checkpoint file written by agFC_m08.
 *   agFC_tm FILE [MAXREC]  : for each record (t, key) in FILE (t increasing), runs the TM to time t and compares the
 *                            key (incremental polynomial hash of the whole tape, xor state and head; same formula as
 *                            agFC_m08.c, same origin).  Prints the number of matches and the first mismatch.
 *   agFC_tm - T            : counts E0 steps and K steps (E0 with 0 to the right) up to T.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64;
#define NW (1<<22)
#define ORG (NW/2)
static unsigned char c[NW]; static u64 pw[NW], H;
/* 1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB, states A..F = 0..5 */
static const int WR[6][2]={{1,0},{1,1},{1,1},{-1,1},{0,1},{1,0}};
static const int MV[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}};
static const int NX[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
static u64 key(int st,long h){ return H ^ ((u64)st*0x9E3779B97F4A7C15ull) ^ ((u64)h*0xC2B2AE3D27D4EB4Full); }
int main(int argc,char**argv){
  pw[0]=1; for(long i=1;i<NW;i++) pw[i]=pw[i-1]*0x100000001B3ull;
  int st=0; long h=ORG; u64 t=0;
  if(!strcmp(argv[1],"-")){
    u64 T=strtoull(argv[2],0,10), e0=0,k=0;
    for(;t<T;t++){ int r=c[h]; if(st==4&&!r){ e0++; if(!c[h+1]) k++; } if(NX[st][r]<0){printf("HALT %llu\n",t);return 0;}
      c[h]=WR[st][r]; h+=MV[st][r]; st=NX[st][r]; }
    printf("T %llu E0 %llu K %llu\n",T,e0,k); return 0;
  }
  FILE*f=fopen(argv[1],"rb"); u64 MAXR = argc>2? strtoull(argv[2],0,10) : ~0ull; u64 r[3], n=0, bad=0;
  while(n<MAXR && fread(r,8,3,f)==3){
    if(r[1]){ printf("t beyond 2^64, stop\n"); break; }
    while(t<r[0]){ int x=c[h]; if(NX[st][x]<0){ printf("HALT %llu\n",t); return 0; }
      int w=WR[st][x]; if(w!=x){ if(w) H+=pw[h]; else H-=pw[h]; c[h]=w; } h+=MV[st][x]; st=NX[st][x]; t++;
      if(h<1||h>=NW-1){printf("OOB\n");return 1;} }
    if(t!=r[0]){ printf("time order error at record %llu\n",n); return 1; }
    if(key(st,h)!=r[2]){ if(!bad) printf("FIRST MISMATCH record %llu t=%llu state %c head %ld\n",n,t,'A'+st,h-ORG); bad++; }
    n++;
  }
  printf("records %llu mismatches %llu last_t %llu\n",n,bad,t);
  return 0;
}
