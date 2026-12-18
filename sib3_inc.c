/* sib3_inc.c (2026-12-18, bear): one increment of S3 = 1RB0LA_1RC---_0LD1RD_0RB0RE_0RF0LD_1LF0LA (copied from tcounter_inc.c for M1)'s low window, on a detached tape.
 * stdin: words of digits (e.g. "3232"), each = the window  1^PAD 0 0 1^d1 0 1^d2 0 ... 1^dn 0 0, head on the
 * last 0, state B.  Runs until the next right record in state B after which the head had come back to within
 * 2 cells of the window's first 0 ("full sweep"); prints the new window word the same way.
 * Status: INC (full sweep), CARRY (head went more than 3 cells left of the window start: the overflow),
 * HALT, CAP.     ./tcounter_inc [CAP]   (SPEC fixed: M1) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC="1RB0LA_1RC---_0LD1RD_0RB0RE_0RF0LD_1LF0LA";
int main(int c, char **v){
  long long CAP = c>1 ? atoll(v[1]) : 100000000LL;
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=SPEC+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  static char line[100000]; long M=1<<22; unsigned char *t=malloc(M);
  while(fgets(line,sizeof line,stdin)){
    line[strcspn(line,"\r\n")]=0; if(!*line) continue;
    memset(t,0,M); long PAD=2000, q=1000; memset(t+q,1,PAD); q+=PAD;
    long ws=q; q+=2;                       /* 0 0 */
    for(char*ch=line;*ch;ch++){ int d=*ch-'0'; memset(t+q,1,d); q+=d; q+=1; }
    t[q++]=1; q+=1;                         /* S3 window ends  ... 1^dn 0 1 0 : head on the last 0 */
    long p=q-1, hi=q-1, minp=p; int st=2; long long i; const char*status="CAP";
    for(i=1;i<=CAP;i++){ int x=t[p]; if(H[st][x]){status="HALT";break;}
      t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
      if(p<minp) minp=p;
      if(p<ws-3){status="CARRY";break;}
      if(p>hi){ hi=p; if(st==2 && minp<=ws+2){status="INC";break;} }
      if(p>=M-2){status="TAPEEND";break;} }
    printf("%s %s %lld ",line,status,i);
    if(!strcmp(status,"INC")){
      /* find window start: first 0 at or after ws-3 */
      long r=ws-3; while(t[r]) r++;
      long last=-1; for(long u=r;u<=hi;u++) if(!t[u]){ if(last>=0) printf("%ld",u-last-1); last=u; }
      printf(" |shift=%ld", r-ws);
    }
    printf("\n"); fflush(stdout);
  }
}
