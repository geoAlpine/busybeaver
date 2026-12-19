/* agBK_cont.c -- agent BK. Machine #1.  One CONT step (the continuation of a level, AGBK §2) on a given X.
 * Start: state B, head at c+6, cells c..c+5 = 100100, cells c+6.. = 0 10110 X, blank after X.  The cells below c are
 * never read before the head first arrives at c (checked: the run stops there; reading below c is reported).
 * stdin: one X per line (0/1 word, '-' = empty).  Output: ok|BAD, the end (F = CONT ended, E = reached c but not ended, H halt, K cap), mx = farthest cell reached (offset in X),
 * the c+5 event list (as agBK_life; '*' = after the first arrival at c).  The run goes on to the first arrival at c
 * on a 0 cell (end F; BECONT's Q has B reading 0 at c).  With OUT=1 it prints cells c..c+5 and the tape from c+6 (= CONT(X)).  Env CAP. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *TBL[6][2] = {{"1RB","0LC"},{"1LA","0RD"},{"1LB","1LF"},{"0LA","0RE"},{"1RD","0RA"},{"1LD","---"}};
#define NT (1<<22)
static unsigned char tp[NT];
static char ln[1<<21], evb[1<<14];
int main(void){
  long cap=atol(getenv("CAP")?getenv("CAP"):"2000000000"); int OUT=getenv("OUT")?atoi(getenv("OUT")):0;
  int wr[6][2],mv[6][2],nx[6][2];
  for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*t=TBL[q][r]; if(t[0]=='-'){nx[q][r]=-1;continue;} wr[q][r]=t[0]-'0'; mv[q][r]=t[1]=='R'?1:-1; nx[q][r]=t[2]-'A';}
  const long c=64;
  while(fgets(ln,sizeof ln,stdin)){ int L=0; char *x=ln; while(*x==' ')x++; if(*x=='-') L=0; else while(x[L]=='0'||x[L]=='1') L++;
    long top=c+12+L+8; if(top+2000000>NT) top=NT-2000000; memset(tp,0,(size_t)(top+2000000));
    const char *pre="1001000"; for(int i=0;i<7;i++) tp[c+i]=pre[i]-'0';
    const char *p2="10110"; for(int i=0;i<5;i++) tp[c+7+i]=p2[i]-'0';
    for(int i=0;i<L;i++) tp[c+12+i]=x[i]-'0';
    long h=c+6; int q=1; long s; int open=0,kind=0,bad=0,ep=0,after=0; char endc='K', st0=0; int rd0=0; char win[5]; evb[0]=0; long mx=h;
    for(s=0;s<cap;s++){ int r=tp[h]; if(nx[q][r]<0){endc='H';break;} int m=mv[q][r];
      if(h==c+5&&m>0){ open=1; st0="ABCDEF"[q]; rd0=r; for(int i=0;i<4;i++) win[i]='0'+tp[c+1+i]; win[4]=0;
        kind=(q==4&&r==0)?((!strcmp(win,"0000"))?7:(!strcmp(win,"0100"))?9:0):0; }
      tp[h]=wr[q][r]; h+=m; q=nx[q][r]; if(h>mx)mx=h;
      if(m<0&&h==c+5&&open){ open=0; char rs="ABCDEF"[q]; if(!after&&(kind==7||kind==9)&&(rs=='B'||rs=='D')) bad=1;
        if(ep<(int)sizeof(evb)-40) ep+=sprintf(evb+ep,"%s%c%d:%s>%c%s",ep?",":"",st0,rd0,win,rs,after?"*":""); }
      if(h==c){ if(!after){ after=1; endc='E'; } if(tp[c]==0){ endc='F'; s++; break; } }
      if(h>=NT-2){endc='X';break;} }
    printf("%s end=%c%c t=%ld mx=%ld ev=%s", bad?"BAD":"ok", endc, q==1?'B':'?', s, mx-(c+12), evb);
    if(OUT){ printf(" pre="); for(int i=c;i<c+6;i++) putchar('0'+tp[i]); printf(" X'="); long e=mx+2; if(e<c+12+L+2) e=c+12+L+2; for(long i=c+6;i<e;i++) putchar('0'+tp[i]); }
    putchar('\n'); }
  return 0; }
