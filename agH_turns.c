/* agH_turns.c (agent H): print the tape whenever the head comes within D cells of the left (or right) end
 * of the visited region, between steps T0 and T1.   ./agH_turns SPEC T0 T1 SIDE D [MAXLINES] */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T0=atoll(v[2]),T1=atoll(v[3]); char SIDE=v[4][0]; int D=atoi(v[5]); long ML=c>6?atol(v[6]):1000000;
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<22; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0; int near=0; long nl=0;
  for(long long i=1;i<=T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p;
    int nw = SIDE=='L' ? (p-lo<=D) : (hi-p<=D);
    if(i>=T0 && nw && !near){ printf("%12lld %c ",i,'A'+st); for(long q=lo;q<=hi;q++) putchar(q==p?'a'+st:'0'+t[q]); putchar('\n'); if(++nl>=ML) return 0;}
    near=nw; }
}
