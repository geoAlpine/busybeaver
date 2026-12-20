/* agCV_kkj.c (agent CV, 2026-12-20): KK_j steps on the F09 table: C reads 0 at p and cells p-j-1..p-1 = 1 0^j (j <= 63);
 * counted by j and by route: D1 (walk end), B0 after D0, B0 after F0, other.  Also prints the first steps of each (j, route)
 * with j in {1,2,5,6} and every (j,route) histogram line with its first step.
 * usage: agCV_kkj SPEC N   env START_STATE */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static long long h[64][4], fs[64][4];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<28; unsigned char*tp=calloc(2*S,1); long p=S, lo=p; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0, p1=-1, p2=-1; long long i;
 for(i=0;i<N;i++){ int b=tp[p];
  if(st==2&&b==0){ int j=0; long x=p-1; while(tp[x]==0&&j<64&&x>=lo){j++;x--;} if(x>=lo&&j<64&&tp[x]==1){ int r= p1==3?0 : (p1==1&&p2==3)?1 : (p1==1&&p2==5)?2 : 3; if(!h[j][r]) fs[j][r]=i; h[j][r]++; } }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b]; p2=p1; p1=st; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 const char*rn[4]={"D1(walk end)","D0,B0","F0,B0","other"};
 for(int j=0;j<64;j++)for(int r=0;r<4;r++) if(h[j][r]) printf("KK_%d via %s : %lld first %lld\n",j,rn[r],h[j][r],fs[j][r]);
 return 0; }
