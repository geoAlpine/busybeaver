/* agH_rand3.c (agent H): like agH_rand2 MODE 4 (right digits all 1 for NR digits from R0), then print the tape
 * each time the head reaches a new rightmost cell, and every PER steps for the first N2 steps. */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T=atoll(v[2]); int R0=atoi(v[3]),NR=atoi(v[4]); long long N=atoll(v[5]);
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<24; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0;
  for(long long i=0;i<T;i++){ int x=t[p]; t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
  for(int i=0;i<NR;i++) t[lo+R0+2*i]=1;
  long mx=hi, l0=lo;
  for(long long i=0;i<N;i++){ int x=t[p]; if(H[st][x]){printf("HALT after %lld\n",i);return 1;}
    if(p>=mx-2||p<lo+1){ if(p>mx)mx=p; printf("%10lld %c %4ld ",i,'A'+st,p-l0); for(long q=lo;q<=hi;q++) putchar(q==p?'a'+st:'0'+t[q]); putchar('\n'); }
    t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
  return 0; }
