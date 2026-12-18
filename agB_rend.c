/* agB_rend.c: at every new right record print step, state, and the last 14 cells (C) */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,hi=S;int st=0;
 for(long long i=0;i<N;i++){int x=t[p]; if(H[st][x]){printf("HALT\n");return 0;} t[p]=W[st][x];p+=M[st][x];st=X[st][x];
  if(p>hi){hi=p; printf("%12lld %c ",i+1,'A'+st); for(long u=hi-13;u<=hi;u++) putchar(u==p?'*':'0'+t[u]); putchar('\n');}}
}
