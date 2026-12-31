/* EO: DU-2 odometer tick by tick vs Lemma EJ-A (per-digit carries for N = 2^e). */
#include <stdio.h>
#include <stdlib.h>
static unsigned long long rs=0x9E3779B97F4A7C15ULL; static unsigned long long rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return rs;}
int main(void){ long bad=0,tests=0,notpow=0,dp1=0;
 for(long t=0;t<200000;t++){ int K=1+rnd()%10, ty[12],j[12],s[12]; for(int i=0;i<K;i++){ ty[i]=(rnd()%4)?3:1; j[i]=1+rnd()%5; s[i]=(ty[i]==3)?rnd()%4:rnd()%2; }
  int e=rnd()%14; long N=1L<<e; int ein=e; /* predicted exponent; -1 = carry 0, -2 = not a power */
  for(int i=0;i<K;i++){ long c=0; int s0=s[i];
    for(long x=0;x<N;x++){ if(ty[i]==3){ s[i]=(s[i]+1)%4; if(s[i]==0) c++; } else { if(s[i]==0){s[i]=1; c+=1L<<(j[i]-1);} else s[i]=0; } }
    /* EJ-A prediction */
    long pc; int ps;
    if(ty[i]==3){ if(ein>=2){pc=1L<<(ein-2); ps=s0;} else {ps=(s0+(1<<ein))%4; pc=(s0+(1<<ein)>=4);} }
    else { if(ein>=1){pc=1L<<(ein+j[i]-2); ps=s0; if(ein==1) dp1++;} else {ps=1-s0; pc=(s0==0)?(1L<<(j[i]-1)):0;} }
    tests++; if(pc!=c||ps!=s[i]) bad++;
    if(c==0) break; if(c&(c-1)){notpow++;break;}
    N=c; ein=__builtin_ctzl(c);
  } }
 printf("digit tests %ld, EJ-A mismatches %ld, non-power carries %ld, D_p receiving e=1 (unchanged) %ld\n",tests,bad,notpow,dp1); return 0; }
