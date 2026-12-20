/* agent DA 2026-12-20: agDA_run STATE LEFT RIGHT K: run F08 K steps from LEFT [head on RIGHT[0]] RIGHT (blank elsewhere), print the result. Used to find Q of rule REC. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*M="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
int W[6][2],MV[6][2],NX[6][2]; unsigned char tp[400];
int main(int c,char**v){ /* run STATE LEFT RIGHT STEPS : prints config, padding 100 zeros each side */
  for(int s=0;s<6;s++)for(int r=0;r<2;r++){const char*p=M+s*7+r*3; if(p[2]=='-'){NX[s][r]=-1;continue;} W[s][r]=p[0]-'0';MV[s][r]=p[1]=='R'?1:-1;NX[s][r]=p[2]-'A';}
  int st=v[1][0]-'A'; int L=strlen(v[2]),R=strlen(v[3]); int h=150; for(int i=0;i<L;i++)tp[150-L+i]=v[2][i]-'0'; for(int i=0;i<R;i++)tp[150+i]=v[3][i]-'0';
  int lo=150-L,hi=150+R-1; long k=atol(v[4]);
  for(long t=0;t<k;t++){int r=tp[h]; if(NX[st][r]<0){printf("HALT\n");return 0;} tp[h]=W[st][r];h+=MV[st][r];st=NX[st][r]; if(h<lo)lo=h; if(h>hi)hi=h;}
  printf("%c ",'A'+st); for(int i=lo;i<=hi;i++){ if(i==h)printf("| "); putchar('0'+tp[i]);} if(h>hi)printf(" |"); printf("   (lo=%d)\n",lo-(150-L));
}
