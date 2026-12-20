/* agCL_dump.c (agent CL, 2026-12-20): sample configurations of a run from the blank tape.
 *   ./_build/agCL_dump SPEC N EVERY [T0]   prints "step state u|a|v" every EVERY steps from T0 (u = cells from the first 1
 *   (or head) to the head, a = head cell, v = cells after the head up to the last 1).  Also prints at every turn if EVERY<0 (|EVERY| = stride over turns). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wr[6][2], D[6][2], S[6][2], H[6][2];
#define SP (1L<<22)
static unsigned char t[2*SP];
int main(int c, char **v){
  const char *s=v[1]; long long N=atoll(v[2]); long long E=atoll(v[3]); long long T0=c>4?atoll(v[4]):0;
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b; H[q][b]=f[0]=='-'; Wr[q][b]=H[q][b]?0:f[0]-'0'; D[q][b]=f[1]=='R'?1:-1; S[q][b]=H[q][b]?0:f[2]-'A';}
  long p=SP, lo=SP, hi=SP; int q=0, lastd=0; long long nt=0;
  for(long long i=0;i<=N;i++){
    int pr=0;
    if(i>=T0){ if(E>0) pr = (i%E)==0; }
    int b=t[p]; if(H[q][b]){ printf("HALT %lld\n",i); return 0; }
    if(E<0 && i>=T0 && lastd && D[q][b]!=lastd){ nt++; pr = (nt % (-E))==0; }
    if(pr){ long l=lo; while(l<p&&!t[l]) l++; long r=hi; while(r>p&&!t[r]) r--; printf("%lld %c ",i,'A'+q); for(long y=l;y<p;y++) putchar('0'+t[y]); printf("|%d|",t[p]); for(long y=p+1;y<=r;y++) putchar('0'+t[y]); putchar('\n'); }
    lastd=D[q][b]; t[p]=Wr[q][b]; p+=D[q][b]; q=S[q][b]; if(p<lo)lo=p; if(p>hi)hi=p;
  }
  return 0;
}
