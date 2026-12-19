/* agBT_life.c -- agent BT, 2026-12-20. Machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * Own simulator (written from the machine table) for one pair life from a type-(ii) birth.
 * stdin: lines "w" (0/1 word, '-' = empty), blank after w.  Birth: state A at c, tape ... 1 [0] 1 1 0 w.
 * Runs until the head first arrives at c (AGBA life end), then on to the first arrival at c-1 (or cap/halt).
 * Every excursion from c+5 (right move from c+5) is recorded: start state+read, window c+1..c+4, return state
 * (next arrival at c+5 from c+6).  P7 = E0 with window 0000, P9 = E0 with window 0100.
 * BAD = a P7/P9 return in B or D before the first arrival at c.  Also counts Z/P1/P3 events with head in c+2..c+4
 * (danger offsets of AGBA) before the life end.
 * Output: ok|BAD end=E|H|K|X t=<steps> st=<state at first arrival at c> hmax=<farthest cell reached before the life end, as an index into w> ev=<list> [TAPE=1: tape c.. at first arrival]
 * Env: CAP (default 2e9), EV=0, TAPE=1. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* A0 1RB  A1 0LC  B0 1LA  B1 0RD  C0 1LB  C1 1LF  D0 0LA  D1 0RE  E0 1RD  E1 0RA  F0 1LD  F1 halt */
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<24)
static unsigned char tp[NT];
static char ln[1<<22], evb[1<<16];
int main(void){
  long cap = atol(getenv("CAP")?getenv("CAP"):"2000000000"); int EV = getenv("EV")?atoi(getenv("EV")):1;
  int TAPE = getenv("TAPE")?1:0;
  const long c = 64;
  while(fgets(ln,sizeof ln,stdin)){
    long L=0; char *w=ln; while(*w==' ') w++;
    if(*w=='-') { L=0; } else while(w[L]=='0'||w[L]=='1') L++;
    if(c+8+L+4000000 > NT) { printf("TOOLONG\n"); continue; }
    memset(tp,0,(size_t)(c+8+L+4000000));
    tp[c-1]=1; tp[c]=0; tp[c+1]=1; tp[c+2]=1; tp[c+3]=0; for(long i=0;i<L;i++) tp[c+4+i]=w[i]-'0';
    long h=c; int q=0; long s; int open=0, kind=0, bad=0, after=0, dng=0; char endc='K'; int ep=0; evb[0]=0;
    char st0=0; int rd0=0; char win[5]; char stc='-'; long hmax=c, hmaxc=c;
    for(s=0; s<cap; s++){
      int r=tp[h]; if(NX[q][r]<0){ endc='H'; break; }
      if(!after && h>=c+2 && h<=c+4){
        if((q==1||q==3) && r==0 && tp[h-3]&&tp[h-2]) dng|=1;
        if((q==0||q==4) && r==0 && tp[h-5]&&tp[h-4]&&!tp[h-2]&&!tp[h-1]) dng|=2;
        if(q==4 && r==1 && tp[h-4]&&tp[h-3]) dng|=4; }
      int m=MV[q][r];
      if(h==c+5 && m>0){ open=1; st0="ABCDEF"[q]; rd0=r; for(int i=0;i<4;i++) win[i]='0'+tp[c+1+i]; win[4]=0;
        kind = (q==4 && r==0) ? ((strcmp(win,"0000")==0)?7:(strcmp(win,"0100")==0)?9:0) : 0; }
      tp[h]=WR[q][r]; h+=m; q=NX[q][r];
      if(h>hmax) hmax=h;
      if(m<0 && h==c+5 && open){ open=0; char rs="ABCDEF"[q];
        if(getenv("TAPEX") && ep==0){ long last=hmax+2; while(last>c && !tp[last]) last--; printf("TAPEX %c ",rs); for(long u=c;u<=last;u++){ if(u==c+6) putchar('|'); putchar('0'+tp[u]); } printf("\n"); }
        if(!after && (kind==7||kind==9) && (rs=='B'||rs=='D')) bad=1;
        if(EV && ep < (int)sizeof(evb)-40) ep += sprintf(evb+ep,"%s%c%d:%s>%c%s", ep?",":"", st0, rd0, win, rs, after?"*":""); }
      if(h==c && !after){ after=1; hmaxc=hmax; stc="ABCDEF"[q]; if(endc=='K') endc='E';
        if(TAPE){ long last=(hmax+2>c+4+L+2?hmax+2:c+4+L+2); while(last>c && !tp[last]) last--; printf("TAPEC "); for(long u=c;u<=last;u++) putchar('0'+tp[u]); printf("\n"); } }
      if(h==c-1){ s++; if(getenv("TAPE1")){ long last=hmax+2; while(last>c && !tp[last]) last--; printf("TAPE1 %c ","ABCDEF"[q]); for(long u=c-1;u<=last;u++) putchar('0'+tp[u]); printf("\n"); } break; }
      if(h<=1 || h>=NT-2){ endc='X'; break; } }
    if(s>=cap) endc='K';
    printf("%s end=%c t=%ld st=%c dng=%d hmax=%ld%s%s\n", bad?"BAD":"ok", endc, s, stc, dng, hmaxc-(c+4), EV?" ev=":"", EV?evb:"");
    fflush(stdout); }
  return 0; }
