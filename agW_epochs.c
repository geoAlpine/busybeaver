/* agW_epochs.c (agent W, 2026-12-19): print the tape as runs (symbol:length) at each width record on one side.
 *   ./_build/agW_epochs SPEC N SIDE(L|R) [MAXRUNS] [G]   G>0: instead print the raw tape (head as state letter)
 *   at records whose time exceeds (1+G) x the previous record time on that side (epoch starts)
 * line out: t width state headpos-from-left | runs (head cell shown as [state]) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ const char*line=v[1]; long long N=atoll(v[2]); char side=v[3][0]; int MR=c>4?atoi(v[4]):80; double G=c>5?atof(v[5]):0; long long last=0;
  long span=1L<<24; unsigned char*t=calloc(2*span,1);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long p=span,lo=p,hi=p; int st=0;
  for(long long i=1;i<=N;i++){ int x=t[p]; if(H[st][x]){printf("HALT at %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x]; int rec=0;
    if(p>hi){hi=p; rec=(side=='R');} else if(p<lo){lo=p; rec=(side=='L');}
    if(lo<2||hi>2*span-2){printf("OVF\n");return 0;}
    if(rec&&G>0){ int show=(double)i>(1.0+G)*(double)last; last=i; if(show){ printf("%lld w=%ld %c | ",i,hi-lo+1,'A'+st); for(long q=lo;q<=hi;q++){ if(q==p) putchar('A'+st); putchar('0'+t[q]); } printf("\n"); fflush(stdout);} rec=0; }
    if(rec){ printf("%lld w=%ld %c |",i,hi-lo+1,'A'+st); int nr=0; long q=lo;
      while(q<=hi&&nr<MR){ if(q==p){printf(" [%c%d]",'A'+st,t[q]); q++; nr++; continue;}
        int s=t[q]; long r=q; while(r<=hi&&t[r]==s&&r!=p) r++; printf(" %d^%ld",s,r-q); q=r; nr++; }
      if(q<=hi) printf(" ..."); printf("\n"); fflush(stdout);} }
}
