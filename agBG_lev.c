/* agBG_lev.c -- agent BG. Machine #1 life from the birth  1 [0] 110 11 R  (state A at c) with
 * R = (011)^(2k+1) 01 (0111)^m 01 (case B family).  For every level j (window c+6j..c+6j+5, level index i = k-j)
 * prints the tape from c+6j at the first moment the head goes below c+6j (the level's end), plus step count.
 * Usage: agBG_lev k m */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char tp[1<<20];
int main(int argc,char**argv){
  int k=atoi(argv[1]), m=atoi(argv[2]); long c=100; long p=c-1;
  const char *pre="0110" "11"; tp[p++]=1; for(const char*s=pre;*s;s++) tp[p++]=*s-'0';
  for(int i=0;i<2*k+1;i++){tp[p++]=0;tp[p++]=1;tp[p++]=1;} tp[p++]=0;tp[p++]=1;
  for(int i=0;i<m;i++){tp[p++]=0;tp[p++]=1;tp[p++]=1;tp[p++]=1;} tp[p++]=0;tp[p++]=1;
  long end=p; long h=c; int q=0; long maxh=c; static char done[100000]; long t=0;
  for(;;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT t=%ld\n",t); return 1; }
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r]; if(h+1>end) end=h+1;
    if(h>maxh) maxh=h;
    if(h<c+6*(k+1) && (h+1-c)%6==0 && h+1-c>=0){ long j=(h+1-c)/6; if(!done[j] && maxh>=c+6*j+6){ done[j]=1;
        printf("lev j=%ld i=%ld t=%ld q=%c: ",j,(long)k-j,t+1,"ABCDEF"[q]);
        for(long x=h+1;x<end+2;x++) putchar('0'+tp[x]); putchar('\n'); } }
    if(h<c){ printf("life ended t=%ld state %c\n",t+1,"ABCDEF"[q]); return 0; }
  }
}
