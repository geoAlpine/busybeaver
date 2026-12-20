/* agCX_domall.c (agent CX, 2026-12-20): check at EVERY step that the tape has no domino "10" except possibly the domino
 * holding the head and the domino holding the rightmost 1. Dominoes are (2m+a, 2m+1+a) in absolute positions; a = ALIGN (0/1).
 * usage: START_STATE=X ALIGN=a agCX_domall SPEC N
 * Prints the first 20 violating steps with a window, and the total count of violating steps. */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int A=getenv("ALIGN")?atoi(getenv("ALIGN")):0;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S,hi1=-1; long long cnt=0,bad=0;
 #define D0(y) ((((y)-A)&~1L)+A)
 #define IS10(d) (tp[d]==1&&tp[(d)+1]==0)
 for(long long i=0;i<N;i++){ int b=tp[p];
  long hd=D0(p); long ed=hi1>=0?D0(hi1):-5; long long ex=cnt-(IS10(hd)?1:0)-((ed!=hd&&ed>=0&&IS10(ed))?1:0);
  if(ex>0){ if(bad<20){ printf("step %lld state %c p %ld:",i,'A'+st,p); for(long y=p-12;y<=p+12;y++){ if(y==p)putchar('['); putchar('0'+tp[y]); if(y==p)putchar(']'); } printf("  (domino starts %s)\n",(D0(p)==p)?"at p":"at p-1"); } bad++; }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  long d=D0(p); int was=IS10(d); tp[p]=W[st][b]; int now=IS10(d); cnt+=now-was;
  if(tp[p]==1&&p>hi1)hi1=p; if(tp[p]==0&&p==hi1){ while(hi1>0&&tp[hi1]==0)hi1--; }
  p+=Mv[st][b]; st=Nx[st][b]; }
 printf("violating steps %lld\n",bad); return 0; }
