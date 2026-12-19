/* agBJ_exc.c -- agent BJ. Machine #1. Read tree of one excursion: state Q (default D) on cell 0 of an unknown right tape
 * R = R[0] R[1] ...; the excursion ends when the head moves to cell -1, and its exit state is the state then
 * (A from B0/D0, B from C0, C from A1, D from F0, F from C1).  The P7 and P9 excursions of AGBC are this with Q = D
 * (E0@c+5 enters D at c+6; R = T[c+6..]); a B or D exit is a (H_E0) failure.
 * Every leaf is a prefix of R that the excursion reads completely: EXIT x, HALT, or OPEN (depth > LMAX / step cap).
 * Env: Q (A..F), LMAX (default 30), CAP (default 1e7), PREFIX, PRINT=1 (print BD-exit leaves), PRINTALL=1 (all leaves).
 * Output: counts per exit state and depth. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NC 512
typedef struct { unsigned char tp[NC], w0[NC]; int h,q,len; long steps; } St;
static int LMAX, PRINT, PRINTALL; static long CAP;
static long long cnt[9], byd[9][NC]; /* 0..5 exit state, 6 halt, 7 open, 8 cap */
static void leaf(int k, St*s){ cnt[k]++; byd[k][s->len]++;
  if(PRINTALL || (PRINT && (k==1||k==3))){ printf("%s ", k<6?(char[]){'X','A'+k,0}:k==6?"HALT":"OPEN"); for(int i=0;i<s->len;i++) putchar('0'+s->w0[i]); putchar('\n'); } }
static void go(St*s){
  for(;;){
    if(s->h<0){ leaf(s->q,s); return; }
    if(s->h>=s->len){ if(s->len>=LMAX){ leaf(7,s); return; }
      St t=*s; t.tp[t.len]=1; t.w0[t.len]=1; t.len++; go(&t); s->tp[s->len]=0; s->w0[s->len]=0; s->len++; continue; }
    if(s->steps++>=CAP){ leaf(8,s); return; }
    int q=s->q, r=s->tp[s->h]; if(Nx[q][r]<0){ leaf(6,s); return; }
    s->tp[s->h]=W[q][r]; s->h+=M[q][r]; s->q=Nx[q][r];
  } }
int main(void){ LMAX=atoi(getenv("LMAX")?getenv("LMAX"):"30"); CAP=atol(getenv("CAP")?getenv("CAP"):"10000000");
  PRINT=getenv("PRINT")!=NULL; PRINTALL=getenv("PRINTALL")!=NULL; if(LMAX>NC-4) LMAX=NC-4;
  St s; memset(&s,0,sizeof s); s.q=getenv("Q")?getenv("Q")[0]-'A':3;
  const char*p=getenv("PREFIX"); if(p){ for(int i=0;p[i];i++){ s.tp[i]=s.w0[i]=p[i]-'0'; } s.len=strlen(p); }
  go(&s);
  const char*nm[9]={"A","B","C","D","E","F","HALT","OPEN","CAP"};
  printf("LMAX=%d",LMAX); for(int k=0;k<9;k++) if(cnt[k]) printf(" %s=%lld",nm[k],cnt[k]); printf("\n");
  for(int d=0;d<=LMAX;d++){ long long z=0; for(int k=0;k<9;k++) z+=byd[k][d]; if(!z) continue; printf("depth %3d:",d); for(int k=0;k<9;k++) if(byd[k][d]) printf(" %s=%lld",nm[k],byd[k][d]); printf("\n"); }
  return 0; }
