/* agBJ_tree.c -- agent BJ. Machine #1. The read tree of a pair life.
 * The life starts (Lemma C (ii), AGBC §4) in state D at cell c+4 with T[c-1..c+3] = 11001 and right tape w = T[c+4..].
 * Here w is an unknown infinite 0/1 sequence.  The life is run; whenever the head reads a cell of w that has not been
 * fixed yet, the run forks into the two values.  So every node of the tree is a prefix p of w, and every leaf is a
 * prefix that the life reads completely before an outcome:
 *   END  : head reaches c (life over) with no event;
 *   BAD  : a B or D return at P7 / P9 (E0 at c+5 with T[c+1..c+4] = 0000 / 0100), i.e. (H_E0) broken;
 *   DNG  : a danger event Z/P1/P3 (offsets as agBC_wlife) before any bad return (should not happen by Lemma L');
 *   HALT : the halting transition is read before any bad return;
 *   OPEN : |p| would exceed LMAX, or the step cap was hit.
 * Leaves of type BAD/DNG/HALT are the minimal bad cylinders p.{0,1}^w (the life reads exactly p).  BAD is the union of
 * these cylinders.  A word "u then blank" is bad iff it extends some BAD leaf p (pad u with 0s to |p|).
 * Env: LMAX (default 24), CAP (steps per root-to-leaf path, default 1e7), PREFIX (fixed start of w, e.g. "11"),
 *      PRINT=1 prints every BAD/DNG/HALT leaf as "BAD <first event> <prefix>", PRINTEND=1 prints END leaves too,
 *      DANGERCONT=1: do not stop at the first bad return; stop only at danger/halt (leaf kind DNG/HALT).
 * Output: counts per leaf kind and per depth. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define C0 8
#define NC 512
typedef struct { unsigned char tp[NC], w0[NC], snap[NC]; int h,q,len,open,kind,slen; long steps; } St;
static int PEV;
static int LMAX; static long CAP; static int PRINT, PRINTEND, DCONT;
static long long nleaf[6], bydepth[6][NC];
static const char *KN[6]={"END","BAD","DNG","HALT","OPEN","OPENCAP"};
static char evname[64];
static void leaf(int k, St *s){ nleaf[k]++; bydepth[k][s->len]++;
  if((PRINT && (k==1||k==2||k==3)) || (PRINTEND && k==0)){ printf("%s %s ",KN[k], k==0?"-":evname); for(int i=0;i<s->len;i++) putchar('0'+s->w0[i]); putchar('\n'); } }
static void go(St *s){
  const int c=C0;
  for(;;){
    if(s->h<=c){ leaf(0,s); return; }
    if(s->h >= c+4+s->len){ /* unknown cell: fork */
      if(s->len>=LMAX){ leaf(4,s); return; }
      St t=*s; t.tp[c+4+t.len]=1; t.w0[t.len]=1; t.len++; go(&t);
      s->tp[c+4+s->len]=0; s->w0[s->len]=0; s->len++; continue; }
    if(s->steps++>=CAP){ leaf(5,s); return; }
    int q=s->q, h=s->h, r=s->tp[h]; int d=h-c;
    if(Nx[q][r]<0){ sprintf(evname,"halt@%d",d); leaf(3,s); return; }
    int dang=0;
    if((q==1||q==3)&&d==2&&r==0) dang=1;
    if(q==4&&d==3&&r==1) dang=3;
    if((q==0||q==4)&&d==4&&r==0&&s->tp[c+2]==0&&s->tp[c+3]==0) dang=2;
    if(dang){ sprintf(evname,"%s",dang==1?"Z":dang==2?"P1":"P3"); leaf(2,s); return; }
    int mv=M[q][r]; s->tp[h]=W[q][r];
    if(d==5 && mv>0){ s->open=1; s->kind=0;
      if(q==4&&r==0&&s->tp[c+1]==0&&s->tp[c+3]==0&&s->tp[c+4]==0) s->kind = s->tp[c+2]==0 ? 1 : 2;
      if(PEV && s->kind){ memcpy(s->snap,s->tp,NC); s->slen=s->len; } }
    s->h+=mv; s->q=Nx[q][r];
    if(s->h>=NC-2){ leaf(4,s); return; }
    if(mv<0 && s->h==c+5 && s->open){ s->open=0;
      if(PEV && s->kind){ printf("PEV %s %c ", s->kind==1?"P7":"P9", "ABCDEF"[s->q]);
        for(int u=c+6; u<c+4+s->slen; u++) putchar('0'+s->snap[u]); putchar('|');
        for(int u=s->slen; u<s->len; u++) putchar('0'+s->w0[u]); printf("?\n"); }
      if(s->kind && (s->q==1||s->q==3)){ sprintf(evname,"%s->%c",s->kind==1?"P7":"P9","ABCDEF"[s->q]);
        if(!DCONT){ leaf(1,s); return; } } }
  } }
int main(void){
  LMAX=atoi(getenv("LMAX")?getenv("LMAX"):"24"); CAP=atol(getenv("CAP")?getenv("CAP"):"10000000");
  PRINT=getenv("PRINT")!=NULL; PRINTEND=getenv("PRINTEND")!=NULL; DCONT=getenv("DANGERCONT")!=NULL; PEV=getenv("PEV")!=NULL;
  if(LMAX>NC-C0-20) LMAX=NC-C0-20;
  St s; memset(&s,0,sizeof s); const int c=C0;
  s.tp[c-1]=1; s.tp[c]=1; s.tp[c+1]=0; s.tp[c+2]=0; s.tp[c+3]=1; s.h=c+4; s.q=3;
  const char *pre=getenv("PREFIX"); if(pre){ for(int i=0;pre[i];i++) { s.tp[c+4+i]=pre[i]-'0'; s.w0[i]=pre[i]-'0'; } s.len=strlen(pre); }
  go(&s);
  long long tot=0; for(int k=0;k<6;k++) tot+=nleaf[k];
  printf("LMAX=%d leaves=%lld", LMAX, tot); for(int k=0;k<6;k++) printf(" %s=%lld",KN[k],nleaf[k]); printf("\n");
  for(int d=0; d<=LMAX; d++){ long long z=0; for(int k=0;k<6;k++) z+=bydepth[k][d]; if(!z) continue;
    printf("depth %3d:",d); for(int k=0;k<6;k++) if(bydepth[k][d]) printf(" %s=%lld",KN[k],bydepth[k][d]); printf("\n"); }
  return 0; }
