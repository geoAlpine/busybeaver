/* agM_turn.c (agent M): candidate 5. Print the window [A,B] at every head turn (direction change) in [T0,T1):
   the line shows the configuration at the moment the turning transition is about to be applied. */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T0=atoll(v[1]),T1=atoll(v[2]); long A=atol(v[3]),B=atol(v[4]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S;int st=0; int dir=0;
 for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
  int nd=M[st][x];
  if(i>=T0 && nd!=dir){ printf("%10lld %c%d %4ld ",i,'A'+st,x,p-S); for(long u=S+A;u<=S+B;u++){ if(u==p) putchar(t[u]?'I':'O'); else putchar('0'+t[u]);} putchar('\n'); }
  dir=nd; t[p]=W[st][x];p+=M[st][x];st=X[st][x];}
}
