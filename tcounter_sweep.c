/* tcounter_sweep.c (2026-12-18, bear): the overflow phase of a translated counter for every L in a range.
 * Loads a tcounter_dump tape (head at the right end), replaces its longest 1-run by L, runs until
 * (HALT) / the right end has grown by EXTRA cells (NEW: print the new window word) / CAP steps.
 *   ./tcounter_sweep SPEC DUMP L0 L1 STRIDE EXTRA CAP
 * out: L status steps zeros word     (word = gap lengths between zeros right of the longest 1-run) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v){
  const char *s=v[1]; long L0=atol(v[3]),L1=atol(v[4]),ST=atol(v[5]),EXTRA=atol(v[6]); long long CAP=atoll(v[7]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  FILE*F=fopen(v[2],"r"); char sc; long hoff,w; if(fscanf(F," %c %ld %ld",&sc,&hoff,&w)!=3) return 1;
  static int val[100000]; static long len[100000]; int n=0, big=0;
  while(fscanf(F," %d:%ld",&val[n],&len[n])==2){ if(val[n]==1 && len[n]>len[big]) big=n; n++; }
  long rest=w+1-len[big];
  long M=L1+rest+EXTRA+200000; unsigned char*t=malloc(M);
  for(long L=L0; L<L1; L+=ST){
    memset(t,0,M); long base=100000,q=base;
    for(int i=0;i<n;i++){ long l=(i==big)?L:len[i]; memset(t+q,val[i],l); q+=l; }
    long p=q-1, lo=base, hi=q-1, hi0=hi; int st=sc-'A'; long long i; const char*status="CAP";
    for(i=1;i<=CAP;i++){ int x=t[p]; if(H[st][x]){status="HALT";break;}
      t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
      if(p<lo){ lo=p; if(lo<2){status="LEFTEND";break;} }
      if(p>hi){ hi=p; if(hi>=hi0+EXTRA){status="NEW";break;} if(hi>=M-2){status="TAPEEND";break;} } }
    long z=0; for(long r=lo;r<=hi;r++) if(!t[r]) z++;
    printf("%ld %s %lld %ld ",L,status,i,z);
    if(!strcmp(status,"NEW")){ long r=hi,run=0,start=lo; if(!getenv("FULL")) for(;r>=lo;r--){ if(t[r]){ if(++run>=50){start=r;break;} } else run=0; }
      long last=-1; for(long u=start;u<=hi;u++) if(!t[u]){ if(last>=0) { long gg=u-last-1; if(gg>9) printf("(%ld)",gg); else printf("%ld",gg); }; last=u; } }
    printf("\n"); fflush(stdout);
  }
}
