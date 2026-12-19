/* agBE_e1ret.c -- agent BE. Machine #1. The E1 sweep as an excursion: state A at cell 0 on R = (011)^n X 0^omega, cells < 0
 * never read (the excursion ends at the first move from 0 to -1).  For each n in [N0,N1] and every X of exactly L cells
 * (then blank), prints n, X and the return state (or CAP / HALT).  Usage: agBE_e1ret N0 N1 L [CAP] */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT 100000
static unsigned char tp[NT];
int main(int argc,char**argv){ int N0=atoi(argv[1]),N1=atoi(argv[2]),L=atoi(argv[3]); long cap=argc>4?atol(argv[4]):10000000;
  for(int n=N0;n<=N1;n++) for(long x=0;x<(1L<<L);x++){
    for(int i=0;i<NT;i++) tp[i]=0; long o=10; int p=0;
    for(int i=0;i<n;i++){ tp[o+p++]=0; tp[o+p++]=1; tp[o+p++]=1; }
    for(int i=0;i<L;i++) tp[o+p++]=(x>>(L-1-i))&1;
    long h=o; int q=0; long t; const char*res="CAP"; char buf[2]={0,0};
    for(t=0;t<cap;t++){ int r=tp[h]; if(Nx[q][r]<0){ res="HALT"; break; } tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r];
      if(h<o){ buf[0]="ABCDEF"[q]; res=buf; break; } if(h>=NT-1){ res="EDGE"; break; } }
    printf("%d ",n); for(int i=0;i<L;i++) putchar('0'+((x>>(L-1-i))&1)); printf(" %s\n",res); }
  return 0; }
