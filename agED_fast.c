/* agED_fast.c (agent ED): plain F06 from blank. (1) At every START-like END at f = hi-16 whose right part reads
   0 1^6 0 1 1 1 0 1 0 1 0 1 (the observed first-START shape) and that is the first such END after a long gap, dump the tape.
   (2) Histogram of the first run k of every END (E0 at e, c(e+1..e+k)=1, c(e+k+1)=0) with hi-e>12, and the first t of each k.
   Usage: fast STEPS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define T (1<<22)
static unsigned char tp[T];
int main(int argc,char**argv){ long steps=atol(argv[1]);
  static const unsigned char Wt[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{2,1}};
  static const int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
  static const unsigned char Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{9,2}};
  long kh[70]={0}, kt[70]; for(int i=0;i<70;i++) kt[i]=-1;
  int h=T/2,s=0,lo=h,hi=h; long t; long lastdump=-1000000000L;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0){ if(tp[h+1]&&hi-h>12){ int k=0; while(tp[h+1+k]) k++; if(k>69)k=69; kh[k]++; if(kt[k]<0){ kt[k]=t; if(k>=10){ printf("WIDE k=%d t=%ld hi-e=%d e-lo=%d : ",k,t,hi-h,h-lo); for(int y=lo;y<=hi;y++){ if(y==h) putchar('['); putchar(48+tp[y]); } printf("\n"); fflush(stdout);} }
        if(hi-h==16&&k==6){ static const char pat[]="01111110111010101"; int ok=1; for(int i=0;i<17;i++) if(tp[h+i]!=pat[i]-'0'){ok=0;break;}
          if(ok&&t-lastdump>1000){ printf("FULLTAPE t=%ld lo=%d f=0 hi=%d : ",t,lo-h,hi-h); for(int y=lo;y<=hi;y++){ if(y==h) putchar('['); putchar(48+tp[y]); } printf("\n"); fflush(stdout); }
          if(ok) lastdump=t; } } }
    if(s==5&&r==0){ printf("HALT t=%ld\n",t); return 0; }
    tp[h]=Wt[s][r]; h+=Mv[s][r]; s=Nx[s][r]; if(h<lo){lo=h; if(lo<2){printf("tape\n");return 1;}} if(h>hi){hi=h; if(hi>T-100){printf("tape\n");return 1;}}
  }
  printf("STEPS %ld lo=%d hi=%d\nEND first-run k (hi-e>12): ",t,lo-T/2,hi-T/2); for(int k=0;k<70;k++) if(kh[k]) printf(" k=%d:%ld(first t=%ld)",k,kh[k],kt[k]); printf("\n"); return 0; }
