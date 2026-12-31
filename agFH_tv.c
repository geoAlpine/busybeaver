/* agFH_tv.c (agent FH): plain-TM run of AGDS's tail visits TV1..TV10 (window [w,hi], blank right, left unknown), checking every
   step for the R-event windows of AGEQ (R1 at a TURN start D0 with c(y-1)=0, R2/R3 at CH0 starts, R4 at END-A starts,
   R5 at CH1 starts).  A window cell left of w is reported UNKNOWN. */
#include <stdio.h>
#include <string.h>
/* F06 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC : states A..F = 0..5 */
static const int NW[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{9,1}}, MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}}, NS[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define L 200
static int c[L]; static int W0=60;
static int cell(int p,int *unk){ if(p<W0){ *unk=1; return 0; } return c[p]; }
int main(void){
  const char *win[10]={"1111010110101","1110111010101","0111011110101","0101011110101","0111010110101","0101010110101","1101101010101","0101101010101","1101001010101","0101001010101"};
  const int st[10]={4,4,4,4,4,4,0,0,0,0};
  for(int v=0;v<10;v++){ memset(c,0,sizeof c); for(int i=0;i<13;i++) c[W0+i]=win[v][i]-'0';
    int h=W0, s=st[v], steps=0, ev[6]={0}; int unk=0;
    while(1){ int r=c[h]; int u=0;
      if(s==4 && r==0){ /* E0: round start at x=h */
        int x=h;
        if(c[x+1]==1 && c[x+2]==1 && c[x+3]==1){ int a=c[x+4],b=c[x+5],d=c[x+6],e=c[x+7],f=c[x+8]; if(a==1&&b==0&&d==1&&f==0&&(e==1||e==0)) ev[4]++; }
        if(c[x+1]==0){ int l1=cell(x-1,&u);
          if(l1==1){ if(c[x+2]==1&&c[x+3]==0&&c[x+4]==1&&c[x+6]==0) ev[2]++;
            int ok=1; const int pat[6]={0,1,1,0,1,1}; for(int j=0;j<6;j++) if(cell(x-7+j,&u)!=pat[j]) ok=0; if(ok) ev[3]++; }
          else { int n=0; while(cell(x-2-2*n,&u)==1&&cell(x-1-2*n,&u)==0) n++;
            if(n>=1&&cell(x-1-2*n,&u)==1){ int bb=x-1-2*n; int ok=1; const int pat[6]={0,1,1,0,1,1}; for(int j=0;j<6;j++) if(cell(bb-6+j,&u)!=pat[j]) ok=0; if(ok) ev[5]++; } } }
      }
      if(s==3 && r==0 && cell(h-1,&u)==0){ int y=h,n=0; while(c[y+1+n]) n++;
        int ok = n>=1; const int pat[4]={0,1,1,0}; for(int j=0;j<4;j++) if(cell(y-5+j,&u)!=pat[j]) ok=0; if(ok) ev[n&1?1:0]++; }
      if(u){ unk++; { int y=h,n=0; while(c[y+1+n]) n++; printf("  TV%d step %d state %c at w%+d reads left of w; known cells w..y-2:",v+1,steps,'A'+s,h-W0); for(int p=W0;p<=y-2;p++) putchar('0'+c[p]); printf(" (pattern 0110 at y-5..y-2) nT=%d\n",n); } }
      if(s==5&&r==0){ printf("TV%d HALT\n",v+1); break; }
      int nw=NW[s][r], mv=MV[s][r], ns=NS[s][r]; c[h]=nw; int oh=h; h+=mv; s=ns; steps++;
      if(oh==W0 && mv<0) break;          /* the exit step (left move off w) */
      if(h>=L-10){ printf("overflow\n"); break; } }
    printf("  next window: "); for(int i=0;i<13;i++) putchar('0'+c[W0+i+(v==0?7:v==1?3:v==5?2:v==9?2:0)]); printf("\n");
    printf("TV%d steps(incl. exit)=%d  R1even=%d R1odd=%d R2=%d R3=%d R4=%d R5=%d  checks touching cells left of w=%d\n",v+1,steps,ev[0],ev[1],ev[2],ev[3],ev[4],ev[5],unk);
  }
  return 0; }
