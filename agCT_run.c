/* agCT_run.c (agent CT, 2026-12-20): run a 6-state table from a given finite tape (blank elsewhere).
 * usage: agCT_run SPEC STATE TAPE N [SHOW]   TAPE like 0011[0]0101011 (head cell in brackets).
 * Counts K3-events (left 0 1 0) and halting-pattern events (left 1 0 1 0) among the K-events.
 * Reports every (K)-event (state C reads 1 at p with (p-2,p-1)=(1,0)) up to 5, "C left 10" events on 0 up to 5, a halt, and
 * prints the configuration (window of SHOW cells each side) around the first K-event if SHOW>0. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
int main(int c,char**v){ const char*s=v[1]; int st=v[2][0]-'A'; const char*T=v[3]; long long N=atoll(v[4]); int SH=c>5?atoi(v[5]):0;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<26; unsigned char*tp=calloc(2*S,1); long x=S,p=S; for(const char*q=T;*q;q++){ if(*q=='['){p=x;continue;} if(*q==']')continue; tp[x++]=*q-'0'; }
 int nk=0,n0=0; long long nk3=0,nhp=0; long long i;
 for(i=0;i<N;i++){ int b=tp[p];
  if(st==2&&tp[p-2]==1&&tp[p-1]==0){ if(b==1){ if(tp[p-3]==0){nk3++; if(tp[p-4]==1)nhp++;} if(nk<5) printf("KEVENT step %lld\n",i); if(nk==0&&SH){ for(long y=p-SH;y<=p+SH;y++){if(y==p)putchar('[');putchar('0'+tp[y]);if(y==p)putchar(']');} printf(" C\n"); } nk++; } else { if(n0<5) printf("C0-left-10 step %lld\n",i); n0++; } }
  if(H[st][b]){printf("HALT at step %lld\n",i);break;}
  tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<8||p>2*S-8){printf("OUT %lld\n",i);return 1;} }
 printf("steps %lld kevents %d (of which K3 %lld, halting pattern %lld) c0left10 %d\n",i,nk,nk3,nhp,n0); return 0; }
