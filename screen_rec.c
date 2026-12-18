/* screen_rec.c (2026-12-18, bear, agent 3): for each spec on stdin, run N steps from blank and print the
 * times of the last K width records (any side), with side (L/R) and the width.
 *   ./screen_rec N K < specs    out: spec status w:t:side ... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ long long N=atoll(v[1]); int K=atoi(v[2]); long span=1L<<22;
  unsigned char*t=malloc(2*span); char line[256];
  long long *rt=malloc(sizeof(long long)*K); long *rw=malloc(sizeof(long)*K); char*rs=malloc(K);
  while(fgets(line,sizeof line,stdin)){ line[strcspn(line,"\r\n\t ")]=0; if(strlen(line)<41) continue;
    int W[6][2],D[6][2],S[6][2],H[6][2];
    for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
    memset(t,0,2*span); long p=span,lo=p,hi=p; int st=0; long n=0; const char*status="RUN";
    for(long long i=1;i<=N;i++){ int x=t[p]; if(H[st][x]){status="HALT";break;}
      t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
      if(p>hi||p<lo){ char sd=p>hi?'R':'L'; if(p>hi)hi=p; else lo=p; int k=n%K; rt[k]=i; rw[k]=hi-lo; rs[k]=sd; n++;
        if(lo<2||hi>2*span-2){status="OVF";break;} } }
    printf("%s %s",line,status); long s0=n>K?n-K:0; for(long j=s0;j<n;j++){int k=j%K; printf(" %ld:%lld:%c",rw[k],rt[k],rs[k]);} printf("\n"); fflush(stdout); }
}
