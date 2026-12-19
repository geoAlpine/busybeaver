/* agY_range.c (agent Y, 2026-12-19): the cells read between steps T1 and T2 of the run from blank.
 *   ./_build/agY_range SPEC T1 T2 [PAD]
 * prints the window [min head pos - PAD, max head pos + PAD] (positions from the left end at T2) as
 *   T1: LEFT STATE RIGHT   and   T2: LEFT STATE RIGHT   (head reads the first cell of RIGHT; window cells only) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ const char*line=v[1]; long long T1=atoll(v[2]),T2=atoll(v[3]); long PAD=c>4?atol(v[4]):0;
  long span=1L<<24; unsigned char*t=calloc(2*span,1),*t1=calloc(2*span,1); int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long p=span,lo=p,hi=p,mn=0,mx=0,p1=0; int st=0,st1=0;
  for(long long i=0;i<=T2;i++){ if(i==T1){memcpy(t1,t,2*span);p1=p;st1=st;mn=mx=p;} if(i>=T1){ if(p<mn)mn=p; if(p>mx)mx=p; }
    if(i==T2)break; int x=t[p]; if(H[st][x]){printf("HALT at %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
  long a=mn-PAD,b=mx+PAD; printf("window %ld..%ld (from left end %ld)\n",a-lo,b-lo,lo);
  printf("T1 "); for(long q=a;q<=b;q++){ if(q==p1) printf(" %c ",'A'+st1); putchar('0'+t1[q]); } printf("\n");
  printf("T2 "); for(long q=a;q<=b;q++){ if(q==p) printf(" %c ",'A'+st); putchar('0'+t[q]); } printf("\n");
}
