/* agM_tr.c (agent M): candidate 5. For consecutive B0 events in [T0,T1): print the touched window
   (min..max visited, widened by W cells) before and after, with the head positions:
   "before_word head0 after_word head1 steps"  (head given as offset in the window). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T0=atoll(v[1]),T1=atoll(v[2]); int Wd=atoi(v[3]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1),*sv=calloc(2*S,1);long p=S;int st=0; long mn=0,mx=0,p0=-1; long long i0=0;
 for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
  if(st==1&&x==0){ if(p0>=0 && i0>=T0){ long a=mn-Wd,b=mx+Wd; for(long u=a;u<=b;u++)putchar('0'+sv[u]); printf(" %ld ",p0-a); for(long u=a;u<=b;u++)putchar('0'+t[u]); printf(" %ld %lld\n",p-a,i-i0);}
     memcpy(sv+S-400,t+S-400,800); p0=p; mn=mx=p; i0=i; }
  t[p]=W[st][x];p+=M[st][x];st=X[st][x]; if(p<mn)mn=p; if(p>mx)mx=p;}
}
