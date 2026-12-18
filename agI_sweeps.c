/* sweeps T0 T1 [mode]: sweep-start events = B reads 0 and previous state was not A. print changed window between consecutive ones.
   mode 1: print full RLE tape */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],M[6][2],X[6][2],H[6][2];
#define S (1L<<22)
static unsigned char t[2*S], pr[2*S];
static void prle(unsigned char*a,long from,long to,long head,int st){ long u=from; while(u<=to){ if(u==head){printf("[%c%d] ",'A'+st,a[u]);u++;continue;} int b=a[u]; long k=0; while(u<=to&&u!=head&&a[u]==b){k++;u++;} if(k==1)printf("%d ",b); else printf("%d^%ld ",b,k);} }
int main(int c,char**v){ const char*s="1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---";
 for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = s + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
 long long T0=atoll(v[1]),T1=atoll(v[2]); int mode=c>3?atoi(v[3]):0;
 long p=S; int st=0; long lo=S,hi=S; long pp=-1; int pst=0; long long pi=0; int prevst=-1;
 for(long long i=0;i<T1;i++){ int x=t[p];
  if(i>=T0 && st==1 && x==0 && prevst!=0){
    if(mode==1){ long a=lo,b=hi; while(!t[a]&&a<p)a++; while(!t[b]&&b>p)b--; printf("%lld ",i); prle(t,a,b,p,st); printf("\n"); }
    else { if(pp>=0){ long a=lo,b=hi; while(a<=hi && t[a]==pr[a] && a<pp && a<p) a++; while(b>=lo && t[b]==pr[b] && b>pp && b>p) b--;
      long a2=a-1, b2=b+1; while(a2>lo && pr[a2-1]==pr[a2] && t[a2-1]==t[a2]) a2--; while(b2<hi && pr[b2+1]==pr[b2] && t[b2+1]==t[b2]) b2++;
      printf("%6lld +%lld : ",pi,i-pi); prle(pr,a2,b2,pp,pst); printf(" ==> "); prle(t,a2,b2,p,st); printf("\n"); }
    memcpy(pr+lo,t+lo,hi-lo+1); pp=p; pst=st; pi=i; }
  }
  if(H[st][x]){printf("halt\n");return 0;}
  prevst=st; t[p]=W[st][x]; p+=M[st][x]; st=X[st][x]; if(p<lo)lo=p; if(p>hi){hi=p;}
 }
 return 0; }
