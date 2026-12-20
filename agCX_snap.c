/* agCX_snap.c (agent CX, 2026-12-20): print run-length snapshots of F09-family runs.
 * usage: START_STATE=X agCX_snap SPEC N FROM EVERY [EVENT]
 * EVENT: 0 = every EVERY steps; 1 = at every B0 step (from step FROM on, at most EVERY lines).
 * TAPE=<cells with [head]> and START_STATE set the initial configuration (default blank).
 * EVENT 2 = every step from FROM on (at most EVERY lines).
 * Output: step state | left runs (far..near, as v^n) [head symbol] right runs (near..far). */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static unsigned char*tp; static long lo,hi;
static void show(long long i,int st,long p){
  printf("%lld %c |",i,'A'+st); long y=lo; while(y<p){ int v=tp[y]; long n=0; while(y<p&&tp[y]==v){n++;y++;} printf(" %d^%ld",v,n);} 
  printf(" [%d]",tp[p]); y=p+1; while(y<=hi){int v=tp[y]; long n=0; while(y<=hi&&tp[y]==v){n++;y++;} printf(" %d^%ld",v,n);} printf("\n"); }
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]),FROM=atoll(v[3]),EV=atoll(v[4]); int mode=c>5?atoi(v[5]):0;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<27; tp=calloc(2*S,1); long p=S; lo=hi=S; long long cnt=0;
 const char*T=getenv("TAPE"); if(T){ long x=S; for(const char*q=T;*q;q++){ if(*q=='['){p=x;continue;} if(*q==']')continue; tp[x++]=*q-'0'; } hi=x-1; }
 for(long long i=0;i<N;i++){ int b=tp[p]; if(p<lo)lo=p; if(p>hi)hi=p;
  if(i>=FROM){ if(mode==0){ if((i-FROM)%EV==0) show(i,st,p);} else if(mode==1&&st==1&&b==0){ show(i,st,p); if(++cnt>=EV) break; } else if(mode==2){ show(i,st,p); if(++cnt>=EV) break; } }
  if(H[st][b]){printf("HALT %lld\n",i);return 0;}
  tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; }
 return 0; }
