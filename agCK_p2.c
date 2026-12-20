/* agCK_p2 SPEC LEAD TAU T0 T1 DT MAXSTEPS : record start  LEAD . units (1, 1 xor tau_i) . 11 . tail(T) . 1 [D]0  (c's record format,
 * tail(T) alternating ending in 0) for T = T0, T0+DT, ..., < T1; runs MAXSTEPS steps; prints halts. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int W[6][2],M[6][2],N[6][2],H[6][2];
int main(int c,char**v){const char*s=v[1];const char*lead=v[2],*tau=v[3];int T0=atoi(v[4]),T1=atoi(v[5]),DT=atoi(v[6]);long long ms=atoll(v[7]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;N[f][b]=t[2]-'A';}
 long S=1L<<24; unsigned char*tp=calloc(2*S,1); static char dg[1<<20]; int nh=0,nt=0;
 for(int T=T0;T<T1;T+=DT){ int n=0; for(const char*q=lead;*q;q++)dg[n++]=*q-'0'; for(const char*q=tau;*q;q++){dg[n++]=1;dg[n++]=1^(*q-'0');} dg[n++]=1;dg[n++]=1;
  for(int k=0;k<T;k++) dg[n++]=((T-1-k)&1)?1:0; /* ends in 0, alternating */
  memset(tp,0,2*S); long r=S/2; for(int k=0;k<n;k++){tp[r++]=dg[k];tp[r++]=1;tp[r++]=1;} tp[r++]=1; long p=r; int st=3; long long i; int h=0;
  for(i=0;i<ms;i++){int b=tp[p]; if(H[st][b]){h=1;break;} tp[p]=W[st][b]; p+=M[st][b]; st=N[st][b]; if(p<10||p>2*S-10)break;}
  nt++; if(h){nh++; printf("HALT T=%d at step %lld\n",T,i);} }
 printf("trials %d halts %d\n",nt,nh);}
