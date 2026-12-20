/* agCX_cyc.c (agent CX, 2026-12-20): follow one left 0-run of an F09-family run.
 * Waits for the first KK_j step with route gamma (previous steps F0, B0) and j >= JMIN, after step FROM. Let x be the left 1
 * of the new run. Then prints, at every B0 step and every KK step (C0 with left 1 0..), the cells x-2 .. x+WID as a string
 * (head marked by brackets, state letter), until MAXL lines.
 * usage: START_STATE=X agCX_cyc SPEC N FROM JMIN WID MAXL */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]),FROM=atoll(v[3]); int JMIN=atoi(v[4]),WID=atoi(v[5]),MAXL=atoi(v[6]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<26; unsigned char*tp=calloc(2*S,1); long p=S; long X=-1; int h1=-1,h2=-1; int lines=0;
 for(long long i=0;i<N;i++){ int b=tp[p];
  int kk=(st==2&&b==0&&tp[p-1]==0); long j=0; if(kk){ long y=p-1; while(tp[y]==0){j++;y--;} if(X<0&&i>=FROM&&h1==2&&h2==10&&j>=JMIN){ X=y; } }
  if(X>=0&&((st==1&&b==0)||kk)){ printf("%lld %c%s ",i,'A'+st,kk?"*":" "); for(long y=X-2;y<=X+WID;y++){ if(y==p)putchar('['); putchar(tp[y]?'1':'.'); if(y==p)putchar(']'); } printf("\n"); if(++lines>=MAXL) return 0; }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b]; p+=Mv[st][b]; h2=h1; h1=st*2+b; st=Nx[st][b]; }
 return 0; }
