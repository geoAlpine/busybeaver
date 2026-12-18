/* agA_view.c: print tape with head at every width record (L/R) for steps in [T0,T1] */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]),T1=atoll(v[3]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 for(long long i=0;i<=T1;i++){int x=t[p];if(H[st][x]){printf("HALT %lld\n",i);return 0;}
  t[p]=W[st][x];p+=M[st][x];st=X[st][x];int rec=0;if(p<lo){lo=p;rec='L';}if(p>hi){hi=p;rec='R';}
  if(rec&&i>=T0){printf("%10lld %c %c ",i+1,rec,'A'+st);for(long u=lo;u<=hi;u++){if(u==p)putchar('[');putchar('0'+t[u]);if(u==p)putchar(']');}putchar('\n');}}
}
