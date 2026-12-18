/* agH_home.c (agent H): print the tape each time the machine is in state Q with the head at the cell just
 * left of the right end of the 1-free... (generic): each time state==Q and the next state is QN (a given
 * transition) and the step moves left, between T0 and T1, with the head position shown.  ./agH_home SPEC T0 T1 Q QN */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T0=atoll(v[2]),T1=atoll(v[3]); int Q=v[4][0]-'A', QN=v[5][0]-'A';
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<22; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0;
  for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT\n");return 0;}
    if(i>=T0 && st==Q && S[st][x]==QN){ printf("%10lld %4ld ",i,p-lo); for(long q=lo;q<=hi;q++) putchar(q==p?'a'+st:'0'+t[q]); putchar('\n'); }
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
}
