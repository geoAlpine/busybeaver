/* agAW_pert.c (agent AW, 2026-12-19): #10 1RB0LD_0RC0LE_1RD1RA_0RE1RF_1LF0RC_0LA--- started from a left-visit tape given in
 * gap code (tokens "g" or "w^r", w a gap word such as 2, 110, 12, 01; each gap g = one 1 followed by g 0s; a final 1 is added).
 * The head starts on cell 2 (the third cell, a 1) in state A, as at every left visit of the real run (RAW: 10[A1]0...).
 * Usage: ./agAW_pert MAXSTEPS "1 1 2^7 110^5 2^3 110^400"     prints  HALT <steps>  or  NOHALT <steps> <left visits>
 * env LV=1: also print the gap code at the next left visit(s) (head within 3 cells of the left end, alternating as agAV_ends). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char *t;
int main(int c,char**v){ const char*line="1RB0LD_0RC0LE_1RD1RA_0RE1RF_1LF0RC_0LA---";
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long long MAX=atoll(v[1]); long span=1L<<25; t=calloc(2*span,1); long p0=span, q=p0;
  char *s=strdup(v[2]); for(char*tok=strtok(s," ");tok;tok=strtok(0," ")){ char w[64]; long r=1; char*h=strchr(tok,'^');
    if(h){ memcpy(w,tok,h-tok); w[h-tok]=0; r=atol(h+1);} else strcpy(w,tok);
    for(long k=0;k<r;k++) for(char*x=w;*x;x++){ t[q++]=1; q+=*x-'0'; } }
  t[q]=1; long lo=p0,hi=q; long p=p0+2; int st=0; int lvmax=getenv("LV")?atoi(getenv("LV")):0, nlv=0, armed=1;
  for(long long i=1;i<=MAX;i++){ int x=t[p]; if(H[st][x]){ printf("HALT %lld  pos %ld state %c\n",i,p-lo,'A'+st); return 0; }
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p;
    if(armed!=1 && p-lo<3){ armed=1; nlv++;
      if(nlv<=lvmax){ printf("LV %lld:",i); long last=-1; int gp[1<<16]; long ng=0; (void)gp;
        for(long k=lo;k<=hi;k++) if(t[k]){ if(last>=0){ long g=k-last-1; printf(" %ld",g);} last=k; } printf("\n"); }
      else if(lvmax && nlv>lvmax){ printf("NOHALT %lld %d\n",i,nlv); return 0; } }
    else if(armed!=2 && hi-p<3) armed=2; }
  printf("NOHALT %lld %d\n",MAX,nlv); return 0; }
