/* agDF_lv.c (agent DF, 2026-12-20): F15 from a given tape (blank left; head at x=0 in state A reading 0).
 * Usage: agDF_lv TAPE01 K MAXSTEPS : run until the next K "left visits" (A0 at the leftmost visited cell); print the
 * steps since the previous visit and the tape after the 2 marker cells as run lengths (a = 1-run, . = 0-run). */
/* start: blank left, head at x=0 state A reading 0, tape from x=0 given as 0/1 string.
   run until the next A0 at the leftmost visited cell (new left visit); print the tape from that cell (marker = first 2 cells) and steps.
   repeat K times. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u<<22)
static int wr[6][2],mv[6][2],nx[6][2];
int main(int argc,char**argv){
 const char*s="1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF"; const char*init=argv[1]; int K=atoi(argv[2]); uint64_t maxs=strtoull(argv[3],0,10);
 for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*p=s+q*7+r*3; if(p[0]=='-'){nx[q][r]=-1;continue;} wr[q][r]=p[0]-'0';mv[q][r]=p[1]=='R'?1:-1;nx[q][r]=p[2]-'A';}
 uint8_t*tp=calloc(TAPE,1); int64_t base=TAPE/2; int64_t L=strlen(init); for(int i=0;i<L;i++) tp[base+i]=init[i]-'0';
 int64_t h=base,lo=h,hi=base+L; int q=0; uint64_t t=0,last=0; int k=0;
 for(;t<maxs;t++){
  int r=tp[h]; if(nx[q][r]<0){printf("HALT t=%llu\n",(unsigned long long)t);return 0;}
  if(t>0 && q==0 && r==0 && h==lo){ printf("dt=%llu x0=%lld R= ",(unsigned long long)(t-last),(long long)(lo-base)); last=t;
     int64_t e=hi; while(e>h && !tp[e]) e--; int64_t i=h+2; while(i<=e){int c=tp[i];int64_t j=i;while(j<=e&&tp[j]==c)j++; printf("%c%lld ",c?'a':'.',(long long)(j-i)); i=j;} printf("\n"); if(++k>=K)return 0;}
  tp[h]=wr[q][r]; h+=mv[q][r]; q=nx[q][r]; if(h<lo)lo=h; if(h>hi)hi=h; if(h<100||h>TAPE-100){printf("OVF\n");return 0;}
 }
 printf("maxsteps\n");
}
