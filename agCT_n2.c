/* agCT_n2.c (agent CT, 2026-12-20): invariant N2 on the F09 family over long runs, O(1) per step.
 * N2(config): no isolated 0 strictly left of the head, i.e. no x with x+1 <= p-1 and tape[x-1..x+1] = 1 0 1.
 * An "episode" is a maximal stretch of steps where N2 fails.  For each episode: was the previous step a KK0 event
 * (state C reading 0 at p with (p-2,p-1) = (1,0))?  Prints: steps, KK0 events, K events (C reads 1 with left 1 0),
 * episodes, episodes not started by a KK0 event, longest episode (steps), farthest isolated 0 seen (offset p-x),
 * the states/head symbols seen while N2 fails, the last KK0 step and the last step where N2 fails.
 * usage: agCT_n2 SPEC N   env START_STATE */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1),*iso=calloc(2*S,1); long p=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 long long kk0std=0,lastkk0=-1,lastep=-1,cnt=0,kk0=0,kev=0,eps=0,badstart=0,curlen=0,maxlen=0; long far=0; int prevkk0=0, inep=0, ps1=-1, ps2=-1; long long seen[6][2]={{0}};
 long long i;
 for(i=0;i<N;i++){ int b=tp[p]; long long n2=cnt-iso[p-1];
  if(n2>0){ if(!inep){inep=1;eps++;curlen=0; if(!prevkk0)badstart++;} curlen++; lastep=i; if(curlen>maxlen)maxlen=curlen; seen[st][b]++;
    for(long x=p-2;x>p-400&&x>1;x--) if(iso[x]&&p-x>far) far=p-x; }
  else inep=0;
  prevkk0=0; if(st==2&&tp[p-2]==1&&tp[p-1]==0){ if(b==0){kk0++;prevkk0=1;lastkk0=i; if(ps1==1&&ps2==3&&tp[p+1]==1&&tp[p+2]==0&&tp[p+3]==1&&tp[p+4]==0) kk0std++;} else kev++; }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  ps2=ps1; ps1=st; tp[p]=W[st][b];
  for(long x=p-1;x<=p+1;x++){ int nv=(tp[x-1]==1&&tp[x]==0&&tp[x+1]==1); if(nv!=iso[x]){ if(x<=p-1) cnt+= nv?1:-1; iso[x]=nv; } }
  if(Mv[st][b]>0){ cnt+=iso[p]; p++; } else { cnt-=iso[p-1]; p--; }
  st=Nx[st][b]; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 printf("steps %lld KK0 %lld K %lld episodes %lld not_after_KK0 %lld longest %lld farthest %ld\n",i,kk0,kev,eps,badstart,maxlen,far);
 printf("KK0 events of the standard form (previous steps D0, B0; cells p-2..p+4 = 1 0 [0] 1 0 1 0): %lld\n",kk0std); printf("last KK0 at step %lld, last step with N2 failing %lld\n",lastkk0,lastep); printf("while N2 fails:"); for(int f=0;f<6;f++)for(int b=0;b<2;b++) if(seen[f][b]) printf(" %c%d:%lld",'A'+f,b,seen[f][b]); printf("\n"); return 0; }
