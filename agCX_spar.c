/* agCX_spar.c (agent CX, 2026-12-20): tally (state, symbol read, position mod 4 relative to the leftmost 1 of the tape).
 * usage: START_STATE=X agCX_spar SPEC N */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,L1=-1; static long long T[6][2][4]; static long long Tn[6][2][4];
 for(long long i=0;i<N;i++){ int b=tp[p]; if(p<lo)lo=p;
  if(L1<0||tp[L1]==0){ long y=(L1<0?lo:L1); while(y<2*S-8&&tp[y]==0)y++; L1=y; }
  if(p>=L1) T[st][b][(p-L1)&3]++; else Tn[st][b][(p-L1)&3]++;
  if(H[st][b]){printf("HALT %lld\n",i);return 0;}
  tp[p]=W[st][b]; if(W[st][b]==1&&p<L1)L1=p; p+=Mv[st][b]; st=Nx[st][b]; }
 for(int a=0;a<6;a++)for(int b=0;b<2;b++){ printf("%c%d",'A'+a,b); for(int d=0;d<4;d++)printf(" %lld",T[a][b][d]); printf("   | left-of-L1"); for(int d=0;d<4;d++)printf(" %lld",Tn[a][b][d]); printf("\n"); }
 return 0; }
