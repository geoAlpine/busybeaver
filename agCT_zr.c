/* agCT_zr.c (agent CT, 2026-12-20): lengths of the 0-runs left of the head, F09 family.
 * Every EVERY steps (and at every step if EVERY=1), for the configuration (state f, head symbol b): scan the tape left of the
 * head; the 0-runs bounded by 1s on both sides (the right bounding 1 at a cell <= p-1) are numbered j = 1, 2, ... from the head.
 * Histogram (j capped at 4, length mod 4) per state; also the exact lengths seen for j>=2 (capped at 64).
 * usage: agCT_zr SPEC N EVERY   env START_STATE */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2]; static long long hm[6][5][4], hl[65];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); long long EV=atoll(v[3]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S,lo=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 for(long long i=0;i<N;i++){ int b=tp[p];
  if(i%EV==0){ long x=p-1; int j=0; while(x>=lo && tp[x]==0) x--; /* zeros touching the head are not bounded on the right by a 1 <= p-1 */
    while(x>=lo){ while(x>=lo&&tp[x]==1) x--; if(x<lo) break; long e=x; while(x>=lo&&tp[x]==0) x--; if(x<lo) break; /* run of zeros x+1..e, bounded by 1 at x */
      int len=e-x; j++; hm[st][j>4?4:j][len%4]++; if(j>=2) hl[len>64?64:len]++; } }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 for(int f=0;f<6;f++)for(int j=1;j<=4;j++){ long long t=hm[f][j][0]+hm[f][j][1]+hm[f][j][2]+hm[f][j][3]; if(t) printf("%c run%d%s mod4: %lld %lld %lld %lld\n",'A'+f,j,j==4?"+":"",hm[f][j][0],hm[f][j][1],hm[f][j][2],hm[f][j][3]); }
 printf("lengths (runs 2+):"); for(int l=0;l<=64;l++) if(hl[l]) printf(" %d:%lld",l,hl[l]); printf("\n"); return 0; }
