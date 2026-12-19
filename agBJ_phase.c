/* agBJ_phase.c -- agent BJ. Machine #1. The phases of one pair life, given w (stdin, one word per line, blank after it).
 * Life as agBC_wlife: D at c+4, T[c-1..c+3] = 11001, T[c+4..] = w.  Prints every excursion from c+5 (a right move from
 * c+5): start transition, window T[c+1..c+4] before the move, the right tape R = T[c+6..] at the start, the farthest cell
 * reached (offset from c), the step count, and the return state; then the end of the life (head at c) or the cap.
 * Env: CAP (default 1e7), RW (cells of R to print, default 40). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<16)
static unsigned char tp[NT];
int main(void){ long cap=atol(getenv("CAP")?getenv("CAP"):"10000000"); int RW=atoi(getenv("RW")?getenv("RW"):"40"); int SUM=getenv("SUM")!=NULL;
  char ln[4096]; const int c=16;
  while(fgets(ln,sizeof ln,stdin)){ int L=0; while(ln[L]=='0'||ln[L]=='1') L++; if(!L) continue; ln[L]=0;
    memset(tp,0,NT); tp[c-1]=1; tp[c]=1; tp[c+1]=0; tp[c+2]=0; tp[c+3]=1; for(int i=0;i<L;i++) tp[c+4+i]=ln[i]-'0';
    if(!SUM) printf("w=%s\n",ln); long h=c+4; int q=3; long s, xs=0, far=0; int open=0, pk=0, nbad=0; char outc='?';
    for(s=0;s<cap;s++){
      if(h<=c){ outc='E'; if(!SUM) printf("  END t=%ld\n",s); break; }
      int r=tp[h]; if(Nx[q][r]<0){ outc='H'; if(!SUM) printf("  HALT t=%ld at %ld\n",s,h-c); break; }
      int mv=M[q][r];
      if(h==c+5 && mv>0){ open=1; xs=s; far=h; pk=(q==4&&r==0&&!tp[c+1]&&!tp[c+3]&&!tp[c+4]); if(!SUM){ printf("  t=%ld exc %c%d win=%d%d%d%d R=",s,"ABCDEF"[q],r,tp[c+1],tp[c+2],tp[c+3],tp[c+4]);
        for(int i=0;i<RW;i++) putchar('0'+tp[c+6+i]); } }
      tp[h]=W[q][r]; h+=mv; q=Nx[q][r]; if(h>far) far=h;
      if(mv<0 && h==c+5 && open){ open=0; if(pk&&(q==1||q==3)) nbad++; if(!SUM) printf(" far=%ld len=%ld ret=%c\n",far-c,s-xs+1,"ABCDEF"[q]); }
      if(h>=NT-2){ printf("  EDGE\n"); break; } }
    if(s>=cap){ outc='K'; if(!SUM) printf("  CAP\n"); }
    if(SUM) printf("%s %c bad=%d t=%ld\n", nbad?"BAD":"ok", outc, nbad, s); }
  return 0; }
