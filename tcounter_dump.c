/* tcounter_dump.c (2026-12-18, bear): run SPEC from blank for T steps and write the tape as runs:
 * "state headoffset" then the run-length list "v:n v:n ..." over [lo, hi] (offsets from lo).
 *   ./tcounter_dump SPEC T > file */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v){
  const char *s=v[1]; long long T=atoll(v[2]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long M=1L<<28; unsigned char*t=calloc(M,1); long p=1000000,hi=p,lo=p; int st=0;
  for(long long i=1;i<=T;i++){int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x]; if(p<lo)lo=p; if(p>hi)hi=p; }
  printf("%c %ld %ld\n",'A'+st,p-lo,hi-lo);
  for(long q=lo;q<=hi;){ long r=q; while(r<=hi && t[r]==t[q]) r++; printf("%d:%ld ",t[q],r-q); q=r; }
  printf("\n");
}
