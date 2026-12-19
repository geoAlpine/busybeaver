/* agBE_trace.c -- agent BE. Runs machine #1 from the birth configuration 0^w 1 [0] 110 w 0^w (state A at cell c) and
 * prints every configuration (t, state, d = h - c, tape c-1..c+len) until the life ends (head left of c) or STEPS.
 * Env ONLY5=1: print only steps with the head at d <= 6.  Usage: agBE_trace w [STEPS] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char tp[1<<16];
int main(int argc,char**argv){
  long c=100; tp[c-1]=1; tp[c]=0; tp[c+1]=1; tp[c+2]=1; tp[c+3]=0;
  long L=strlen(argv[1]); for(long i=0;i<L;i++) tp[c+4+i]=argv[1][i]-'0';
  long steps=argc>2?atol(argv[2]):100000; long h=c; int q=0; int only=getenv("ONLY5")!=NULL;
  for(long t=0;t<steps;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT t=%ld\n",t); return 0; }
    long d=h-c;
    if(!only||d<=6){ printf("%5ld %c%d d=%2ld ",t,"ABCDEF"[q],r,d); for(long i=c-1;i<c+L+8;i++){ if(i==h) putchar('['); putchar('0'+tp[i]); if(i==h) putchar(']'); } putchar('\n'); }
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r];
    if(h<c){ printf("life ended t=%ld state %c, tape c-1..: ",t+1,"ABCDEF"[q]); for(long i=c-1;i<c+L+40;i++) putchar('0'+tp[i]); putchar('\n'); return 0; }
  }
  return 0; }
