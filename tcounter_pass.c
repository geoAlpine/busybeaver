/* tcounter_pass.c (2026-12-18, bear): M1's window increment split into passes.  At every turning point of the
 * head (direction change that ends a pass longer than 20 cells) print the window as a digit word with the head
 * marked, and the state.  ./tcounter_pass WORD   (window as in tcounter_inc.c) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC="1RB1RF_0RC1RD_1LC1LA_0LE1RE_1RA0RB_---0LC";
static unsigned char t[40000];
static void show(long lo,long hi,long p){ long last=-1; for(long u=lo;u<=hi;u++){ if(u==p) putchar('*'); if(!t[u]){ if(last>=0) printf("%ld",u-last-1); else putchar('|'); last=u; } } }
int main(int c,char**v){
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=SPEC+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long q=1000; memset(t+q,1,2000); q+=2000; long ws=q; q+=2;
  for(char*ch=v[1];*ch;ch++){int d=*ch-'0'; memset(t+q,1,d); q+=d+1;} q+=1;
  long p=q-1,hi=q-1,minp=p; int st=1; long ext=p, extt=0; int dir=-1; long passes=0;
  printf("start      %c ",'A'+st); show(ws-2,hi+2,p); printf("\n");
  for(long i=1;i<200000;i++){ int x=t[p]; t[p]=W[st][x]; int nd=D[st][x]; p+=nd; st=S[st][x];
    if(nd==dir){ if((dir<0&&p<ext)||(dir>0&&p>ext)){ext=p;extt=i;} }
    else { /* possible turn; count as pass end only if the run moved far from the last turning point */ }
    /* detect a pass end: head is 20 cells back from the extreme in the opposite direction */
    if(dir<0 && p>ext+20){ printf("L-turn t%-5ld%c ",extt,'A'+st); show(ws-2,hi+2,ext); printf("\n"); dir=1; ext=p; passes++; }
    else if(dir>0 && p<ext-20){ printf("R-turn t%-5ld%c ",extt,'A'+st); show(ws-2,hi+2,ext); printf("\n"); dir=-1; ext=p; passes++; }
    if(p<minp)minp=p; if(p>hi){hi=p; if(st==1&&minp<=ws+2){printf("end   t%-5ld%c ",i,'A'+st); show(ws-2,hi+2,p); printf("\n"); break;}}
  }
}
