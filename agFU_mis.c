/* agFU_mis.c (agent FU): what a misaligned L-word call does at the right-end edge b.
   Start: E at x, cells [x-1] = a, [x,b) = P (a prefix of `01` blocks), [b,..) = S_k (AGFR table), blank beyond.
   Run until the head first moves left of x (or 10^6 steps / halt). Report every crossing of (b-1,b) that is not a
   call (E onto b with c(b)=0) or a token return (A1 at b), and the exit. Also the aligned control P=`0101`/`0111`. */
#include <stdio.h>
#include <string.h>
static const char *FR_S[13]={"0111010101","0101010101","0111011110101","0101011110101","0111010110101","0101010110101","011101101010101","010101101010101","011101001010101","010101001010101","01111110111010101","01011110111010101","01101110111011110101"};
/* F06: 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC ; states A..F = 0..5 */
static const int WT[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}}, MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}}, NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define N 4000
int main(void){ const char *pre[4]={"010101","0101","0111","01"}; int bad_total=0;
  for(int pi=0;pi<4;pi++) for(int k=0;k<13;k++) for(int a=0;a<2;a++){
    unsigned char tp[N]; memset(tp,0,N); int x=1000; tp[x-1]=a; int L=strlen(pre[pi]); for(int i=0;i<L;i++) tp[x+i]=pre[pi][i]-'0';
    int b=x+L; int LS=strlen(FR_S[k]); for(int i=0;i<LS;i++) tp[b+i]=FR_S[k][i]-'0';
    int H=x,S=4; long st=0; int ncall=0,nret=0,nbad=0; const char*exitk="none";
    while(st<1000000){ int r=tp[H]; if(S==5&&r==0){ exitk="HALT"; break; } int w=WT[S][r],mv=MV[S][r],ns=NX[S][r]; int ph=H,ps=S;
      tp[H]=w; H+=mv; S=ns; st++;
      if(ph==b-1&&H==b){ if(ps==4&&r==0&&0==0&&S==2) {} if(tp[b]==0&&(S==2||1)) { /* entered b moving right */ }
        if(ps==4||ps==0||ps==1||ps==2||ps==3||ps==5){} }
      if(ph==b-1&&H==b){ /* right crossing: must be E-move onto a 0 */ if(!(S==4&&tp[b]==0)) nbad++; else ncall++; }
      if(ph==b&&H==b-1){ if(ps==0&&r==1) nret++; else nbad++; }
      if(H<x){ exitk=(ph==x&&S==3&&tp[x]==0)?"contract-return":"other-left-exit"; break; } }
    printf("pre=%-6s k=%2d a=%d steps=%ld calls@b=%d tokret@b=%d BAD=%d exit=%s\n",pre[pi],k,a,st,ncall,nret,nbad,exitk);
    if(pi==0||pi==3) bad_total+=nbad; }
  printf("misaligned prefixes total bad crossings: %d\n",bad_total); return 0; }
