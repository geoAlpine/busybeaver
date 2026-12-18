/* tcounter_passes.c (2026-12-18, bear): one increment of M1's window split into passes; per pass the (state, cell)
 * at each original separator when the head first passes it, and the block contents at each pass end.
 *   ./tcounter_passes WORD   (TCOUNTER §11) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* M1 window increment: for each pass, the (state, cell) at each original separator when the head first passes
   it in that pass's direction; also the block contents (cells between separators) at the pass ends */
static const char *SPEC="1RB1RF_0RC1RD_1LC1LA_0LE1RE_1RA0RB_---0LC";
static unsigned char t[40000]; static long zp[400]; static int nz;
static void blocks(void){ for(int j=0;j<nz;j++){ if(j) { putchar(' '); for(long u=zp[j-1]+1;u<zp[j];u++) putchar('0'+t[u]); } putchar(t[zp[j]]?'^':'.'); } putchar('\n'); }
int main(int c,char**v){
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=SPEC+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long q=1000; memset(t+q,1,2000); q+=2000; long ws=q; q+=2; nz=0; zp[nz++]=ws+1;
  for(char*ch=v[1];*ch;ch++){int d=*ch-'0'; memset(t+q,1,d); q+=d; zp[nz++]=q; q+=1;} zp[nz++]=q; q+=1;
  long p=zp[nz-1]-1+1; p=q-1; int st=1; int dir=-1; char seen[400]={0}; long ext=p; long hi=q-1, minp=p;
  printf("pass 0 (left):  "); 
  for(long i=1;i<200000;i++){
    for(int j=0;j<nz;j++) if(p==zp[j]&&!seen[j]){seen[j]=1; printf("z%d:%c%d ",j,'A'+st,t[p]);}
    int x=t[p]; t[p]=W[st][x]; int nd=D[st][x]; p+=nd; st=S[st][x];
    if((dir<0&&p<ext)||(dir>0&&p>ext)) ext=p;
    if((dir<0&&p>ext+20)||(dir>0&&p<ext-20)){ printf("\n   blocks: "); blocks(); dir=-dir; ext=p; memset(seen,0,sizeof seen); printf("pass (%s): ",dir>0?"right":"left"); }
    if(p<minp)minp=p; if(p>hi){hi=p; if(st==1&&minp<=ws+2){printf("\nEND\n"); break;}}
  }
}
