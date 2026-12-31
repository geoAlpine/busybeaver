/* plain TM run of F15 from a root return  $ | R $  (state A, head on R's first cell) to the next root return
   (state A, every cell left of the head blank, R = 000 1^n 0 ...).  Prints steps and the R cells.  For agFT instances. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2] = {{1,1},{1,1},{1,0},{0,0},{9,1},{0,1}};
static const int MV[6][2] = {{+1,-1},{+1,-1},{+1,-1},{-1,+1},{0,-1},{-1,-1}};
static const int NX[6][2] = {{1,4},{2,3},{3,5},{0,3},{-1,1},{3,5}};
#define TN (1<<22)
static unsigned char tp[TN];
int main(int argc,char**argv){
  long long lim=argc>2?atoll(argv[2]):100000000LL; int base=TN/2,hd=base,st=0; int lo=base,hi=base;
  for(const char*q=argv[1];*q;q++){tp[hi++]=*q-'0';}
  int ones_left=0; /* number of 1 cells left of head */
  long long t=0;
  for(;;){
    if(t>0 && st==0 && ones_left==0 && tp[hd]==0 && tp[hd+1]==0 && tp[hd+2]==0 && tp[hd+3]==1) break;
    int b=tp[hd]; if(NX[st][b]<0){printf("HALT %lld\n",t);return 1;}
    int w=WR[st][b];
    if(hd<base){} 
    tp[hd]=w; int mv=MV[st][b];
    /* track ones left of head */
    if(mv>0){ if(w) ones_left++; } else { /* moving left: cell hd-1 leaves the left side */ if(tp[hd-1]) ones_left--; }
    hd+=mv; st=NX[st][b]; t++;
    if(hd<2||hd>TN-3){printf("TAPE\n");return 2;}
    if(t>lim){printf("LIMIT\n");return 3;}
  }
  int e=TN-1; while(e>hd && !tp[e]) e--;
  printf("STEPS %lld\nR ",t); for(int i=hd;i<=e;i++) putchar('0'+tp[i]); printf("\n"); return 0;
}
