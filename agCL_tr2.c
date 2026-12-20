/* agCL_tr2.c (agent CL, 2026-12-20): trace from a C-configuration "L Z W" (as agCL_rand), every step, N steps. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wr[6][2], D[6][2], S[6][2], H[6][2];
#define SP 100000
static unsigned char t[2*SP];
int main(int c, char **v){
  const char *s=v[1]; long long N=atoll(v[5]);
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b; H[q][b]=f[0]=='-'; Wr[q][b]=H[q][b]?0:f[0]-'0'; D[q][b]=f[1]=='R'?1:-1; S[q][b]=H[q][b]?0:f[2]-'A';}
  long x=SP; if(strcmp(v[2],"-")) for(char*q=v[2];*q;q++) t[x++]=*q-'0';
  long p=x; t[x++]=0; if(v[3][0]=='0') t[x++]=0; if(strcmp(v[4],"-")) for(char*q=v[4];*q;q++){t[x++]=1;t[x++]=*q=='1';} t[x++]=1;t[x++]=1;
  long lo=SP, hi=x-1; int q=2;
  for(long long i=0;i<=N;i++){
    printf("%3lld %c ",i,'A'+q); for(long y=lo;y<=hi;y++){ if(y==p) putchar('['); putchar('0'+t[y]); if(y==p) putchar(']'); } putchar('\n');
    int b=t[p]; if(H[q][b]){ printf("HALT\n"); return 0; }
    t[p]=Wr[q][b]; p+=D[q][b]; q=S[q][b]; if(p<lo)lo=p; if(p>hi)hi=p;
  }
  return 0;
}
