/* agM_ev.c (agent M): candidate 5. Print tape window [A,B] (absolute) at each occurrence of transition
   (state ST, read X) with step in [T0,T1).  ./agM_ev ST X T0 T1 A B [maxlines] */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 int ST=v[1][0]-'A', XR=atoi(v[2]); long long T0=atoll(v[3]),T1=atoll(v[4]); long A=atol(v[5]),B=atol(v[6]); long long mx=c>7?atoll(v[7]):1000000000;
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S;int st=0; long long n=0;
 for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
  if(i>=T0 && st==ST && x==XR){ printf("%10lld %4ld ",i,p-S); for(long u=S+A;u<=S+B;u++){if(u==p)putchar('[');putchar('0'+t[u]);if(u==p)putchar(']');} putchar('\n'); if(++n>=mx) return 0;}
  t[p]=W[st][x];p+=M[st][x];st=X[st][x];}
}
