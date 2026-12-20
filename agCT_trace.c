/* agCT_trace.c (agent CT, 2026-12-20): print the configurations around the first K events "C with left (p-2,p-1)=(1,0)".
 * usage: agCT_trace SPEC N BEFORE AFTER MAXEV [W]  env START_STATE.  Window of W cells each side (default 30). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int BEF=atoi(v[3]),AFT=atoi(v[4]),MX=atoi(v[5]); int WW=c>6?atoi(v[6]):30;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S; int st0=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0; int st=st0;
 /* pass 1: find events */ long long ev[64]; int ne=0;
 for(long long i=0;i<N&&ne<MX;i++){int b=tp[p]; if(st==2&&tp[p-2]==1&&tp[p-1]==0) ev[ne++]=i; if(H[st][b])break; tp[p]=W[st][b];p+=Mv[st][b];st=Nx[st][b];}
 memset(tp,0,2*S); p=S; st=st0; int e=0;
 for(long long i=0;i<N&&e<ne;i++){int b=tp[p];
  if(i>=ev[e]-BEF){ printf("%lld %c ",i,'A'+st); for(long x=p-WW;x<=p+WW;x++){if(x==p)putchar('[');putchar('0'+tp[x]);if(x==p)putchar(']');} printf("%s\n",i==ev[e]?"   <== C left 10":""); }
  if(i>=ev[e]+AFT){e++; printf("--\n");}
  if(H[st][b])break; tp[p]=W[st][b];p+=Mv[st][b];st=Nx[st][b];}
 return 0; }
