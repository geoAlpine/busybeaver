/* agH_ctxs.c (agent H): at every step between T0 and T1 (every K-th), print state, head cell, and the left
 * context read LEFTWARD from the head and the right context read RIGHTWARD (head cell excluded), as run-length
 * lists  (b:len ...), up to the end of the visited region.   ./agH_ctxs SPEC T0 T1 K */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T0=atoll(v[2]),T1=atoll(v[3]),K=atoll(v[4]);
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<22; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0;
  for(long long i=0;i<=T1;i++){
    if(i>=T0 && (i-T0)%K==0){ printf("%c%d L:",'A'+st,t[p]);
      for(long q=p-1;q>=lo;){ int b=t[q]; long r=0; while(q>=lo&&t[q]==b){r++;q--;} printf(" %d%ld",b,r);} printf(" | R:");
      for(long q=p+1;q<=hi;){ int b=t[q]; long r=0; while(q<=hi&&t[q]==b){r++;q++;} printf(" %d%ld",b,r);} printf("\n"); }
    int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
}
