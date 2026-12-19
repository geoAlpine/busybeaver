/* agM_zone.c (agent M): candidate 5. At each B0 event in [T0,T1) with R start fixed at absolute RS (pairs aligned
   at RS parity), find the first pair index from the head side such that every pair from there to the right end is
   01 or 11 (last cell may be single 1).  Print the zone = cells from ZL to that point, with the head marked,
   counted (uniq is done outside).  ./agM_zone T0 T1 ZL RS */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T0=atoll(v[1]),T1=atoll(v[2]); long ZL=atol(v[3]),RS=atol(v[4]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,hi=S;int st=0;
 for(long long i=0;i<T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
  if(i>=T0 && st==1 && x==0){
    long e=hi; /* find smallest q (q ≡ RS mod 2, q>p) such that all pairs from q to hi are 01/11 */
    long q=hi+ ((hi-RS)%2==0?0:1); /* q aligned, beyond end */
    if(((q-RS)%2+2)%2) q++;
    while(q-2>p){ long a=q-2; if(t[a+1]==1) q=a; else break; }
    for(long u=S+ZL;u<q;u++){ if(u==p) putchar('O'); else putchar('0'+t[u]); } printf(" %ld\n",(q-S));
  }
  t[p]=W[st][x];p+=M[st][x];st=X[st][x]; if(p>hi)hi=p;}
}
