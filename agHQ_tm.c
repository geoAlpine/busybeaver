/* agHQ tiny plain-TM runner: tmrun "<tape with [x] at head>" STATE MAXSTEPS STOPSTATE
   runs F08 from the given tape; stops at the first step >= 1 where the machine is in STOPSTATE on the same
   cell-reading-0 condition given by env STOPREAD (default any) and the head is at env STOPOFF (offset from start head; default any). Prints the tape. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 20000
static unsigned char c[N];
int main(int argc,char**argv){ const char*T=argv[1]; int st=argv[2][0]-'A'; long mx=atol(argv[3]); int stop=argv[4][0]-'A';
  long p=N/2,h=-1,k=0; for(const char*q=T;*q;q++){ if(*q=='['){h=p+k;continue;} if(*q==']'||*q==' ') continue; c[p+k]=*q-'0'; k++; }
  long h0=h; int want = getenv("STOPOFF")? atoi(getenv("STOPOFF")) : -99999;
  /* table: A0 1RB A1 0RF B0 1LC B1 1LF C0 1RD C1 1LC D0 halt D1 1RE E0 0RC E1 1RF F0 1RA F1 0LB */
  int W[6][2]={{1,0},{1,1},{1,1},{-1,1},{0,1},{1,0}}; int M[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}}; int S[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
  for(long s=1;s<=mx;s++){ int r=c[h]; if(st==3&&r==0){ printf("HALT at %ld\n",s); return 0; } int w=W[st][r], m=M[st][r], ns=S[st][r]; c[h]=w; h+=m; st=ns;
    if(st==stop && (want==-99999 || h-h0==want)){ long lo=N,hi=0; for(long i=0;i<N;i++) if(c[i]){ if(i<lo)lo=i; if(i>hi)hi=i; } if(h<lo) lo=h; if(h>hi) hi=h;
      printf("step %ld state %c off %ld: ",s,'A'+st,h-h0); for(long i=lo-2;i<=hi+2;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); return 0; } }
  printf("no stop\n"); return 0; }
