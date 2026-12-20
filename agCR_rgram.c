/* agCR_rgram.c (agent CR, 2026-12-20): run-level k-grams of the left part next to the head.
 * At each sample the left part (cells left of the head, far end first) is run-length coded from the head backwards; the last k runs
 * (the last one touching the head, possibly still growing) are printed as one gram, far end first, preceded by '^' if the left end
 * of the tape (only 0s beyond) is reached within k runs.  Run classes: "<sym><len>" with len exact below CAP, else
 * "<sym>m<r>" with r = len mod M (M = 4 by default, env MOD).  Distinct grams only.  env SIDE=R: the right part, mirrored.
 * usage: agCR_rgram SPEC K CAP N EVERY ALLUPTO     (every step up to ALLUPTO, then every EVERY steps, up to N)            */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static unsigned long long *ht; static size_t hc=1<<24;
int main(int c,char**v){ const char*s=v[1]; int K=atoi(v[2]),CAP=atoi(v[3]); long long N=atoll(v[4]),E=atoll(v[5]),A=atoll(v[6]);
 int MOD=getenv("MOD")?atoi(getenv("MOD")):4; int side=getenv("SIDE")&&getenv("SIDE")[0]=='R';
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 ht=calloc(hc,8); long S=1L<<26; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 int dir=side?1:-1; int cls[64]; int sy[64];
 for(long long i=0;i<=N;i++){
  if(i<=A||i%E==0){ long x=p+dir; long lim=side?hi:lo; int nr=0, anch=0;
    for(;;){ /* skip to see if only zeros remain */
      if(side? x>lim : x<lim){ anch=1; break; }
      int b=tp[x]; long y=x; long l=0; while(!(side? y>lim : y<lim) && tp[y]==b){ y+=dir; l++; }
      if(b==0 && (side? y>lim : y<lim)){ anch=1; break; }   /* final zero run reaching the blank end */
      sy[nr]=b; cls[nr]= l<CAP ? (int)l : 1000+(int)(l%MOD); nr++; x=y;
      if(nr==K){ long z=x; while(!(side? z>lim : z<lim) && !tp[z]) z+=dir; if(side? z>lim : z<lim) anch=1; break; } }
    unsigned long long h=1469598103934665603ULL; h^=anch; h*=1099511628211ULL; for(int j=0;j<nr;j++){ h^=(unsigned long long)(sy[j]*10000+cls[j]); h*=1099511628211ULL; } h|=1;
    size_t k=(h*0x9E3779B97F4A7C15ULL>>20)&(hc-1); int seen=0; while(ht[k]){ if(ht[k]==h){seen=1;break;} k=(k+1)&(hc-1);} 
    if(!seen){ ht[k]=h; printf("%lld %s",i,anch?"^":""); for(int j=nr-1;j>=0;j--){ if(cls[j]<1000) printf(" %d%d",sy[j],cls[j]); else printf(" %dm%d",sy[j],cls[j]-1000);} printf("\n"); } }
  int b=tp[p]; if(H[st][b]){printf("HALT %lld\n",i);return 0;} tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p>hi)hi=p; if(p<2||p>2*S-2){printf("OUT\n");return 1;} }
 return 0; }
