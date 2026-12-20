/* agCR_ctx.c (agent CR, 2026-12-20): count, for each (state, head symbol), the 4 cells left of the head (far..near) over N steps.
 * usage: agCR_ctx SPEC N   (env START_STATE).  Prints "f b LLLL count" lines. */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2]; static long long cnt[6][2][16];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<26; unsigned char*tp=calloc(2*S,1); long p=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 for(long long i=0;i<N;i++){ int b=tp[p]; cnt[st][b][tp[p-4]*8+tp[p-3]*4+tp[p-2]*2+tp[p-1]]++;
  if(H[st][b]){printf("HALT %lld\n",i);break;} tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 for(int f=0;f<6;f++)for(int b=0;b<2;b++)for(int k=0;k<16;k++) if(cnt[f][b][k]) printf("%c %d %d%d%d%d %lld\n",'A'+f,b,(k>>3)&1,(k>>2)&1,(k>>1)&1,k&1,cnt[f][b][k]);
 return 0; }
