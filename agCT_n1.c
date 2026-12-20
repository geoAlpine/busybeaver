/* agCT_n1.c (agent CT, 2026-12-20): invariant N1 for the F09 family.
 * N1(config): there is no cell x <= p-1 (p = head) with tape[x-1]=1, tape[x]=0, tape[x+1]=1 (tape[p] = the current head cell).
 * Maintains the number of such x incrementally (O(1) per step).  For every step where N1 fails, records the farthest offset p-x
 * and a local window (cells p-8..p+4, head in brackets) with the state; prints a histogram of these windows.
 * Also counts C-events with left context (p-2,p-1) = (1,0) by head symbol ("KK" lines).
 * usage: agCT_n1 SPEC N   env START_STATE.  Output: "N1FAIL count far window" lines, "KK sym count", "steps N". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
#define NW 4096
static char wins[NW][40]; static long long wc[NW]; static int wf[NW]; static int nw;
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1),*iso=calloc(2*S,1); long p=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 long long cnt=0, kk[2]={0,0}, fails=0;
 for(long long i=0;i<N;i++){ int b=tp[p];
  if(st==2&&tp[p-2]==1&&tp[p-1]==0) kk[b]++;
  if(cnt>0){ fails++; long far=0; for(long x=p-1;x>p-200&&x>1;x--) if(iso[x]) far=p-x;
    char w[40]; int k=0; w[k++]='A'+st; w[k++]=' '; for(long x=p-8;x<=p+4;x++){ if(x==p)w[k++]='['; w[k++]='0'+tp[x]; if(x==p)w[k++]=']';} w[k]=0;
    int j; for(j=0;j<nw;j++) if(!strcmp(wins[j],w)&&wf[j]==far) break; if(j==nw&&nw<NW){strcpy(wins[nw],w);wf[nw]=far;nw++;} if(j<NW) wc[j]++; }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b];
  for(long x=p-1;x<=p+1;x++){ int nv=(tp[x-1]==1&&tp[x]==0&&tp[x+1]==1); if(nv!=iso[x]){ if(x<=p-1) cnt+= nv?1:-1; iso[x]=nv; } }
  if(Mv[st][b]>0){ cnt+=iso[p]; p++; } else { cnt-=iso[p-1]; p--; }
  st=Nx[st][b]; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 for(int j=0;j<nw;j++) printf("N1FAIL %lld far %d %s\n",wc[j],wf[j],wins[j]);
 printf("KK 0 %lld\nKK 1 %lld\nfailsteps %lld\nsteps %lld\n",kk[0],kk[1],fails,N); return 0; }
