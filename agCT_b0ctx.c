/* agCT_b0ctx.c (agent CT, 2026-12-20): F09-family B0 events.
 * (K) <=> at every B0 event at cell q, the left tape is not "... 1 0 1^(odd)" ending at q-1 (AGCT §1).
 * For every B0 event, classify by origin (how B was entered: A0, D0, F0) and the run lengths left of q:
 *   r1 = 1-run ending at q-1 (may be 0), r2 = 0-run before it, r3 = 1-run before that, r4 = 0-run (capped at CAP).
 * usage: agCT_b0ctx SPEC N [CAP]   env START_STATE.  Prints "origin r1 r2 r3 r4 count" and "VIOL" lines. */
#include <stdio.h>
#include <stdlib.h>
#define MAXC 40
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static long long cnt[3][MAXC+1][MAXC+1][MAXC+1][MAXC+1];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int CAP=c>3?atoi(v[3]):12; if(CAP>MAXC)CAP=MAXC;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S, lo=S, hi=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 int org=-1; long long viol=0;
 for(long long i=0;i<N;i++){ int b=tp[p];
  if(st==1&&b==0&&org>=0){ long x=p-1; int r[4]; for(int j=0;j<4;j++){int sym=(j%2==0)?1:0; int n=0; while(x>=lo-2&&tp[x]==sym&&n<100000){n++;x--;} if(x<lo-2){} r[j]=n; }
    if((r[0]&1)&&r[1]==1&&r[2]>=1){viol++; if(viol<10)printf("VIOL step %lld\n",i);}
    cnt[org][r[0]>CAP?CAP:r[0]][r[1]>CAP?CAP:r[1]][r[2]>CAP?CAP:r[2]][r[3]>CAP?CAP:r[3]]++; }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  /* origin of the next B: */
  int ns=Nx[st][b]; if(ns==1){ org = (st==0&&b==0)?0:(st==3&&b==0)?1:(st==5&&b==0)?2:-1; }
  tp[p]=W[st][b]; p+=Mv[st][b]; st=ns; if(p<lo)lo=p; if(p>hi)hi=p; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 const char*on[3]={"A0","D0","F0"};
 for(int o=0;o<3;o++)for(int a=0;a<=CAP;a++)for(int b2=0;b2<=CAP;b2++)for(int d=0;d<=CAP;d++)for(int e=0;e<=CAP;e++) if(cnt[o][a][b2][d][e]) printf("%s %d %d %d %d %lld\n",on[o],a,b2,d,e,cnt[o][a][b2][d][e]);
 printf("viol %lld\n",viol); return 0; }
