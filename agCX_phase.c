/* agCX_phase.c (agent CX, 2026-12-20): phase (position mod 4) statistics of F09-family runs.
 * With REL=1 positions are measured from the leftmost 1 of the tape (L1) instead of the start cell.
 * usage: START_STATE=X agCX_phase SPEC N
 * At every B0 step at q with left `1 0^z 1^k` (k>=0, z>=1, the 1 found before hitting the blank left end) it tallies
 * (q mod 4, k mod 4, z mod 4, x mod 4) where x = q-1-k-z is the cell of the 1.  Positions are relative to the start cell.
 * Every SAMPLE steps it also scans the whole tape left of the head and tallies the phase of every `1 0` pair (x, x+1)
 * with x+1 <= p-1 and every `0 1` pair (y, y+1) with y+1 <= p-1, by distance class (pair within 8 cells of the head or not). */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); long long SAMPLE=c>3?atoll(v[3]):999983;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S,lo=S; int REL=getenv("REL")?atoi(getenv("REL")):0; long L1=-1;
 static long long tb[4][4][4][4]; static long long pr[2][2][2][4]; long long nb=0;
 for(long long i=0;i<N;i++){ int b=tp[p]; if(p<lo)lo=p; long O=S; if(REL){ if(L1<0||tp[L1]==0){ long y=(L1<0?lo:L1); while(y<2*S-8&&tp[y]==0)y++; L1=y; } O=L1; }
  if(st==1&&b==0){ long y=p-1; long k=0; while(y>=lo&&tp[y]==1){k++;y--;} long z=0; while(y>=lo&&tp[y]==0){z++;y--;}
    if(y>=lo&&z>=1){ long x=y; tb[(p-O)&3][k&3][z&3][(x-O)&3]++; nb++; } }
  if(i%SAMPLE==0){ for(long y=lo;y+1<=p-1;y++){ int a=tp[y],bb=tp[y+1]; if(a!=bb){ int near=(p-1-(y+1))<8; pr[a][near][0][(y-O)&3]++; } } }
  if(H[st][b]){printf("HALT %lld\n",i);return 0;}
  tp[p]=W[st][b]; if(REL&&W[st][b]==1&&(L1<0||p<L1))L1=p; p+=Mv[st][b]; st=Nx[st][b]; }
 printf("B0 walk-start tallies (q%%4 k%%4 z%%4 x%%4 count), total %lld\n",nb);
 for(int a=0;a<4;a++)for(int b=0;b<4;b++)for(int cc=0;cc<4;cc++)for(int d=0;d<4;d++) if(tb[a][b][cc][d]) printf("Q %d %d %d %d %lld\n",a,b,cc,d,tb[a][b][cc][d]);
 for(int a=0;a<2;a++)for(int n=0;n<2;n++)for(int d=0;d<4;d++) if(pr[a][n][0][d]) printf("PAIR %s near=%d phase %d count %lld\n",a?"10":"01",n,d,pr[a][n][0][d]);
 return 0; }
