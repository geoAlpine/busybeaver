/* agM_pos.c (agent M): candidate 5. Run to T1; from T0 print (every D steps) min/max head position over the block
   and the tape lo/hi, absolute coordinates (origin = start cell). */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T0=atoll(v[1]),T1=atoll(v[2]),D=atoll(v[3]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0; long mn=p,mx=p;
 for(long long i=0;i<T1;i++){ if(i>=T0 && (i-T0)%D==0){ if(i>T0) printf("%lld %ld %ld  lo %ld hi %ld\n",i,mn-S,mx-S,lo-S,hi-S); mn=mx=p;}
  int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;} t[p]=W[st][x];p+=M[st][x];st=X[st][x]; if(p<lo)lo=p; if(p>hi)hi=p; if(p<mn)mn=p; if(p>mx)mx=p;}
}
