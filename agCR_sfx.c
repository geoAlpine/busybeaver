/* agCR_sfx.c (agent CR, 2026-12-20): split the left part (first 1 .. head-1) into the longest prefix in the far language
 *    FAR = 1^2 (0^z 1^o)*   with z = 3 mod 4 and o = 1 mod 4,
 * and the rest (the suffix next to the head).  Prints each distinct suffix once, as runs "<sym>:<len>" with len exact below CAP and
 * "<sym>:<CAP+((len-CAP) mod 4)>+" above, plus the step where it first occurred.  With SIDE=R the right part is mirrored first
 * (read from the far blank end toward the head) and FAR is the same expression, so the mirror machine can use the result.
 * usage: agCR_sfx SPEC N EVERY ALLUPTO CAP      samples every step up to ALLUPTO, then every EVERY steps, up to N.  env START_STATE, SIDE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static unsigned long long *ht; static size_t hc=1<<22; static int CAP;
static long rl[1<<22]; static int rs[1<<22];
static void sample(unsigned char*tp,long a,long b,int dir,long long step){ /* dir=+1: cells a..b far->near; dir=-1: cells b..a */
 int nr=0; long x=(dir>0)?a:b; long end=(dir>0)?b+1:a-1;
 while(x!=end&&!tp[x]) x+=dir;  /* leading zeros (far blank side) */
 while(x!=end){ long y=x; while(y!=end&&tp[y]==tp[x]) y+=dir; rs[nr]=tp[x]; rl[nr]=(y-x)*dir; nr++; x=y; }
 int i=0; if(nr>0&&rs[0]==1&&rl[0]==2){ i=1; while(i+1<nr&&rs[i]==0&&rl[i]%4==3&&rl[i+1]%4==1&&!(i+2==nr)) i+=2; }
 /* note: the last 1-run (touching the head) is kept in the suffix, it may still grow */
 unsigned long long h=1469598103934665603ULL; for(int j=i;j<nr;j++){ long l=rl[j]<CAP?rl[j]:CAP+((rl[j]-CAP)%4)+1000; h^=(unsigned long long)(rs[j]*100000+l); h*=1099511628211ULL; } h^=(unsigned long long)(i>0); h*=1099511628211ULL; h|=1;
 size_t k=(h*0x9E3779B97F4A7C15ULL>>20)&(hc-1); while(ht[k]){ if(ht[k]==h) return; k=(k+1)&(hc-1);} ht[k]=h;
 printf("%s %lld :", i>0?"F":"-", step); for(int j=i;j<nr;j++){ if(rl[j]<CAP) printf(" %d:%ld",rs[j],rl[j]); else printf(" %d:%ld+",rs[j],CAP+((rl[j]-CAP)%4)); } printf("\n"); }
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]),E=atoll(v[3]),A=atoll(v[4]); CAP=atoi(v[5]); int side=getenv("SIDE")&&getenv("SIDE")[0]=='R';
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 ht=calloc(hc,8); long S=1L<<26; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
 for(long long i=0;i<=N;i++){
  if(i<=A||i%E==0){ if(!side) sample(tp,lo,p-1,1,i); else sample(tp,p+1,hi,-1,i); }
  int b=tp[p]; if(H[st][b]){printf("HALT %lld\n",i);return 0;} tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p>hi)hi=p; if(p<2||p>2*S-2){printf("OUT\n");return 1;} }
 return 0; }
