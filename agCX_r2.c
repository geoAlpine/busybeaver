/* agCX_r2.c (agent CX, 2026-12-20): right-side 1-runs of even length.
 * A right window `0 1^r 0` (cells y..y+r+1, y >= p+1) can become counted only at a left move writing 0 at p = y, i.e. at a
 * D step (AGCV §2). At every D step this program measures r (the 1-run starting at p+1) and whether a 1 exists right of the
 * run's closing 0 ("interior") or not ("last"). It tallies (r mod 4, interior/last) and prints the first SHOW interior even
 * cases with step and a window.
 * usage: START_STATE=X agCX_r2 SPEC N [SHOW] */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int SH=c>3?atoi(v[3]):5;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S,hi1=S; static long long T[4][2]; int shown=0;
 for(long long i=0;i<N;i++){ int b=tp[p];
  if(st==3){ long y=p+1; long r=0; while(tp[y]==1){r++;y++;} if(r>=1){ int inter=(y+1<=hi1); T[r&3][inter]++;
     if(inter&&(r%2==0)&&shown<SH){ shown++; printf("step %lld D%d p r=%ld: ",i,b,r); for(long z=p-10;z<=p+r+20&&z<=hi1+2;z++){ if(z==p)putchar('['); putchar('0'+tp[z]); if(z==p)putchar(']'); } printf("\n"); } } }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b]; if(tp[p]==1&&p>hi1)hi1=p; if(tp[p]==0&&p==hi1){ while(tp[hi1]==0)hi1--; }
  p+=Mv[st][b]; st=Nx[st][b]; }
 for(int r=0;r<4;r++) printf("r%%4=%d last %lld interior %lld\n",r,T[r][0],T[r][1]);
 return 0; }
