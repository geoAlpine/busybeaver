/* agW_probe.c (agent W, 2026-12-19): cheap probe for target selection.
 * For each spec on stdin, run N steps from blank; print widths at t = N/2^k (k = 10..0), the number of
 * width records on each side, and the final tape (cells lo..hi as 0/1, head marked by the state letter
 * written before the head cell).  Structure (block compression) is computed in Python from this dump.
 *   cc -O2 -o _build/agW_probe agW_probe.c ;  ./_build/agW_probe N < specs > out
 * line out: spec STATUS steps w@t... nL nR | tape */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char**argv){ long long N=atoll(argv[1]); long span=1L<<24;
  unsigned char*t=malloc(2*span); char line[256];
  while(fgets(line,sizeof line,stdin)){ line[strcspn(line,"\r\n\t ")]=0; if(strlen(line)<41) continue;
    int W[6][2],D[6][2],S[6][2],H[6][2];
    for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
      W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
    memset(t,0,2*span); long p=span,lo=p,hi=p; int st=0; long long nL=0,nR=0,i; const char*status="RUN";
    long long cp[11]; for(int k=0;k<11;k++) cp[k]=N>>(10-k); int ck=0; long ws[11];
    for(i=1;i<=N;i++){ int x=t[p]; if(H[st][x]){status="HALT";break;}
      t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
      if(p>hi){hi=p;nR++;} else if(p<lo){lo=p;nL++;}
      if(lo<2||hi>2*span-2){status="OVF";break;}
      while(ck<11&&i==cp[ck]){ws[ck]=hi-lo+1;ck++;} }
    printf("%s %s %lld",line,status,i-1); for(int k=0;k<ck;k++) printf(" %ld@%lld",ws[k],cp[k]);
    printf(" nL=%lld nR=%lld | ",nL,nR);
    for(long q=lo;q<=hi;q++){ if(q==p) putchar('A'+st); putchar('0'+t[q]); } putchar('\n'); fflush(stdout); }
}
