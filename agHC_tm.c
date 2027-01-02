/* agHC_tm.c (agent HC, 2027-01-02): plain Turing-machine run of F08 = 1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB
 * from a given tape (TAPE env: cells 0/1 with the head cell in [..]) and state (ST env: A..F), for at most N steps.
 * Prints HALT with the step count if the undefined transition D0 is reached, else RUNNING after N steps.
 *   agHC_tm N           */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NW (1<<24)
static unsigned char c[NW];
int main(int argc,char**argv){
  long long N=atoll(argv[1]); const char*T=getenv("TAPE"); const char*S=getenv("ST");
  /* table [state][read] = write, move(+1 R, -1 L), next ; next -1 = halt */
  int wr[6][2]={{1,0},{1,1},{1,1},{0,1},{0,1},{1,0}}; int mv[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}};
  int nx[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
  long h=NW/2,k=0; for(const char*q=T;*q;q++){ if(*q=='['){ h=NW/2+k; continue;} if(*q==']') continue; c[NW/2+k]=*q-'0'; k++; }
  int st=S?S[0]-'A':0;
  for(long long s=0;s<N;s++){
    int r=c[h]; if(nx[st][r]<0){ printf("HALT after %lld steps (state %c reading %d)\n",s,'A'+st,r); return 0; }
    c[h]=wr[st][r]; h+=mv[st][r]; st=nx[st][r];
    if(h<10||h>NW-10){ printf("TAPE END\n"); return 1; } }
  printf("RUNNING after %lld steps, state %c\n",N,'A'+st); return 0; }
