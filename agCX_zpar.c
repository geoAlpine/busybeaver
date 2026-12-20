/* agCX_zpar.c (agent CX, 2026-12-20): Z-parity check at every step.
 * A "fall" is a cell y with tape[y-1]=1, tape[y]=0. Excluded falls: y in [p-EXL, p+EXR] (head vicinity) and the tail fall
 * y = (rightmost 1)+1. Z-par holds at a step if all non-excluded falls have the same parity.
 * XLAST=1 also excludes the last fall before the final 1-run (the end marker).
 * usage: START_STATE=X EXL=l EXR=r agCX_zpar SPEC N [SHOW]
 * Reports the number of violating steps, the number of maximal violating episodes, the longest episode, and the
 * first SHOW episodes (start step, state, window). Also tallies (state, symbol, parity of p relative to the falls' parity)
 * at non-violating steps where the parity is defined. */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int SH=c>3?atoi(v[3]):5;
 int XLAST=getenv("XLAST")?atoi(getenv("XLAST")):0; int EXL=getenv("EXL")?atoi(getenv("EXL")):0, EXR=getenv("EXR")?atoi(getenv("EXR")):1;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S,hi1=-1; long long cz[2]={0,0};
 #define FALL(y) (tp[(y)-1]==1&&tp[y]==0)
 long long bad=0,eps=0,cur=0,longest=0; static long long T[6][2][2];
 for(long long i=0;i<N;i++){ int b=tp[p];
  long long e[2]={cz[0],cz[1]}; for(long y=p-EXL;y<=p+EXR;y++) if(FALL(y)) e[y&1]--; long t=hi1+1; if(hi1>=0&&(t<p-EXL||t>p+EXR)&&FALL(t)) e[t&1]--;
  if(XLAST&&hi1>=0){ long y=hi1; while(y>p+EXR&&tp[y]==1)y--; if(y>p+EXR&&FALL(y)) e[y&1]--; }
  if(e[0]>0&&e[1]>0){ if(cur==0){ eps++; if(eps<=SH){ printf("episode at step %lld state %c falls even %lld odd %lld:",i,'A'+st,e[0],e[1]); for(long y=p-14;y<=p+14;y++){ if(y==p)putchar('['); putchar('0'+tp[y]); if(y==p)putchar(']'); } printf("\n"); } } cur++; bad++; }
  else { if(cur>0&&eps<=SH) printf("  episode end at step %lld (length %lld)\n",i,cur); if(cur>longest)longest=cur; cur=0; if(e[0]+e[1]>0){ int a=e[0]>0?0:1; T[st][b][(p-a)&1]++; } }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  for(long y=p;y<=p+1;y++) if(FALL(y)) cz[y&1]--;
  tp[p]=W[st][b];
  for(long y=p;y<=p+1;y++) if(FALL(y)) cz[y&1]++;
  if(tp[p]==1&&p>hi1)hi1=p; if(tp[p]==0&&p==hi1){ while(hi1>0&&tp[hi1]==0)hi1--; }
  p+=Mv[st][b]; st=Nx[st][b]; }
 if(cur>longest)longest=cur;
 printf("violating steps %lld episodes %lld longest %lld\n",bad,eps,longest);
 for(int a=0;a<6;a++)for(int b=0;b<2;b++) printf("%c%d parity(p-a) 0:%lld 1:%lld\n",'A'+a,b,T[a][b][0],T[a][b][1]);
 return 0; }
