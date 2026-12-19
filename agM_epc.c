/* agM_epc.c (agent M): candidate 5. For each epoch (between consecutive new left records in state A), print the
   counts of every (state,read) transition and the epoch length. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T=atoll(v[1]); long long C[6][2]; memset(C,0,sizeof C); long long last=0;
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 for(long long i=0;i<T;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;} C[st][x]++; t[p]=W[st][x];p+=M[st][x];st=X[st][x];
  if(p>hi){hi=p; printf("  right record %lld at %ld\n",i+1,p-S);}
  if(p<lo){lo=p; if(st==0){ printf("%11lld len %10lld lo %4ld |",i+1,i+1-last,p-S); for(int f=0;f<6;f++)for(int b=0;b<2;b++)printf(" %lld",C[f][b]); printf("\n"); memset(C,0,sizeof C); last=i+1;}}}
}
