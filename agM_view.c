/* agM_view.c (agent M): candidate 5. From step T0, every D steps, K lines: fixed absolute window [A,B];
   head cell shown as 'O' (0) or 'I' (1).  ./agM_view T0 D K A B */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T0=atoll(v[1]),D=atoll(v[2]),K=atoll(v[3]); long A=atol(v[4]),B=atol(v[5]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S;int st=0;long long next=T0,cnt=0;
 for(long long i=0;;i++){ if(i==next){ printf("%10lld %c %4ld ",i,'A'+st,p-S); for(long u=S+A;u<=S+B;u++){ if(u==p) putchar(t[u]?'I':'O'); else putchar('0'+t[u]);} putchar('\n'); next+=D; if(++cnt>=K) break;}
  int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;} t[p]=W[st][x];p+=M[st][x];st=X[st][x];}
}
