/* agA_steps.c: print the tape from offset O (cells from the first 1) at every step in [T0,T1], head marked */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]),T1=atoll(v[3]);int O=atoi(v[4]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 for(long long i=0;i<=T1;i++){
  if(i>=T0){long a=lo;while(a<hi&&!t[a])a++; printf("%9lld %c ",i,'A'+st); for(long u=a+O;u<=hi;u++){ if(u==p) printf("[%d]",t[u]); else putchar('0'+t[u]); } putchar('\n');}
  int x=t[p];if(H[st][x]){printf("HALT\n");return 0;} t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
}
