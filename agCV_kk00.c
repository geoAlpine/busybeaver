/* agCV_kk00.c (agent CV, 2026-12-20): KK00 steps (C reads 0 at p with (p-3,p-2,p-1) = (1,0,0)) and KK0 steps on the F09
 * table.  For each: step, kind, previous state, the left run lengths from the head (0-run containing p-1.., then 1-run r1,
 * 0-run z1, 1-run r2, 0-run z2; capped at 999), and cells p+1..p+6.
 * usage: agCV_kk00 SPEC N MAXEV   env START_STATE */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int MX=atoi(v[3]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S, lo=p; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0, pr=-1; int ne=0; long long i;
 for(i=0;i<N&&ne<MX;i++){ int b=tp[p];
  if(st==2&&b==0&&tp[p-1]==0&&(tp[p-2]==1||(tp[p-2]==0&&tp[p-3]==1))){ ne++; long x=p-1; int L[5];
    for(int r=0;r<5;r++){ int want=(r%2==0)?0:1; int n=0; while(tp[x]==want&&n<999&&x>=lo){n++;x--;} L[r]=(x<lo)?-1:n; if(x<lo){for(int u=r+1;u<5;u++)L[u]=-1;break;} }
    printf("%lld %s from %c left: 0^%d 1^%d 0^%d 1^%d 0^%d right:",i,tp[p-2]==1?"KK0 ":"KK00",pr<0?'-':'A'+pr,L[0],L[1],L[2],L[3],L[4]); for(int u=1;u<=6;u++)putchar('0'+tp[p+u]); putchar('\n'); }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b]; pr=st; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 return 0; }
