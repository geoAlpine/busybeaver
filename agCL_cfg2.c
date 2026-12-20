/* agCL_cfg2.c (agent CL, 2026-12-20): like agCL_cfg but starts from a C-configuration "L Z W" (as agCL_rand)
 *   ./_build/agCL_cfg2 SPEC L Z W N MAXOUT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wr[6][2], D[6][2], S[6][2], H[6][2];
#define SP 4000000
static unsigned char t[2*SP];
int main(int c, char **v){
  const char *s=v[1]; long long N=atoll(v[5]); long long MX=atoll(v[6]);
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b; H[q][b]=f[0]=='-'; Wr[q][b]=H[q][b]?0:f[0]-'0'; D[q][b]=f[1]=='R'?1:-1; S[q][b]=H[q][b]?0:f[2]-'A';}
  long x=SP; if(strcmp(v[2],"-")) for(char*q=v[2];*q;q++) t[x++]=*q-'0';
  long p=x; t[x++]=0; if(v[3][0]=='0') t[x++]=0; if(strcmp(v[4],"-")) for(char*q=v[4];*q;q++){t[x++]=1;t[x++]=*q=='1';} t[x++]=1;t[x++]=1;
  long lo=SP, hi=x-1; int q=2; long long no=0;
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
      if(++no>=MX) return 0;
    }
  }
  printf("LIMIT\n"); return 0;
}
