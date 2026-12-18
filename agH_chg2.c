/* agH_chg2.c (agent H): exact change counts per cell for steps T0..T1 (cells with count>0), with the final tape. */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T0=atoll(v[2]),T1=atoll(v[3]);
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<22; unsigned char*t=calloc(2*span,1); long long*ch=calloc(2*span,8); long p=span,lo=p,hi=p; int st=0;
  for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT\n");return 0;}
    if(i>=T0 && W[st][x]!=x) ch[p]++; t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
  for(long q=lo;q<=hi;q++) printf("%ld %d %lld\n", q-lo, t[q], ch[q]);
}
