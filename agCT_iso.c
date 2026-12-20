/* agCT_iso.c (agent CT, 2026-12-20): isolated zeros ("1 0 1") left of the head, F09 family.
 * At every step where the machine is in state ST (letter) reading SYM (or any if SYM=2), find the isolated zeros at cells < p
 * (pattern tp[x-1]=1,tp[x]=0,tp[x+1]=1 with x+1<p ... x+1 <= p-1) and histogram the distance p-x of the FARTHEST one (0 = none).
 * usage: agCT_iso SPEC N ST SYM   env START_STATE.  Also prints the first configurations with farthest distance >= DUMP (env). */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2]; static long long hist[1001];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int ST=v[3][0]-'A', SYM=atoi(v[4]);
 int DUMP=getenv("DUMP")?atoi(getenv("DUMP")):1000000; int nd=0;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S, lo=S, hi=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 for(long long i=0;i<N;i++){ int b=tp[p];
  if(st==ST&&(SYM==2||b==SYM)){ long far=0; for(long x=lo;x<p-1;x++) if(tp[x]==0&&tp[x-1]==1&&tp[x+1]==1){far=p-x;break;}
    hist[far>1000?1000:far]++;
    if(far>=DUMP&&nd<5){nd++; printf("DUMP step %lld state %c head %d |",i,'A'+st,b); for(long x=lo;x<=hi;x++){ if(x==p)printf("[");putchar('0'+tp[x]); if(x==p)printf("]");} printf("\n");} }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p>hi)hi=p; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 for(int d=0;d<=1000;d++) if(hist[d]) printf("far %d %lld\n",d,hist[d]); return 0; }
