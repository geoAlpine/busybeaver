/* agIC_visit.c (agent IC): runs F06 on a finite pattern "S c | IN" (head on IN[0], c = the cell left of it, window beyond both ends)
 * until the head moves onto c (exit).  stdin lines: "<id> <S> <c> <IN> <x>"; prints "<id> exit=<S'> steps=<n> out=<OUT> tx=<t> sx=<S''>"
 * where OUT = IN after the run (cells 0..len-1), tx = first step at which the head stands on offset x (entering from x-1), sx its state.
 * "err=right" if the head reads beyond IN, "err=long" after 10^7 steps. */
#include <stdio.h>
#include <string.h>
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MVv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NXt[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
int main(void){ static char id[64],st[8],c[8],in[1<<16]; int x;
  while(scanf("%63s %7s %7s %65535s %d",id,st,c,in,&x)==5){
    int n=strlen(in); static unsigned char t[1<<16]; for(int i=0;i<n;i++) t[i]=in[i]-'0';
    int h=0,S=st[0]-'A'; long k; long tx=-1; int sx=-1; long ty=-1; int sy=-1; const char*err=0;
    for(k=0;;k++){ if(h<0) break; if(h>=n){ err="right"; break; } if(k>10000000){ err="long"; break; }
      int r=t[h]; if(NXt[S][r]<0){ err="halt"; break; } int hp=h; t[h]=WR[S][r]; h+=MVv[S][r]; S=NXt[S][r]; if(tx>=0&&ty<0&&hp==x&&h==x-1){ ty=k+1; sy=S; }
      if(h==x && tx<0 && MVv[S][0]>-2){ tx=k+1; sx=S; } }
    printf("%s",id); if(err){ printf(" err=%s\n",err); continue; }
    printf(" exit=%c steps=%ld out=",'A'+S,k); for(int i=0;i<n;i++) putchar('0'+t[i]); printf(" tx=%ld sx=%c ty=%ld sy=%c\n",tx,sx>=0?'A'+sx:'-',ty,sy>=0?'A'+sy:'-'); }
  return 0; }
