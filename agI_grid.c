/* grid: config $ 1^2 (01)^j [B0] 1^3 0^(5d+3) 1 TAIL, run N steps; report halt time */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],M[6][2],X[6][2],H[6][2];
#define S (1L<<24)
static unsigned char t[2*S];
int main(int c,char**v){ const char*s="1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---";
 for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = s + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
 int J=atoi(v[1]), D=atoi(v[2]); long long N=atoll(v[3]); int tail=atoi(v[4]);
 for(int j=0;j<=J;j++){ printf("j=%d:",j); for(int d=0;d<=D;d++){
   memset(t,0,sizeof t); long p=S; long q=p-2*j-2; t[q]=t[q+1]=1; for(int k=0;k<j;k++) t[p-2*j+2*k+1]=1;
   long r=p+1; for(int k=0;k<3;k++) t[r++]=1; r+=5*d+3; t[r++]=1;
   for(int k=0;k<tail;k++){ r+=4; t[r++]=1; }
   int st=1; long long n; int res=0;
   for(n=0;n<N;n++){ int y=t[p]; if(H[st][y]){res=1;break;} t[p]=W[st][y]; p+=M[st][y]; st=X[st][y]; if(p<10||p>2*S-10){res=2;break;} }
   printf(" %c",res==1?'H':res==2?'O':'.'); fflush(stdout);
 } printf("\n"); }
 return 0;}
