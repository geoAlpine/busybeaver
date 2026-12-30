/* agDP_mac.c -- agent DP, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Run-length macro simulator for F06, with a cross-check against the direct TM.
 * Tape = sorted array of runs (start position, bit); the run i covers [st[i], st[i+1]).
 * Macro rules (AGDM §2, re-derived in AGDP §1):
 *   D on a 1-run      : D1 over the whole run (len steps), D ends on the cell left of the run.
 *   D on 0, left 1    : SWAP  "1 0" -> "0 1", D two cells left (2 steps).
 *   D on 0, left 0    : TURN  "0 0" -> "1 1", E one cell right of the D cell (3 steps).
 *   E on a 1-run      : ERASE the rest of the run (E1 per cell), E on the next 0.
 *   E on 0, right 11  : END     c(j+2):=0, D at j-1 (5 steps).
 *   E on 0, right 101 : CASCADE 0101 -> 1011, E at j+4 (4 steps).
 *   E on 0, right 100 : BOUNCE  0100 -> 1110, E at j+3 (9 steps).
 *   anything else (start, CHAIN = E on 0 with right 0): plain table steps until state D or E.
 * Usage: agDP_mac STEPS CHECK [LOG]
 *   CHECK=1: after every macro step run the direct TM to the same step count and compare
 *            state, head and every cell in [lo-2, hi+2]; print mismatches.
 *   LOG=1  : print every macro event "t kind pos" (pos relative to the initial head).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
enum{A,B,C,D,E,F};
#define MAXR 100000
static long st[MAXR]; static unsigned char bt[MAXR]; static int nr;
static int cache=0;
static int loc(long p){ int i=cache; if(i>=nr-1)i=nr-2; while(i>0&&st[i]>p)i--; while(i<nr-1&&st[i+1]<=p)i++; cache=i; return i;}
static int rd(long p){ return bt[loc(p)]; }
static void coalesce(int a,int b){ /* merge equal neighbours / drop empty runs in index window [a,b] */
  if(a<1) a=1;
  if(b>nr-1) b=nr-1;
  for(int i=b;i>=a;i--){ /* drop empty runs */
    if(i<nr && st[i]==st[i+1]){ memmove(st+i,st+i+1,(nr-i)*sizeof(long)); memmove(bt+i,bt+i+1,(nr-i)); nr--; }
  }
  if(b>nr-1) b=nr-1;
  for(int i=b;i>=a;i--){ /* merge equal neighbours */
    if(i<nr && i>=1 && bt[i]==bt[i-1]){ memmove(st+i,st+i+1,(nr-i)*sizeof(long)); memmove(bt+i,bt+i+1,(nr-i)); nr--; }
  }
  cache=0;
}
static void wrange(long a,long b,int v){ /* set cells [a,b) to v */
  if(a>=b) return;
  int i=loc(a), j=loc(b-1);
  long endj=st[j+1]; int bj=bt[j];
  /* new runs: [st[i],a) bt[i] ; [a,b) v ; [b,endj) bj ; replacing runs i..j */
  long ns[3]; unsigned char nb[3]; int k=0;
  if(st[i]<a){ns[k]=st[i];nb[k]=bt[i];k++;}
  ns[k]=a;nb[k]=v;k++;
  if(b<endj){ns[k]=b;nb[k]=bj;k++;}
  int old=j-i+1, d=k-old;
  if(nr+d>=MAXR){fprintf(stderr,"overflow\n");exit(1);}
  memmove(st+i+k,st+j+1,(nr-j-1+1)*sizeof(long)); memmove(bt+i+k,bt+j+1,(nr-j-1+1));
  for(int m=0;m<k;m++){st[i+m]=ns[m];bt[i+m]=nb[m];}
  nr+=d; coalesce(i-1,i+k);
}
static void wr(long p,int v){ wrange(p,p+1,v); }
/* direct TM for the cross-check */
#define TT (1<<21)
static unsigned char tp[TT]; static long th=TT/2; static int ts=A; static long tt=0;
static int tmstep(void){ int r=tp[th]; if(ts==F&&r==0) return 1; int s=ts; tp[th]=W[s][r]; th+=MV[s][r]; ts=NX[s][r]; tt++; return 0;}
int main(int argc,char**argv){
  long steps=atol(argv[1]); int check=atoi(argv[2]); int log=argc>3?atoi(argv[3]):0;
  const long BIG=1000000000L;
  nr=1; st[0]=-BIG; bt[0]=0; st[1]=BIG; /* sentinel st[nr] */
  long hp=0, t=0, lo=0, hi=0; int s=A; long mism=0, nmac=0;
  long cnt[8]={0}; const char*nm="SWTRNKBX"; /* sweep-run, swap, turn, erase, end, cascade, bounce, table */
  while(t<steps){
    int kind=-1;
    if(s==D){
      int c=rd(hp);
      if(c==1){ int i=loc(hp); long n=hp-st[i]+1; t+=n; hp=st[i]-1; kind=0; }
      else if(rd(hp-1)==1){ wr(hp,1); wr(hp-1,0); hp-=2; t+=2; kind=1; }
      else { wr(hp,1); wr(hp-1,1); hp+=1; s=E; t+=3; kind=2; }
    } else if(s==E){
      int c=rd(hp);
      if(c==1){ int i=loc(hp); long e=st[i+1]; t+=e-hp; wrange(hp,e,0); hp=e; kind=3; }
      else { int c1=rd(hp+1),c2=rd(hp+2),c3=rd(hp+3);
        if(c1==1&&c2==1){ wr(hp+2,0); hp-=1; s=D; t+=5; kind=4; }
        else if(c1==1&&c2==0&&c3==1){ wr(hp,1); wr(hp+1,0); wr(hp+2,1); hp+=4; t+=4; kind=5; }
        else if(c1==1&&c2==0&&c3==0){ wr(hp,1); wr(hp+2,1); hp+=3; t+=9; kind=6; }
        else kind=7; }
    } else kind=7;
    if(kind==7){ /* plain table steps until D or E (at least one step) */
      do{ int r=rd(hp); if(s==F&&r==0){ printf("HALT at t=%ld\n",t); return 0;}
          int s0=s; wr(hp,W[s0][r]); hp+=MV[s0][r]; s=NX[s0][r]; t++; } while(s!=D&&s!=E);
    }
    cnt[kind]++; nmac++;
    if(hp<lo)lo=hp; if(hp>hi)hi=hp;
    if(log) printf("%ld %c %ld\n",t,nm[kind],hp);
    if(check){
      while(tt<t){ if(tmstep()){printf("TM halted\n");return 1;} }
      int bad=(ts!=s)||(th-TT/2!=hp);
      if(check==1 || (nmac%1000)==0) for(long p=lo-2;p<=hi+2&&!bad;p++) if(tp[TT/2+p]!=rd(p)) bad=1;
      if(bad){ mism++; if(mism<10) printf("MISMATCH t=%ld kind=%c\n",t,nm[kind]); }
    }
  }
  printf("t=%ld macro=%ld width=%ld runs=%d mismatches=%ld\n",t,nmac,hi-lo+1,nr-1,mism);
  for(int k=0;k<8;k++) printf("  %c %ld\n",nm[k],cnt[k]);
  return 0;
}
