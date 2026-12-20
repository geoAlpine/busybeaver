/* agent DC 2026-12-20: agDC_run STATE LEFT RIGHT [MAXSTEPS]: run F08 from LEFT [head on RIGHT[0]] RIGHT (cells outside are 'x' = unknown;
   reading one stops the run) until the head is again in the same STATE on the same cell; prints steps and the tape, or where it stopped. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*M="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
int W[6][2],MV[6][2],NX[6][2]; signed char tp[4000];
int main(int c,char**v){
  for(int s=0;s<6;s++)for(int r=0;r<2;r++){const char*p=M+s*7+r*3; if(p[2]=='-'){NX[s][r]=-1;continue;} W[s][r]=p[0]-'0';MV[s][r]=p[1]=='R'?1:-1;NX[s][r]=p[2]-'A';}
  memset(tp,-1,sizeof tp);
  int st0=v[1][0]-'A',st=st0; int L=strlen(v[2]),R=strlen(v[3]); int h0=2000,h=h0;
  for(int i=0;i<L;i++)tp[h0-L+i]=v[2][i]=='$'?0:v[2][i]-'0'; for(int i=0;i<R;i++)tp[h0+i]=v[3][i]=='$'?0:v[3][i]-'0';
  long k=c>4?atol(v[4]):1000000;
  for(long t=0;t<k;t++){
    if(t>0&&st==st0&&h==h0){printf("BACK %ld: ",t);goto pr;}
    int r=tp[h]; if(r<0){printf("UNKNOWN cell %d at %ld: ",h-h0,t);goto pr;} if(NX[st][r]<0){printf("HALT at %ld: ",t);goto pr;}
    if(getenv("DCV")){printf("%3ld %c ",t,'A'+st);for(int i=h0-L;i<h0+R;i++){if(i==h)putchar(91);putchar(tp[i]<0?120:48+tp[i]);if(i==h)putchar(93);}putchar(10);}
    tp[h]=W[st][r];h+=MV[st][r];st=NX[st][r];}
  printf("MAX: ");
pr:
  printf("%c ",'A'+st); for(int i=h0-L;i<h0+R;i++){ if(i==h)printf("[");putchar(tp[i]<0?'x':'0'+tp[i]); if(i==h)printf("]");} printf("  (head %d)\n",h-h0);
}
