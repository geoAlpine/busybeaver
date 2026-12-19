/* agBA_lifeaut.c -- independent re-implementation (agent BA) of the "life automaton of one 11 pair"
 * for machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.  Written from the machine table, not from agAZ_lifeaut.c.
 *
 * Abstract configuration: (state q, head offset h in 1..5, cells 1..5 in {0,1,U}) relative to a pair at cells -1,0 (=11).
 * Start: Lemma C case (ii): q=D, h=4, cells 1..5 = 0 0 1 U U.
 * Step: read cell h (U branches 0/1), apply the rule, write, move.
 *   new h = 0  -> the life ends (cell 0 leaves Lt; any later right move off cell 0 writes 0).
 *   new h = 6  -> excursion.  Cells <= 5 are frozen while the head is >= 6.  Outcomes: never back (sink), or back to h=5 by a
 *                 left move from 6 in state Y in {A,B,C,D,F} (E is entered only by the right move D1), cells unchanged.
 * Danger (checked on the configuration about to step, after resolving U):
 *   Z  : q in {B,D}, h=2, reads 0      (T[h-3]T[h-2] = cells -1,0)
 *   P3 : q = E, h=3, reads 1           (T[h-4]T[h-3] = cells -1,0)
 *   P1 : q in {A,E}, h=4, reads 0, cells 2,3 = 0 0   (T[h-5]T[h-4] = cells -1,0, T[h-2]T[h-1]=00)
 *   HALT: q = F reads 1 (inside the window).
 * Env: ALLOWED = string of return states allowed at every excursion point (default "AC").
 *      ALLOWX="A0:ABCF,E0:ACF,...": per start transition X (the right move from h=5) instead of ALLOWED.
 *      OVR="E0:00101:ACF;...": override the allowed returns at one excursion point (X, cells 1..5 after the write).
 *      POINTWISE=1: for each reachable excursion point under ALLOWED, add one extra state (B, D, F) at that point only.
 *      VERBOSE=1: list states and excursion points.  DUMP=file: write the reachable configurations (q h cells1..5).
 * Counting: a "state" = a resolved configuration (q,h,cells) reached before a step (U allowed in cells not yet read).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {A,B,C,D,E,F};
static const char *SN = "ABCDEF";
/* rule[q][r] = write, move(+1/-1), next ; next=-1 halt */
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int N[6][2] = {{B,C},{A,D},{B,F},{A,E},{D,A},{D,-1}};

#define U 2
typedef struct { int q, h; int c[6]; } cfg; /* c[1..5] */
static int enc(const cfg *x){ int k=x->q*6+x->h; for(int i=1;i<=5;i++) k=k*3+x->c[i]; return k; }
#define NS (6*6*243)
static char seen[NS];
static int queue[NS], qh, qt;
static cfg dec(int k){ cfg x; for(int i=5;i>=1;i--){ x.c[i]=k%3; k/=3; } x.h=k%6; x.q=k/6; return x; }

/* excursion points: (X = q,r at h=5 ; cells after the write) */
typedef struct { int q, r; int c[6]; } xpt;
static xpt pts[1000]; static int npts;
static int extra_pt=-1; static int extra_y=-1;
static int allowed[6]; static int allowX[12][6]; static int useX;
static int nov; static int ovx[64], ovw[64], ovy[64][6]; /* overrides per (X, window cells1..5) */

static int ptid(int q,int r,const int *c){
  for(int i=0;i<npts;i++){ if(pts[i].q==q&&pts[i].r==r&&!memcmp(pts[i].c+1,c+1,5*sizeof(int))) return i; }
  pts[npts].q=q; pts[npts].r=r; memcpy(pts[npts].c,c,6*sizeof(int)); return npts++;
}
static long nZ,nP1,nP3,nHalt,nEnd,nStates;
static int parent[NS], cur; static char plabel[NS][8];
static void push(cfg *x){ int k=enc(x); if(!seen[k]){ seen[k]=1; queue[qt++]=k; parent[k]=cur; plabel[k][0]=0; } }
static void pathto(int k){ while(k>=0){ cfg x=dec(k); printf("    %c h=%d ",SN[x.q],x.h); for(int i=1;i<=5;i++) putchar("01U"[x.c[i]]); if(plabel[k][0]) printf("  <- return %s",plabel[k]); putchar('\n'); k=parent[k]; } }

static int verbose;
static void run(void){
  memset(seen,0,sizeof seen); qh=qt=0; nZ=nP1=nP3=nHalt=nEnd=nStates=0;
  cur=-1; cfg s={D,4,{0,0,0,1,U,U}}; push(&s);
  while(qh<qt){
    cur=queue[qh]; cfg x=dec(queue[qh++]);
    int r0 = x.c[x.h]==U?0:x.c[x.h], r1 = x.c[x.h]==U?1:x.c[x.h];
    for(int r=r0;r<=r1;r++){
      cfg y=x; y.c[y.h]=r; nStates++;
      int q=y.q,h=y.h;
      if(verbose){ printf("  %c h=%d cells=",SN[q],h); for(int i=1;i<=5;i++) putchar("01U"[y.c[i]]); printf(" read %d\n",r); }
      if((q==B||q==D)&&h==2&&r==0){ nZ++; if(verbose) printf("   DANGER Z\n"); }
      if(q==E&&h==3&&r==1){ nP3++; if(verbose) printf("   DANGER P3\n"); }
      if((q==A||q==E)&&h==4&&r==0&&y.c[2]==0&&y.c[3]==0){ nP1++; if(verbose) printf("   DANGER P1\n"); }
      if(N[q][r]<0){ nHalt++; continue; }
      y.c[h]=W[q][r]; y.h=h+M[q][r]; y.q=N[q][r];
      if(y.h==0){ nEnd++; continue; }
      if(y.h==6){
        int id=ptid(q,r,y.c);
        for(int Y=0;Y<6;Y++){ if(Y==E) continue;
          int ok = useX ? allowX[2*q+r][Y] : allowed[Y];
          { int w=0; for(int j=1;j<=5;j++) w=w*2+y.c[j]; for(int o=0;o<nov;o++) if(ovx[o]==2*q+r&&ovw[o]==w) ok=ovy[o][Y]; }
          if(ok || (id==extra_pt && Y==extra_y)){ cfg z=y; z.h=5; z.q=Y; int kz=enc(&z); int was=seen[kz]; push(&z); if(!was) sprintf(plabel[kz],"%c%d>%c",SN[q],r,SN[Y]); } }
        if(getenv("SHOWPT") && q==E && r==0){ printf("  path to E0 point "); for(int j=1;j<=5;j++) putchar("01U"[y.c[j]]); printf(" from:\n"); pathto(cur); }
        continue;
      }
      push(&y);
    }
  }
}
int main(void){
  const char *al=getenv("ALLOWED"); if(!al) al="AC";
  verbose = getenv("VERBOSE")!=NULL;
  for(const char*p=al;*p;p++) allowed[strchr(SN,*p)-SN]=1;
  /* per start transition: env ALLOWX = "A0:ABCF,E0:ABCDF,E1:ACF,B1:..,D1:.." (unlisted transitions use ALLOWED) */
  /* env OVR = "E0:00101:ACF;E0:00001:ABCDF" : override at one excursion point (X, cells 1..5 after the write) */
  if(getenv("OVR")){ const char*p=getenv("OVR"); while(*p){ ovx[nov]=2*(p[0]-'A')+(p[1]-'0'); p+=3; int w=0; for(int j=0;j<5;j++) w=w*2+(p[j]-'0'); ovw[nov]=w; p+=6; while(*p&&*p!=';'){ ovy[nov][*p-'A']=1; p++; } nov++; if(*p==';') p++; } }
  if(getenv("ALLOWX")){ useX=1; for(int x=0;x<12;x++) for(int y=0;y<6;y++) allowX[x][y]=allowed[y];
    const char*p=getenv("ALLOWX"); while(*p){ int x=2*(p[0]-'A')+(p[1]-'0'); p+=3; for(int y=0;y<6;y++) allowX[x][y]=0; while(*p&&*p!=','){ allowX[x][*p-'A']=1; p++; } if(*p==',') p++; } }
  run();
  if(getenv("DUMP")){ FILE*f=fopen(getenv("DUMP"),"w"); for(int i=0;i<qt;i++){ cfg x=dec(queue[i]); fprintf(f,"%d %d ",x.q,x.h); for(int j=1;j<=5;j++) fputc("01U"[x.c[j]],f); fputc('\n',f);} fclose(f); }
  /* count distinct unresolved configurations too */
  printf("ALLOWED=%s: configs(unresolved)=%d resolved-steps=%ld Z=%ld P1=%ld P3=%ld halts=%ld lifeEnds=%ld excursion points=%d\n",
         al,qt,nStates,nZ,nP1,nP3,nHalt,nEnd,npts);
  for(int i=0;i<npts;i++){ printf("  point %d: %c%d window(-1..5)=11",i,SN[pts[i].q],pts[i].r); for(int j=1;j<=5;j++) putchar("01U"[pts[i].c[j]]); putchar('\n'); }
  if(getenv("POINTWISE")){
    int base=npts;
    for(int i=0;i<base;i++) for(int Y=0;Y<6;Y++){ if(Y==E||allowed[Y]) continue;
      extra_pt=i; extra_y=Y; int savenp=npts; run();
      printf("  extra %c at point %d: configs=%d Z=%ld P1=%ld P3=%ld halts=%ld\n",SN[Y],i,qt,nZ,nP1,nP3,nHalt);
      npts=savenp>npts?savenp:npts; }
  }
  return 0;
}
