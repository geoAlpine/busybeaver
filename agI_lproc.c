/* L process: list of values; cycle: pop x, increment new last, push x zeros. count cycles until list has 1 element. start [L0, 0^j] */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ int J=atoi(v[1]); long long cap=atoll(v[2]);
 for(int j=1;j<=J;j++){ static long st[100000000]; int n=0; st[n++]=0; for(int i=0;i<j;i++) st[n++]=0;
  long long cyc=0; while(n>1 && cyc<cap){ long x=st[--n]; st[n-1]++; for(long i=0;i<x;i++) st[n++]=0; cyc++; }
  printf("j=%d cycles=%lld%s leftmost=%ld\n",j,cyc,n>1?"+":"",st[0]); }
 return 0;}
