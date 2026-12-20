/* agCV_z2.c (agent CV, 2026-12-20): 0-runs of length exactly 2 strictly left of the head ("counted 2-runs": x with
 * tape[x..x+3] = 1 0 0 1 and x+3 <= p-1) on the F09 table, O(1) per step plus a scan when one exists.
 * Reports: steps with a counted 2-run, number of episodes, the maximum number at once, the maximum distance p-(x+3),
 * a histogram (state, symbol, d = p-(x+3) capped, rank = number of 0-runs between the 2-run and the head) over steps
 * with exactly one counted 2-run, and the KK00 steps (C reads 0 at p with (p-3,p-2,p-1) = (1,0,0)), which are the only
 * steps that create a counted 2-run (AGCV §2).
 * usage: agCV_z2 SPEC N   env START_STATE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static long long hist[6][2][64][8];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1),*z=calloc(2*S,1); long p=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 long long cnt=0, steps=0, eps=0, kk00=0, created=0, other=0; int in=0; long long maxc=0; long maxd=0; long long i;
 for(i=0;i<N;i++){ int b=tp[p];
  if(cnt>0){ steps++; if(!in){in=1;eps++;} if(cnt>maxc)maxc=cnt;
    if(cnt==1){ long x=p-4; int rank=0; int prev=tp[p-1]; while(!(z[x])) { x--; } long d=p-(x+3); if(d>maxd)maxd=d;
      /* rank: number of 0-runs strictly between x+3 and p */ for(long y=x+4;y<p;y++){ if(tp[y]==0&&tp[y-1]==1) rank++; } (void)prev;
      hist[st][b][d<63?d:63][rank<7?rank:7]++; }
  } else in=0;
  if(st==2&&b==0&&tp[p-1]==0&&tp[p-2]==0&&tp[p-3]==1) kk00++;
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  long long before=cnt;
  tp[p]=W[st][b];
  for(long x=p-3;x<=p;x++){ int nv=(tp[x]==1&&tp[x+1]==0&&tp[x+2]==0&&tp[x+3]==1); if(nv!=z[x]){ if(x+3<=p-1) cnt+= nv?1:-1; z[x]=nv; } }
  if(Mv[st][b]>0){ cnt+=z[p-3]; p++; } else { cnt-=z[p-4]; p--; }
  if(cnt>before){ if(st==2&&b==0) created++; else other++; }
  st=Nx[st][b]; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 printf("steps %lld with_2run %lld episodes %lld max_at_once %lld maxdist %ld KK00 %lld creations_by_C0 %lld other_creations %lld\n",i,steps,eps,maxc,maxd,kk00,created,other);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++)for(int d=0;d<64;d++)for(int r=0;r<8;r++) if(hist[f][b][d][r]) printf("%c%d d=%d rank=%d : %lld\n",'A'+f,b,d,r,hist[f][b][d][r]);
 return 0; }
