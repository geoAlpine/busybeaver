/* agent DC 2026-12-20: halting-member test for F08 forms with arbitrary counter digits.
   agDC_hm SNAPFILE STATE NL ROFF NR TRIALS STEPS SEED
   SNAPFILE: one line, the tape with the head cell in [ ] (as printed by agDA_sim).  The NL 4-cell groups left of the head are
   L digits (each replaced at random by 0101 or 1111); the NR groups starting ROFF cells right of the head are R digits (1101 or 1111).
   Each member is run up to STEPS steps; prints the number of halts and, for the first halts, the digits and the halting step. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*M="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
int W[6][2],MV[6][2],NX[6][2];
#define N 400000
static unsigned char base[N],tp[N]; static char line[1<<20];
static unsigned long long rs; static unsigned rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (unsigned)rs;}
int main(int c,char**v){
  for(int s=0;s<6;s++)for(int r=0;r<2;r++){const char*p=M+s*7+r*3; if(p[2]=='-'){NX[s][r]=-1;continue;} W[s][r]=p[0]-'0';MV[s][r]=p[1]=='R'?1:-1;NX[s][r]=p[2]-'A';}
  FILE*f=fopen(v[1],"r"); if(!f||!fgets(line,sizeof line,f))return 2;
  int st0=v[2][0]-'A',NL=atoi(v[3]),ROFF=atoi(v[4]),NR=atoi(v[5]); long tr=atol(v[6]); long long T=atoll(v[7]); rs=atoll(v[8])*2654435761ULL+1;
  int h0=N/2,pos=h0,hd=-1; /* place the line so that the head cell is at h0 */
  char*b=strchr(line,'['); int off=(int)(b-line);
  int x=h0-off; for(char*p=line;*p&&*p!='\n';p++){ if(*p=='['){hd=x;continue;} if(*p==']')continue; base[x++]=*p-'0'; } (void)pos;
  long halts=0;
  for(long t=0;t<tr;t++){
    memcpy(tp,base,N);
    for(int k=0;k<NL;k++){ const char*d=(rnd()&1)?"1111":"0101"; for(int j=0;j<4;j++) tp[hd-4*(k+1)+j]=d[j]-'0'; }
    for(int k=0;k<NR;k++){ const char*d=(rnd()&1)?"1111":"1101"; for(int j=0;j<4;j++) tp[hd+ROFF+4*k+j]=d[j]-'0'; }
    unsigned char sv[64]; for(int k=0;k<NL;k++)sv[k]=tp[hd-4*(k+1)]; for(int k=0;k<NR;k++)sv[NL+k]=tp[hd+ROFF+4*k+2];
    int h=hd,st=st0; long long s;
    for(s=0;s<T;s++){ int r=tp[h]; if(NX[st][r]<0)break; tp[h]=W[st][r];h+=MV[st][r];st=NX[st][r]; if(h<2||h>N-3){s=-1;break;} }
    if(s>=0&&s<T){ halts++; if(halts<=10){ printf("HALT step %lld  L(lsb first) ",s); for(int k=0;k<NL;k++)putchar(sv[k]?'0':'1'); printf("  R "); for(int k=0;k<NR;k++)putchar(sv[NL+k]?'1':'0'); putchar('\n'); } }
    if(s<0) printf("OVERFLOW trial %ld\n",t);
  }
  printf("trials %ld halts %ld\n",tr,halts);
}
