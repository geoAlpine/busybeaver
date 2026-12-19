/* agBK_life.c -- agent BK. Machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.  Own simulator (written from the
 * machine table) for (Pi) pair lives.  stdin: lines "n Z" (n odd >= 1, Z a 0/1 word or '-' for empty), blank after Z.
 * Birth (Lemma C (ii)): state A at c, tape ... 1 [0] 1 1 0 w, w = 11 (011)^(n-2) 0 1 Z  (n >= 3)  or  w = 1 Z  (n = 1).
 * Runs until the head first arrives at c (AGBA life end), then on to the first arrival at c-1.
 * Every excursion from c+5 (right move from c+5) is recorded with its start transition, the window c+1..c+4 and the
 * return state (next arrival at c+5 from c+6).  P7 = E0 with window 0000, P9 = E0 with window 0100.
 * BAD = a P7/P9 return in B or D (before the first arrival at c).  Output per line:
 *   ok|BAD  end=E(c reached)/H(halt)/K(cap)  ev=<list>   (ev: <start><read>:<window>><ret>, '*' after first arrival at c)
 * Env: CAP (default 2e9), EV=0 to suppress the event list. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* A0 1RB  A1 0LC  B0 1LA  B1 0RD  C0 1LB  C1 1LF  D0 0LA  D1 0RE  E0 1RD  E1 0RA  F0 1LD  F1 halt */
static const char *TBL[6][2] = {{"1RB","0LC"},{"1LA","0RD"},{"1LB","1LF"},{"0LA","0RE"},{"1RD","0RA"},{"1LD","---"}};
#define NT (1<<22)
static unsigned char tp[NT];
static char ln[1<<20], wbuf[1<<20], evb[1<<16];
int main(void){
  long cap = atol(getenv("CAP")?getenv("CAP"):"2000000000"); int EV = getenv("EV")?atoi(getenv("EV")):1;
  int wr[6][2], mv[6][2], nx[6][2];
  for(int q=0;q<6;q++) for(int r=0;r<2;r++){ const char*t=TBL[q][r]; if(t[0]=='-'){ nx[q][r]=-1; continue; }
    wr[q][r]=t[0]-'0'; mv[q][r]=(t[1]=='R')?1:-1; nx[q][r]=t[2]-'A'; }
  const long c = 64;
  while(fgets(ln,sizeof ln,stdin)){
    int n; char z[1<<19]; static char zz[1<<19];
    if(sscanf(ln,"%d %s",&n,zz)!=2) continue;
    if(zz[0]=='-') zz[0]=0;
    wbuf[0]=0; int L=0;
    if(n==1){ wbuf[L++]='1'; } else { wbuf[L++]='1'; wbuf[L++]='1'; for(int i=0;i<n-2;i++){ wbuf[L++]='0'; wbuf[L++]='1'; wbuf[L++]='1'; } wbuf[L++]='0'; wbuf[L++]='1'; }
    for(int i=0; zz[i]; i++) wbuf[L++]=zz[i];
    (void)z;
    memset(tp,0,(size_t)(c+8+L+1000000 < NT ? c+8+L+1000000 : NT));
    tp[c-1]=1; tp[c]=0; tp[c+1]=1; tp[c+2]=1; tp[c+3]=0; for(int i=0;i<L;i++) tp[c+4+i]=wbuf[i]-'0';
    long h=c; int q=0; long s; int open=0, kind=0, bad=0, after=0; char endc='K'; int ep=0; evb[0]=0;
    char st0=0; int rd0=0; char win[5];
    for(s=0; s<cap; s++){
      int r=tp[h]; if(nx[q][r]<0){ endc='H'; break; }
      int m=mv[q][r];
      if(h==c+5 && m>0){ open=1; st0="ABCDEF"[q]; rd0=r; for(int i=0;i<4;i++) win[i]='0'+tp[c+1+i]; win[4]=0;
        kind = (q==4 && r==0) ? ((strcmp(win,"0000")==0)?7:(strcmp(win,"0100")==0)?9:0) : 0; }
      tp[h]=wr[q][r]; h+=m; q=nx[q][r];
      if(m<0 && h==c+5 && open){ open=0; char rs="ABCDEF"[q];
        if(!after && (kind==7||kind==9) && (rs=='B'||rs=='D')) bad=1;
        if(EV && ep < (int)sizeof(evb)-40) ep += sprintf(evb+ep,"%s%c%d:%s>%c%s", ep?",":"", st0, rd0, win, rs, after?"*":""); }
      if(h==c && !after){ after=1; if(endc=='K') endc='E'; }
      if(h==c-1){ s++; break; }
      if(h<=0 || h>=NT-2){ endc='X'; break; } }
    if(s>=cap) endc='K';
    printf("%s end=%c t=%ld%s%s\n", bad?"BAD":"ok", endc, s, EV?" ev=":"", EV?evb:"");
    fflush(stdout); }
  return 0; }
