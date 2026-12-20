/* agCR_runs.c (agent CR, 2026-12-20): which (0-run, 1-run) pairs occur in the left / right part far from the head.
 * usage: agCR_runs SPEC N EVERY K     (env START_STATE)  every EVERY steps up to N, the left part (from the first 1 to the head)
 * and the right part (head+1 to the last 1) are run-length coded; runs more than K runs away from the head are recorded as
 * pairs.  Left: "L z o" = a 0-run of length z followed (toward the head) by a 1-run of length o; first 1-run "LF o".
 * Right: "R o z" read from the head outward = 1-run o, then 0-run z (away from head); last 1-run "RL o".  Distinct lines only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static unsigned long long *ht; static size_t hc=1<<22;
static void put(int t,long a,long b){ unsigned long long k=((unsigned long long)t<<56)^((unsigned long long)a<<28)^(unsigned long long)b; k+=1; size_t h=(k*0x9E3779B97F4A7C15ULL>>20)&(hc-1); while(ht[h]){if(ht[h]==k)return;h=(h+1)&(hc-1);} ht[h]=k;
 if(t==0)printf("LF %ld\n",b); else if(t==1)printf("L %ld %ld\n",a,b); else if(t==2) printf("RL %ld\n",b); else printf("R %ld %ld\n",a,b); }
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]),E=atoll(v[3]); int K=atoi(v[4]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 ht=calloc(hc,8); long S=1L<<26; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 long *rl=malloc(sizeof(long)*4000000); int *rs=malloc(sizeof(int)*4000000);
 for(long long i=0;i<=N;i++){
  if(i%E==0){ long a=lo,b=hi; while(a<p&&!tp[a])a++; while(b>p&&!tp[b])b--;
    /* left runs a..p-1 */ int nr=0; long x=a; while(x<p){long y=x; while(y<p&&tp[y]==tp[x])y++; rs[nr]=tp[x]; rl[nr]=y-x; nr++; x=y;}
    /* runs 0..nr-1, head side is nr-1; far runs: index < nr-K */
    if(nr>K){ put(0,0,rl[0]); for(int j=1;j+1<nr-K;j+=2) if(rs[j]==0) put(1,rl[j],rl[j+1]); }
    nr=0; x=p+1; while(x<=b){long y=x; while(y<=b&&tp[y]==tp[x])y++; rs[nr]=tp[x]; rl[nr]=y-x; nr++; x=y;}
    if(nr>K){ put(2,0,rl[nr-1]); int j0=(rs[0]==1)?0:1; for(int j=j0;j+1<nr-1;j+=2) if(j>=K) put(3,rl[j],rl[j+1]); } }
  int b=tp[p]; if(H[st][b]){printf("HALT %lld\n",i);return 0;} tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p>hi)hi=p; if(p<2||p>2*S-2){printf("OUT\n");return 1;} }
 return 0; }
