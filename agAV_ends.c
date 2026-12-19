/* agAV_ends.c (agent AV, 2026-12-19): plain simulator of #10 1RB0LD_0RC0LE_1RD1RA_0RE1RF_1LF0RC_0LA---.
 *   ./agAV_ends T0 T1 E MODE : MODE 1 = print the tape when the head comes within E cells of the LEFT end of the written
 *   tape (alternating with the right end), MODE 2 = right end, 3 = both, 4 = every turning point of the head (a turn = moved
 *   E cells back from the running extreme).  Output: the GAP code (number of 0s between consecutive 1s, periodic runs
 *   compressed as w^r), head marked <H>; env RAW=1 prints raw cells with the head as [Sc]. */
/* plain sim of #10; print gap representation (head marked as [Sg] before its gap position) each time the head
   reaches within E cells of the left or right end of the written tape (alternating), for T in [T0,T1]. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],D[6][2],S[6][2],H[6][2];
static unsigned char *t; static int gp[1<<24];
static int RAW;
static void dump(long long T,char side,long lo,long hi,long p,int st){
  if(RAW){ printf("%lld %c %c ",T,side,'A'+st); for(long i=lo;i<=hi;i++){ if(i==p) printf("[%c%d]",'A'+st,t[i]); else putchar('0'+t[i]); } printf("\n"); return; }
  long ng=0,last=-1,hg=-1; for(long i=lo;i<=hi;i++){ if(i==p) hg=ng; if(t[i]){ if(last>=0) gp[ng++]=(int)(i-last-1); last=i; } }
  printf("%lld %c %c@%ld/%ld:",T,side,'A'+st,hg,ng);
  long i=0; while(i<ng){ int done=0;
   if(i==hg) printf(" <H>");
   for(int pp=1;pp<=3&&!done;pp++){ long r=1; while(i+(r+1)*pp<=ng && !memcmp(gp+i,gp+i+r*pp,pp*sizeof(int)) && !(hg>i && hg<i+(r+1)*pp)) r++;
     if(r>=3){ printf(" "); for(int q=0;q<pp;q++) printf("%d",gp[i+q]); printf("^%ld",r); i+=r*pp; done=1; } }
   if(!done){ printf(" %d",gp[i]); i++; } }
  printf("\n"); }
int main(int c,char**v){ const char*line="1RB0LD_0RC0LE_1RD1RA_0RE1RF_1LF0RC_0LA---";
  long long T0=atoll(v[1]),T1=atoll(v[2]); int E=atoi(v[3]); int mode=c>4?atoi(v[4]):3; RAW=getenv("RAW")!=0;
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<26; t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0; int armed=0;
  for(long long i=1;i<=T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p;
    if(mode==4){ static long ext=-1; static int dir=1; if(ext<0) ext=p;
      if(dir>0){ if(p>ext) ext=p; else if(ext-p>E){ if(i>=T0) dump(i,'r',lo,hi,p,st); dir=-1; ext=p; } }
      else { if(p<ext) ext=p; else if(p-ext>E){ if(i>=T0) dump(i,'l',lo,hi,p,st); dir=1; ext=p; } }
      continue; }
    if(armed!=1 && p-lo<E){ armed=1; if(i>=T0 && (mode&1)) dump(i,'L',lo,hi,p,st); }
    else if(armed!=2 && hi-p<E){ armed=2; if(i>=T0 && (mode&2)) dump(i,'R',lo,hi,p,st); }
  }
}
