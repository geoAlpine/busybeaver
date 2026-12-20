/* agCX_dom.c (agent CX, 2026-12-20): domino statistics. Cells are paired (L1+2m, L1+2m+1), L1 = leftmost 1 of the tape.
 * Every SAMPLE steps the whole tape is scanned and dominoes are tallied by type (00 01 10 11), side (left/right of the head)
 * and distance class d = min(distance to head, 9) of the nearer cell. Dominoes containing the head cell are skipped.
 * usage: START_STATE=X agCX_dom SPEC N SAMPLE */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]),SA=atoll(v[3]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S,L1=-1; static long long T[2][10][4];
 for(long long i=0;i<N;i++){ int b=tp[p]; if(p<lo)lo=p; if(p>hi)hi=p;
  if(L1<0||tp[L1]==0){ long y=(L1<0?lo:L1); while(y<2*S-8&&tp[y]==0)y++; L1=y; }
  if(i%SA==0){ long y0=L1-((L1-lo+1)/2)*2; for(long y=y0;y+1<=hi+1;y+=2){ if(y==p||y+1==p)continue; int side=y>p; long d=side?y-p:p-(y+1); if(d>9)d=9; T[side][d][tp[y]*2+tp[y+1]]++; } }
  if(H[st][b]){printf("HALT %lld\n",i);return 0;}
  tp[p]=W[st][b]; if(W[st][b]==1&&p<L1)L1=p; p+=Mv[st][b]; st=Nx[st][b]; }
 for(int sd=0;sd<2;sd++)for(int d=1;d<10;d++){ printf("%s d=%d",sd?"R":"L",d); for(int t=0;t<4;t++)printf(" %d%d:%lld",t>>1,t&1,T[sd][d][t]); printf("\n"); }
 return 0; }
