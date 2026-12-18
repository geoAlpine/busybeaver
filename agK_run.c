/* agK_run.c (agent K): run SPEC from a given tape (string of 0/1 with the head cell written as the state letter
 * a..f reading 0, or A..F reading 1), blank elsewhere, N steps; report halting and the number of left/right records.
 *   ./agK_run SPEC TAPE N */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ const char*s=v[1]; const char*T=v[2]; long long N=atoll(v[3]);
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<26; unsigned char*t=calloc(2*span,1); long p=span; int st=0; long L=strlen(T);
  for(long i=0;i<L;i++){ char ch=T[i]; if(ch=='0'||ch=='1') t[span+i]=ch-'0'; else if(ch>='a'&&ch<='f'){p=span+i;st=ch-'a';} else {p=span+i;st=ch-'A';t[p]=1;} }
  long lo=span,hi=span+L; int lrec=0;
  for(long long i=0;i<N;i++){ int x=t[p]; if(H[st][x]){printf("HALT after %lld (left records %d)\n",i,lrec);return 1;}
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p<lo){lo=p;lrec++;} if(p>hi)hi=p; if(p<1||p>2*span-2){printf("tape\n");return 2;} }
  printf("no halt in %lld (left records %d, width %ld)\n",N,lrec,hi-lo); return 0; }
