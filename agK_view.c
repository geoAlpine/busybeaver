/* agK_view.c (agent K): print the tape (head as letter) at every step in [T0,T1) where state==Q (or every
 * width record if Q=='R').  ./agK_view SPEC T0 T1 Q [EVERY] */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T0=atoll(v[2]),T1=atoll(v[3]); int Q=v[4][0]; long long EV=c>5?atoll(v[5]):1;
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<22; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0; long long cnt=0;
  for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    int rec=0;
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi){hi=p;rec=1;} if(p<lo){lo=p;rec=1;}
    if(i+1>=T0 && ((Q=='R'&&rec)||(Q!='R'&&st==Q-'A'))){ if(cnt++%EV) continue; printf("%10lld %c %4ld ",i+1,'A'+st,p-lo); for(long q=lo;q<=hi;q++) putchar(q==p?'a'+st:'0'+t[q]); putchar('\n'); }
  }
}
