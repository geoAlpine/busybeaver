/* agCL_cfg.c (agent CL, 2026-12-20): from canonical C(W), list every "C-configuration" until the next canonical one:
 * state C, head on 0, and the tape right of the head is  [0] (1 b)* 1 1  then blank.  Prints
 *   step  <left cells from the first 1>  |  Z W    where Z = '0' if a second 0 follows the head ("C [0 0 ..") else '-',
 *   and W = the bits b (end marker dropped).
 *   ./_build/agCL_cfg SPEC W N */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wr[6][2], D[6][2], S[6][2], H[6][2];
#define SP 4000000
static unsigned char t[2*SP];
int main(int c, char **v){
  const char *s=v[1]; const char *w=v[2]; long long N=atoll(v[3]);
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b; H[q][b]=f[0]=='-'; Wr[q][b]=H[q][b]?0:f[0]-'0'; D[q][b]=f[1]=='R'?1:-1; S[q][b]=H[q][b]?0:f[2]-'A';}
  long p=SP, x=SP; t[x++]=0;t[x++]=0; for(const char*q=w;*q;q++){t[x++]=1;t[x++]=(*q=='1');} t[x++]=1;t[x++]=1;
  long lo=p, hi=x-1; int q=2;
  for(long long i=1;i<=N;i++){
    int b=t[p]; if(H[q][b]){ printf("HALT %lld\n",i); return 0; }
    t[p]=Wr[q][b]; p+=D[q][b]; q=S[q][b]; if(p<lo)lo=p; if(p>hi)hi=p;
    if(q==2 && t[p]==0){
      long r=hi; while(r>p&&!t[r]) r--;
      long st=p+1; int z=0; if(t[st]==0){z=1;st++;}
      long len=r-st+1; if(len<2||len%2) continue;
      int ok=1; for(long y=st;y<=r;y+=2) if(t[y]!=1){ok=0;break;}
      if(!ok||t[r]!=1) continue;
      long l0=lo; while(l0<p&&!t[l0]) l0++;
      printf("%lld ",i); for(long y=l0;y<p;y++) putchar('0'+t[y]); printf(" | %c ", z?'0':'-');
      for(long y=st;y<r-1;y+=2) putchar(t[y+1]?'1':'.'); putchar('\n');
      if(z && l0==p){ printf("CANON\n"); return 0; }
    }
  }
  printf("LIMIT\n"); return 0;
}
