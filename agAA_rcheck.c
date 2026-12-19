/* agAA_rcheck: checks concrete instances of agAA_rules.rule on the real machine #1, cell by cell.
 * stdin lines: NAME PSTATE PL PR QSTATE QL QR LD RD   (PL/PR/QL/QR: 0/1 strings, "-" = empty;
 * LD/RD = 1 if that side is the blank end $). The head reads the first cell of PR.
 * Cells outside the window on a non-$ side are unknown: leaving the window there is a FAIL.
 * Prints OK steps, or FAIL reason. Summary at the end. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const char *M="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
#define SZ 400000
static unsigned char t[SZ];
int main(void){
  int nw[6][2],mv[6][2],ns[6][2];
  for(int s=0;s<6;s++)for(int b=0;b<2;b++){const char*p=M+s*7+b*3;
    if(p[2]=='-'){ns[s][b]=-1;continue;} nw[s][b]=p[0]-'0';mv[s][b]=p[1]=='R'?1:-1;ns[s][b]=p[2]-'A';}
  char name[64],ps[4],qs[4]; static char pl[200000],pr[200000],ql[200000],qr[200000]; int ld,rd;
  long ok=0,bad=0;
  while(scanf("%63s %3s %s %s %3s %s %s %d %d",name,ps,pl,pr,qs,ql,qr,&ld,&rd)==9){
    if(!strcmp(pl,"-"))pl[0]=0; if(!strcmp(pr,"-"))pr[0]=0; if(!strcmp(ql,"-"))ql[0]=0; if(!strcmp(qr,"-"))qr[0]=0;
    long LP=strlen(pl),RP=strlen(pr),LQ=strlen(ql),RQ=strlen(qr);
    memset(t,0,SZ); long base=SZ/2; long wl=base-LP, wr=base+RP; /* window [wl,wr) */
    for(long i=0;i<LP;i++)t[wl+i]=pl[i]-'0'; for(long i=0;i<RP;i++)t[base+i]=pr[i]-'0';
    long h=base; int s=ps[0]-'A', qst=qs[0]-'A'; long st=0; const char*why=0; long maxst=50000000;
    long lo=wl,hi=wr; /* touched range */
    for(;;){
      /* match Q? */
      if(s==qst){ long hq; int cand=1;
        if(!rd) hq=wr-RQ; else if(!ld) hq=wl+LQ; else hq=h;
        if(hq!=h) cand=0;
        if(cand){ for(long i=0;i<LQ&&cand;i++) if(t[h-LQ+i]!=ql[i]-'0')cand=0;
          for(long i=0;i<RQ&&cand;i++) if(t[h+i]!=qr[i]-'0')cand=0;
          if(cand&&ld){ for(long x=lo;x<h-LQ;x++) if(t[x]){cand=0;break;} }
          if(cand&&!ld&&h-LQ!=wl)cand=0;
          if(cand&&rd){ for(long x=h+RQ;x<hi;x++) if(t[x]){cand=0;break;} }
          if(cand&&!rd&&h+RQ!=wr)cand=0; }
        if(cand) break; }
      if(st>=maxst){why="LIMIT";break;}
      if((!ld&&h<wl)||(!rd&&h>=wr)){why="LEAVES_WINDOW";break;}
      if(h<1||h>=SZ-1){why="OVF";break;}
      int b=t[h]; if(ns[s][b]<0){why="HALT";break;}
      t[h]=nw[s][b]; int s2=ns[s][b]; h+=mv[s][b]; s=s2; st++;
      if(h<lo)lo=h; if(h>=hi)hi=h+1;
    }
    if(why){printf("FAIL %s %s at step %ld\n",name,why,st);bad++;} else {printf("OK %s %ld\n",name,st);ok++;}
  }
  printf("SUMMARY ok %ld fail %ld\n",ok,bad); return bad!=0;
}
