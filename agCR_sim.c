/* agCR_sim.c (agent CR, 2026-12-20): run a machine from blank, print the tape (run-length, head marked) at chosen steps.
 * usage: agCR_sim SPEC N EVERY [START_STATE via env]   prints lines "step state | left-RLE [S b] right-RLE" every EVERY steps up to N. */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static void rle(unsigned char*t,long a,long b){ long i=a; while(i<=b){ long j=i; while(j<=b&&t[j]==t[i]) j++; long l=j-i; if(l==1) printf("%d",t[i]); else printf("%d^%ld",t[i],l); printf(" "); i=j; } }
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]),E=atoll(v[3]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<26; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 for(long long i=0;i<=N;i++){
  if(i%E==0){ long a=lo,b=hi; while(a<p&&!tp[a])a++; while(b>p&&!tp[b])b--; printf("%lld %c | ",i,'A'+st); rle(tp,a,p-1); printf("[%c%d] ",'A'+st,tp[p]); rle(tp,p+1,b); printf("\n"); }
  int b=tp[p]; if(H[st][b]){printf("HALT %lld\n",i);return 0;} tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p>hi)hi=p; if(p<2||p>2*S-2){printf("OUT\n");return 1;} }
 return 0; }
