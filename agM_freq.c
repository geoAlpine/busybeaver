/* agM_freq.c (agent M): candidate 5. Count (state,read) transitions in [T0,T1). */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T0=atoll(v[1]),T1=atoll(v[2]); long long C[6][2]={{0}};
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S;int st=0;
 for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;} if(i>=T0)C[st][x]++; t[p]=W[st][x];p+=M[st][x];st=X[st][x];}
 for(int f=0;f<6;f++)printf("%c0 %lld  %c1 %lld\n",'A'+f,C[f][0],'A'+f,C[f][1]);
}
