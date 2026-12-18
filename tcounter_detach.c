/* tcounter_detach.c (2026-12-18, bear): load a tcounter_dump tape, replace its longest 1-run by Lnew,
 * run until the right end has grown by EXTRA cells, print steps and the tape as runs.
 *   ./tcounter_detach SPEC DUMP Lnew EXTRA */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v){
  const char *s=v[1]; long Lnew=atol(v[3]), EXTRA=atol(v[4]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  FILE*F=fopen(v[2],"r"); char sc; long hoff,w; fscanf(F," %c %ld %ld",&sc,&hoff,&w);
  static int val[100000]; static long len[100000]; int n=0, big=0;
  while(fscanf(F," %d:%ld",&val[n],&len[n])==2){ if(val[n]==1 && len[n]>len[big]) big=n; n++; }
  long M=(long)(Lnew+w%1+EXTRA)*1+ 4000000L + (w>len[big]? w-len[big]:0)*4 + Lnew;
  unsigned char*t=calloc(M,1); long base=1000000, q=base; long headpos=-1, acc=0;
  for(int i=0;i<n;i++){ long L=(i==big)?Lnew:len[i];
    if(headpos<0 && hoff < acc+len[i]) headpos = q + (i==big? 0 : hoff-acc) + (i>big?0:0);
    for(long k=0;k<L;k++) t[q++]=val[i]; acc+=len[i]; }
  if(headpos<0) headpos=q-1;
  /* the head sits at the right end in the dumps we use (hoff == width) */
  if(hoff==w) headpos=q-1;
  long p=headpos, lo=base, hi=q-1, hi0=hi; int st=sc-'A';
  for(long long i=1;;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
    if(p<lo){lo=p;} if(p>hi){hi=p; if(hi>=hi0+EXTRA){ printf("steps %lld state %c lo_shift %ld\n",i,'A'+st,base-lo);
        for(long r=lo;r<=hi;){ long e=r; while(e<=hi&&t[e]==t[r]) e++; printf("%d:%ld ",t[r],e-r); r=e;} printf("\n"); return 0; }}
    if(p<=1||p>=M-2){printf("TAPE END\n");return 1;}
  }
}
