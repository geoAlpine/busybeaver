/* agFK_tr.c (agent FK, 2026-12-31): plain M06 tracer; for each k=2 window logs the events within [xp-W, xp+3] and snapshots until the entry. usage: agFK_tr MAXT [W] */
/* fk tracer: M06 (as agFH_orb.c) ; for each pending k2 window log every event with head in [xp-40, xp+3] until entry */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TSZ (1<<21)
#define ORG (TSZ/2)
static unsigned char tp[TSZ]; static int H, ST, lo, hi; static uint64_t T;
static void wr(int y,int v){ tp[y]=v; if(y<lo)lo=y; if(y>hi)hi=y; }
static int P=-1; static long nk=0; static int W;
static void snap(const char*tag,int x){ printf("  %s t=%llu %c@%d hi-xp=%d :",tag,(unsigned long long)T,ST,x-P,hi-P); for(int j=P-W;j<=P+10;j++){ if(j==x) putchar('|'); putchar('0'+tp[j]);} putchar('\n'); }
int main(int argc,char**argv){ setvbuf(stdout,0,_IOLBF,0);
  uint64_t MAXT=strtoull(argv[1],0,10); W=argc>2?atoi(argv[2]):30; long MAXK=argc>3?atol(argv[3]):1000000;
  lo=hi=ORG; wr(ORG-1,1); wr(ORG,1); H=ORG+1; ST='E'; T=7; long ev=0;
  while(T<=MAXT){ uint64_t s; ev++; const char *rn="?"; int at=H;
    if(ST=='E'){ int x=H;
      if(P>=0 && x>=P-2 && x<=P+2){ snap("ENTRY",x); printf("  l=%d\n",x-P); P=-1; if(nk>=MAXK) break; }
      if(tp[x+1]==1){
        if(tp[x+2]==0){
          if(tp[x+3]==1){ int n=0; while(tp[x+4+n]) n++; wr(x,1);wr(x+1,0);wr(x+2,1);wr(x+3,1); for(int i=0;i<n;i++) wr(x+4+i,0); H=x+4+n; s=4+n; rn="CAS";}
          else { wr(x,1);wr(x+1,1);wr(x+2,1); H=x+3; s=9; rn="BNC";}
        } else {
          int ok = tp[x+3]==1 || tp[x+4]==0 || tp[x+6]==1;
          if(!ok){ printf("XH t=%llu\n",(unsigned long long)T); break; }
          if(tp[x+3]==0){ if(P>=0) printf("NESTED k2\n"); P=x; nk++; printf("K2 #%ld t=%llu xp=%d type=%c a=%d c(xp-2)=%d hi-xp=%d\n",nk,(unsigned long long)T,x-ORG,tp[x+4]==0?'B':(tp[x+5]?'D':'C'),tp[x-1],tp[x-2],hi-x); snap("K2END",x); }
          rn = tp[x+3]?"ENDA":"ENDk2";
          wr(x,0);wr(x+1,1);wr(x+2,0); H=x-1; ST='D'; s=5; }
      } else {
        if(tp[x-1]==1){ wr(x-1,0);wr(x,0);wr(x+1,1); H=x-1; ST='D'; s=5; rn="CH0";}
        else { int n=0; while(tp[x-2-2*n]==1&&tp[x-1-2*n]==0) n++;
          if(n>=1&&tp[x-1-2*n]==1){ int m=n-1,b=x-2*m-3; wr(b,0);wr(b+1,0); for(int y=b+2;y<=x+1;y++) wr(y,1); H=b; ST='D'; s=7+2*m; rn="CH1";}
          else { printf("XF t=%llu\n",(unsigned long long)T); break; } }
      }
    } else { int y=H;
      if(tp[y]){ int k=0; while(tp[y-k]) k++; H=y-k; s=k; rn="DR";}
      else if(tp[y-1]){ wr(y-1,0); wr(y,1); H=y-2; s=2; rn="ZIG";}
      else { int n=0; while(tp[y+1+n]) n++; wr(y-1,1); wr(y,1); for(int i=0;i<n;i++) wr(y+1+i,0); H=y+1+n; ST='E'; s=3+n; rn="TURN";}
    }
    if(P>=0 && ST=='E' && H>=P-10 && H<P) snap("EV",H);
    if(P>=0 && at>=P-W && at<=P+3 && at!=P) { printf("  ev %s@%d -> %c@%d\n",rn,at-P,ST,H-P); }
    T+=s;
  }
  printf("DONE t=%llu ev=%ld k2=%ld\n",(unsigned long long)T,ev,nk);
  return 0; }
