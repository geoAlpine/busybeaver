/* agAB_haltwin.c (agent AB, 2026-12-19): windows around the head at every entry into a halting-capable state.
 *   ./_build/agAB_haltwin SPEC N K [list]
 * For each state X that has an undefined transition (X, s), record the K cells on each side of the head
 * (2K+1 cells, outside the visited range read as 0) each time the machine enters X. Report the number of
 * entries, the number of distinct windows, and the step at which the last new window appeared.
 * A window set that stops growing early is a hint of a local invariant "the tape near the head on entry to X
 * is one of these windows"; it proves nothing. Output (one line):
 *   SPEC haltslot=Xs entries=.. distinct=.. lastnew=.. steps=.. result=RUN|HALT@t|OVF
 * with "list": also print the windows (head cell in brackets) with their counts. K <= 12. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
#define SPAN (1L<<26)
static unsigned char *t;
#define HS (1<<20)
static uint64_t hk[HS]; static ll hc[HS]; static ll ndist=0;
int main(int c,char**v){ const char*line=v[1]; ll N=atoll(v[2]); int K=atoi(v[3]); int list=c>4;
  t=calloc(2*SPAN,1);
  int W[6][2],D[6][2],S[6][2],H[6][2]; int hx=-1,hs=-1;
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    if(H[st][k]){hx=st;hs=k;} W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long p=SPAN,lo=p,hi=p; int st=0; ll entries=0,lastnew=0; const char*res="RUN"; ll i;
  for(i=1;i<=N;i++){ int x=t[p]; if(H[st][x]){ res="HALT"; break; }
    t[p]=W[st][x]; p+=D[st][x]; int ns=S[st][x];
    if(p>hi)hi=p; if(p<lo)lo=p; if(lo<K+2||hi>2*SPAN-K-2){ res="OVF"; break; }
    if(ns==hx){ entries++; uint64_t key=1; for(int q=-K;q<=K;q++) key=key*2+t[p+q];
      uint64_t h=(key*0x9E3779B97F4A7C15ULL)>>44; while(hc[h]&&hk[h]!=key) h=(h+1)&(HS-1);
      if(!hc[h]){ hk[h]=key; ndist++; lastnew=i; if(ndist>HS/2){ res="TOOMANY"; hc[h]=1; break; } }
      hc[h]++; }
    st=ns; }
  printf("%s haltslot=%c%d entries=%lld distinct=%lld lastnew=%lld steps=%lld result=%s\n",line,'A'+hx,hs,entries,ndist,lastnew,i>N?N:i,res);
  if(list) for(ll h=0;h<HS;h++) if(hc[h]){ uint64_t key=hk[h]; char b[64]; int n=2*K+1; for(int q=n-1;q>=0;q--){ b[q]='0'+(key&1); key>>=1; }
      for(int q=0;q<n;q++){ if(q==K) printf("[%c]",b[q]); else putchar(b[q]); } printf(" %lld\n",hc[h]); }
  return 0; }
