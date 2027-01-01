/* agGC_front.c (agent GC, 2027-01-01): plain Turing-machine run of F06 (table written from
 * 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC) from a dumped start tape (agFV/agFZ dump line on stdin).
 * Usage: agGC_front NSTEPS ZCELL B W1 W2 ... Wn
 *   B = left cell of the first token, W1..Wn = the token widths (left to right), so u_j = B + W1 + ... + W_{j-1}.
 * Records every call into ZCELL (the head arrives on ZCELL in state E reading 0). For every token j it records the LAST step at
 * which c(u_j..u_j+3) stops being the R-node header 1011 (checked every step); if the header never comes back, that step is the
 * dissolution of tau_j by the front (the eat). At the end it prints, for each call, which tokens were already dissolved ('e').  Stops at NSTEPS or a halt. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TS (1<<22)
static unsigned char tp[TS]; static char line[1<<22];
/* state A..F = 0..5; W = write, M = move (+1 R, -1 L), N = next (6 = halt) */
static const int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{0,1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,+1},{-1,-1},{+1,+1},{0,-1}};
static const int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{6,2}};
int main(int argc,char**argv){
  long NS=atol(argv[1]), ZC=atol(argv[2]), B=atol(argv[3]); int n=argc-4; long u[64]; long x0=B;
  for(int j=0;j<n;j++){ u[j]=x0; x0+=atol(argv[4+j]); }
  if(!fgets(line,sizeof line,stdin)) return 1;
  char*p=strstr(line," lo="); long lo=atol(p+4); p=strstr(line," S="); int S=p[3]-'A';
  p=strstr(line," : "); p+=3; const long org=TS/2; long x=lo,h=-1;
  for(;*p&&*p!='\n';p++){ if(*p=='['){ h=org+x; continue; } tp[org+x]=(unsigned char)(*p-'0'); x++; }
  int wasR[64]={0}; long eat[64]; for(int j=0;j<n;j++) eat[j]=-1;
  long ncall=0, zc[256];
  for(long t=0;t<NS;t++){
    int c=tp[h];
    if(N[S][c]==6){ printf("HALT step=%ld\n",t); return 0; }
    tp[h]=W[S][c]; h+=M[S][c]; S=N[S][c];
    if(h<1||h>TS-2){ printf("OUT\n"); return 1; }
    if(S==4&&h==org+ZC&&tp[h]==0&&ncall<256) zc[ncall++]=t+1;   /* head arrives on ZCELL in state E reading 0: a call */
    for(int j=0;j<n;j++){ long q=org+u[j]; int isR=(tp[q]==1&&tp[q+1]==0&&tp[q+2]==1&&tp[q+3]==1);
      if(isR) wasR[j]=1; else if(wasR[j]){ wasR[j]=0; eat[j]=t+1; } }
  }
  for(long k=0;k<ncall;k++){ printf("ZCALL %ld step=%ld eaten(header 1011 lost for the last time before this step and never back):",k+1,zc[k]);
    for(int j=0;j<n;j++) putchar((eat[j]>0&&eat[j]<=zc[k]&&!wasR[j])?'e':'-'); printf("\n"); }
  printf("EAT(last loss of the 1011 header) per token:"); for(int j=0;j<n;j++) printf(" %d:%ld",j+1,eat[j]); printf("\nEND steps=%ld\n",NS);
  return 0; }
