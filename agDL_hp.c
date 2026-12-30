/* agDL_hp.c (agent DL): list H' events of F06 (E0 with right side 1101) with the last 12 steps (state+read@offset). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u<<20)
static const char *M="1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC";
static int wr[6][2],mv[6][2],nx[6][2]; static uint8_t tp[TAPE];
typedef struct {int q,r; int64_t h;} St; static St hist[64];
int main(int argc,char**argv){
  for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*p=M+q*7+r*3; if(p[0]=='-'){nx[q][r]=-1;continue;} wr[q][r]=p[0]-'0';mv[q][r]=p[1]=='R'?1:-1;nx[q][r]=p[2]-'A';}
  uint64_t N=strtoull(argv[1],0,10); int64_t h=TAPE/2,lo=h,hi=h; int q=0;
  for(uint64_t t=0;t<N;t++){ int r=tp[h]; hist[t%64]=(St){q,r,h};
    if(q==4&&r==0&&tp[h+1]==1&&tp[h+2]==1&&tp[h+3]==0&&tp[h+4]==1){
      printf("t=%llu hi-pos=%lld  ",(unsigned long long)t,(long long)(hi-h));
      for(int64_t i=h-12;i<=h+10;i++){ if(i==h)printf("[E0]"); else putchar(i<lo||i>hi?'_':'0'+tp[i]);} printf("  prev:");
      for(int k=14;k>=1;k--){St s=hist[(t-k)%64]; printf(" %c%d@%+lld",'A'+s.q,s.r,(long long)(s.h-h));} putchar('\n'); }
    int qq=q; tp[h]=wr[qq][r]; h+=mv[qq][r]; q=nx[qq][r]; if(h<lo)lo=h; if(h>hi)hi=h; }
  return 0;}
