/* agBG_run.c -- agent BG. Runs machine #1 from a given form: state S, left string L (head is just right of it),
 * right string R (head on its first cell), blank beyond R.  Stops when the head goes left of L's first cell (the
 * window) or after STEPS.  Prints the configuration at every direction reversal (env ALL=1: every step), with the
 * step count since the previous print.  Usage: agBG_run S L R [STEPS] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char tp[1<<20];
int main(int argc,char**argv){
  int q=argv[1][0]-'A'; long base=1000; long Ll=strlen(argv[2]); long Rl=strlen(argv[3]);
  for(long i=0;i<Ll;i++) tp[base+i]=argv[2][i]-'0';
  for(long i=0;i<Rl;i++) tp[base+Ll+i]=argv[3][i]-'0';
  long h=base+Ll, end=base+Ll+Rl; long steps=argc>4?atol(argv[4]):1000000; int all=getenv("ALL")!=NULL;
  int lastdir=0; long last=0;
  for(long t=0;t<steps;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT t=%ld\n",t); return 1; }
    int d=M[q][r];
    if(all || d!=lastdir){ printf("t=%6ld (+%4ld) %c%d h=%3ld ",t,t-last,"ABCDEF"[q],r,h-base); last=t;
      for(long x=base;x<end+1;x++){ if(x==h) putchar('['); putchar('0'+tp[x]); if(x==h) putchar(']'); } putchar('\n'); }
    lastdir=d; tp[h]=W[q][r]; h+=d; q=Nx[q][r]; if(h+1>end) end=h+1;
    if(h<base){ printf("t=%6ld exit left state %c: ",t+1,"ABCDEF"[q]); for(long x=base;x<end+1;x++) putchar('0'+tp[x]); putchar('\n'); return 0; }
  }
  printf("timeout\n"); return 0; }
