/* agBC_pred.c -- agent BC. Life automaton of agBA_lifeaut (same table, start, abstraction, danger offsets), augmented with
 * the LAST excursion event (point id, return state) since the birth (-1 = none yet).  For every excursion point it prints the
 * set of last events that can precede it.  Env: ALLOWED (default ABCDF), OVR as in agBA_lifeaut. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {A,B,C,D,E,F};
static const char *SN="ABCDEF";
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int N[6][2]={{B,C},{A,D},{B,F},{A,E},{D,A},{D,-1}};
#define U 2
typedef struct { int q,h,c[6],last; } cfg;           /* last = -1 or pid*6+Y */
#define NL 400
static int enc(const cfg*x){ int k=x->q*6+x->h; for(int i=1;i<=5;i++) k=k*3+x->c[i]; return k*(NL+1)+(x->last+1); }
static cfg dec(int k){ cfg x; x.last=k%(NL+1)-1; k/=(NL+1); for(int i=5;i>=1;i--){x.c[i]=k%3;k/=3;} x.h=k%6; x.q=k/6; return x; }
#define NS (6*6*243*(NL+1))
static char *seen; static int *queue; static int qh,qt;
static int pq[64],pr[64],pc[64][6],np;
static char predset[64][NL+1];
static int ptid(int q,int r,const int*c){ for(int i=0;i<np;i++) if(pq[i]==q&&pr[i]==r&&!memcmp(pc[i]+1,c+1,5*sizeof(int))) return i;
  pq[np]=q;pr[np]=r;memcpy(pc[np],c,6*sizeof(int)); return np++; }
static int allowed[6]; static int nov,ovx[64],ovw[64],ovy[64][6];
static long danger;
static void push(cfg*x){ int k=enc(x); if(!seen[k]){ seen[k]=1; queue[qt++]=k; } }
int main(void){
  seen=calloc(NS,1); queue=malloc(sizeof(int)*NS);
  const char*al=getenv("ALLOWED"); if(!al) al="ABCDF"; for(const char*p=al;*p;p++) allowed[strchr(SN,*p)-SN]=1;
  if(getenv("OVR")){ const char*p=getenv("OVR"); while(*p){ ovx[nov]=2*(p[0]-'A')+(p[1]-'0'); p+=3; int w=0; for(int j=0;j<5;j++) w=w*2+(p[j]-'0'); ovw[nov]=w; p+=6; while(*p&&*p!=';'){ ovy[nov][*p-'A']=1; p++; } nov++; if(*p==';') p++; } }
  cfg s={D,4,{0,0,0,1,U,U},-1}; push(&s);
  while(qh<qt){ cfg x=dec(queue[qh++]);
    int r0=x.c[x.h]==U?0:x.c[x.h], r1=x.c[x.h]==U?1:x.c[x.h];
    for(int r=r0;r<=r1;r++){ cfg y=x; y.c[y.h]=r; int q=y.q,h=y.h;
      if((q==B||q==D)&&h==2&&r==0) danger++;
      if(q==E&&h==3&&r==1) danger++;
      if((q==A||q==E)&&h==4&&r==0&&y.c[2]==0&&y.c[3]==0) danger++;
      if(N[q][r]<0) continue;
      y.c[h]=W[q][r]; y.h=h+M[q][r]; y.q=N[q][r];
      if(y.h==0) continue;
      if(y.h==6){ int id=ptid(q,r,y.c); predset[id][x.last+1]=1;
        int w=0; for(int j=1;j<=5;j++) w=w*2+y.c[j];
        for(int Y=0;Y<6;Y++){ if(Y==E) continue; int ok=allowed[Y];
          for(int o=0;o<nov;o++) if(ovx[o]==2*q+r&&ovw[o]==w) ok=ovy[o][Y];
          if(ok){ cfg z=y; z.h=5; z.q=Y; z.last=id*6+Y; push(&z); } }
        continue; }
      push(&y); } }
  printf("ALLOWED=%s OVR=%s: augmented configs=%d danger=%ld points=%d\n",al,getenv("OVR")?getenv("OVR"):"",qt,danger,np);
  for(int i=0;i<np;i++){ printf("point %d %c%d cells1..5=",i,SN[pq[i]],pr[i]); for(int j=1;j<=5;j++) putchar("01U"[pc[i][j]]);
    printf("  preceded by:"); for(int l=0;l<=NL;l++) if(predset[i][l]){ if(l==0) printf(" birth"); else { int pid=(l-1)/6,Y=(l-1)%6; printf(" [%c%d ",SN[pq[pid]],pr[pid]); for(int j=1;j<=5;j++) putchar("01U"[pc[pid][j]]); printf(" ->%c]",SN[Y]); } }
    putchar('\n'); }
  return 0; }
