/* agM_run.c (agent M): candidate 5. Run from a given tape until the next new left record in state A
   (epoch start), a halt, or CAP steps.  Input: argv[1] state letter, argv[2] tape word with the head cell
   marked by '[x]'.  Blank beyond.  Output: "EPOCH steps tape" | "HALT steps tape" | "CAP steps".
   Also counts right records (cells beyond the initial right end).  With argv[4]="all", prints every epoch
   start until CAP.  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<22; unsigned char*t=calloc(2*S,1); long p=-1,q=S; int st=v[1][0]-'A';
 for(const char*w=v[2];*w;w++){ if(*w=='['){p=q;continue;} if(*w==']')continue; t[q++]=*w-'0'; }
 long lo=S,hi=q-1; long long cap=atoll(v[3]); int all=c>4;
 for(long long i=0;i<cap;i++){ int x=t[p];
  if(H[st][x]){printf("HALT %lld ",i); for(long u=lo;u<=hi;u++){if(u==p)putchar('[');putchar('0'+t[u]);if(u==p)putchar(']');} printf("\n"); return 0;}
  t[p]=W[st][x];p+=M[st][x];st=X[st][x]; if(p>hi){hi=p;}
  if(p<lo){lo=p; if(st==0){ printf("EPOCH %lld %ld ",i+1,hi-S); for(long u=lo;u<=hi;u++){if(u==p)putchar('[');putchar('0'+t[u]);if(u==p)putchar(']');} printf("\n"); fflush(stdout); if(!all) return 0;}}
  if(p<10||p>2*S-10){printf("TAPE\n");return 1;}}
 printf("CAP %lld\n",cap); return 0;
}
