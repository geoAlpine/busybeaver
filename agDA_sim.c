/* agent DA 2026-12-20: F08 simulator. agDA_sim STEPS MODE [T0 T1]; MODE L/R = print the tape when the head is on the leftmost/rightmost visited cell, A = every step in [T0,T1]. Width at 1e9 = 237 (= TARGETS w1e9). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* F08 sim; prints tape at events. mode 'L': each time head is at leftmost visited cell; 'R': rightmost; 'A' every step in [t0,t1] */
static const char*M="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
int W[6][2],MV[6][2],NX[6][2];
#define N 20000
unsigned char tp[N];
int main(int c,char**v){
  for(int s=0;s<6;s++)for(int r=0;r<2;r++){const char*p=M+s*7+r*3; if(p[2]=='-'){NX[s][r]=-1;continue;} W[s][r]=p[0]-'0';MV[s][r]=p[1]=='R'?1:-1;NX[s][r]=p[2]-'A';}
  long long T=atoll(v[1]); char mode=v[2][0]; long long t0=c>3?atoll(v[3]):0,t1=c>4?atoll(v[4]):T;
  int h=N/2,lo=h,hi=h,st=0;
  for(long long t=0;t<T;t++){
    int pr=0;
    if(t>=t0&&t<=t1){ if(mode=='A')pr=1; else if(mode=='L'&&h==lo)pr=1; else if(mode=='R'&&h==hi)pr=1;}
    if(pr){printf("%lld %c ",t,'A'+st);for(int i=lo;i<=hi;i++){if(i==h)putchar('[');putchar('0'+tp[i]);if(i==h)putchar(']');}putchar('\n');}
    int r=tp[h]; if(NX[st][r]<0){printf("HALT %lld\n",t);return 0;}
    tp[h]=W[st][r];h+=MV[st][r];st=NX[st][r]; if(h<lo)lo=h; if(h>hi)hi=h; if(h<1||h>=N-1){printf("OVF\n");return 1;}
  }
}
