/* agH_chg.c (agent H): for steps T0..T1, count writes that CHANGE each cell; print the profile over the
 * visited region as a string of digits: 0: no change, 1: 1-9, 2: 10-99, ... 9: >=10^8.   ./agH_chg SPEC T0 T1 */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T0=atoll(v[2]),T1=atoll(v[3]);
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<22; unsigned char*t=calloc(2*span,1); long long*ch=calloc(2*span,8); long p=span,lo=p,hi=p; int st=0;
  for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT\n");return 0;}
    if(i>=T0 && W[st][x]!=x) ch[p]++; t[p]=W[st][x]; p+=M[st][x]; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p; }
  for(long q=lo;q<=hi;q++){ long long n=ch[q]; int d=0; while(n>0){d++; n/=10;} putchar('0'+(d>9?9:d)); } putchar('\n');
  for(long q=lo;q<=hi;q++) putchar('0'+t[q]); putchar('\n');
}
