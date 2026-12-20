/* agCL_trace.c (agent CL, 2026-12-20): trace F09-like machine from canonical C(W) to the next canonical configuration.
 *   ./_build/agCL_trace SPEC W N MODE      MODE: t = print at every turn (direction change), a = every step
 * Output lines: step state tape-with-head-marked  ('[' before head cell). Tape printed from leftmost visited to rightmost. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wr[6][2], D[6][2], S[6][2], H[6][2];
#define SP 100000
static unsigned char t[2*SP];
static void pr(long long i, int q, long p, long lo, long hi){ printf("%lld %c ", i, 'A'+q); for(long x=lo;x<=hi;x++){ if(x==p) putchar('['); putchar('0'+t[x]); } putchar('\n'); }
int main(int c, char **v){
  const char *s=v[1]; const char *w=v[2]; long long N=atoll(v[3]); char mode=v[4][0];
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b; H[q][b]=f[0]=='-'; Wr[q][b]=H[q][b]?0:f[0]-'0'; D[q][b]=f[1]=='R'?1:-1; S[q][b]=H[q][b]?0:f[2]-'A';}
  long p=SP, x=SP; t[x++]=0;t[x++]=0; for(const char*q=w;*q;q++){t[x++]=1;t[x++]=(*q=='1');} t[x++]=1;t[x++]=1;
  long lo=p, hi=x-1; int q=2; int lastd=0;
  pr(0,q,p,lo,hi);
  for(long long i=1;i<=N;i++){
    int b=t[p]; if(H[q][b]){ printf("HALT %lld\n",i); pr(i,q,p,lo,hi); return 0; }
    int d=D[q][b];
    if(mode=='t' && lastd && d!=lastd) pr(i-1,q,p,lo,hi);
    lastd=d; t[p]=Wr[q][b]; p+=d; q=S[q][b]; if(p<lo)lo=p; if(p>hi)hi=p;
    if(mode=='a') pr(i,q,p,lo,hi);
    if(q==2){ /* canonical test */
      int ok=1; for(long y=lo;y<p;y++) if(t[y]){ok=0;break;}
      if(ok && t[p]==0 && t[p+1]==0){ long r=hi; while(r>p&&!t[r]) r--; long len=r-p-1; if(len>=2 && len%2==0){ for(long y=p+2;y<=r;y+=2) if(t[y]!=1){ok=0;break;} if(ok && t[r]==1){ printf("CANON %lld\n",i); pr(i,q,p,lo,hi); return 0; } } }
    }
  }
  printf("LIMIT\n"); return 0;
}
