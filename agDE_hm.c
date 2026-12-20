/* agent DE 2026-12-20: halting-member test for the agDE stage family (F08): L_high digits, left end, L_low and R digits at random.
   agDE_hm SNAPFILE STATE S KMAX NL ROFF NR TRIALS STEPS SEED
   SNAPFILE: one line, tape with the head cell in [ ] (agDA_sim format), the head at a checkpoint K (C on the pivot 0).
   S: the block between L_high and the marker 1101 (tape order).  Everything left of S is replaced by  E D_k ... D_1,  E in {"", 10, 111},
   k in 1..KMAX, D in {1010, 1111}.  NL L_low digits left of the head (0101/1111) and NR R digits from head+ROFF (1101/1111) at random as in agDC_hm.
   Runs each member STEPS steps.  Prints halts, and how many members still have S at the same place at the end (S kept). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*M="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
int W[6][2],MV[6][2],NX[6][2];
#define N 400000
static unsigned char base[N],tp[N]; static char line[1<<20];
static unsigned long long rs; static unsigned rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (unsigned)rs;}
int main(int c,char**v){
  if(c<11){fprintf(stderr,"usage\n");return 2;}
  for(int s=0;s<6;s++)for(int r=0;r<2;r++){const char*p=M+s*7+r*3; if(p[2]=='-'){NX[s][r]=-1;continue;} W[s][r]=p[0]-'0';MV[s][r]=p[1]=='R'?1:-1;NX[s][r]=p[2]-'A';}
  FILE*f=fopen(v[1],"r"); if(!f||!fgets(line,sizeof line,f))return 2;
  int st0=v[2][0]-'A'; const char*S=v[3]; int SL=strlen(S),KMAX=atoi(v[4]),NL=atoi(v[5]),ROFF=atoi(v[6]),NR=atoi(v[7]); long tr=atol(v[8]); long long T=atoll(v[9]); rs=atoll(v[10])*2654435761ULL+1;
  int h0=N/2,hd=-1,lo=-1,hi; char*b=strchr(line,'['); int off=(int)(b-line);
  int x=h0-off; lo=x; for(char*p=line;*p&&*p!='\n';p++){ if(*p=='['){hd=x;continue;} if(*p==']')continue; base[x++]=*p-'0'; } hi=x;
  /* S followed by the marker 1101, left of the L_low digits */
  int sp=-1; for(int i=lo;i+SL+4<=hd;i++){ int ok=1; for(int j=0;j<SL;j++) if(base[i+j]!=S[j]-'0'){ok=0;break;} if(ok&&base[i+SL]==1&&base[i+SL+1]==1&&base[i+SL+2]==0&&base[i+SL+3]==1){sp=i;break;} }
  if(sp<0){fprintf(stderr,"S not found\n");return 2;}
  fprintf(stderr,"S at offset %d from the left end, head at %d\n",sp-lo,hd-lo);
  long halts=0,kept=0; const char*E[3]={"","10","111"};
  for(long t=0;t<tr;t++){
    memcpy(tp,base,N); for(int i=0;i<sp;i++) tp[i]=0;
    int k=1+rnd()%KMAX, e=rnd()%3, q=sp;
    char desc[256]; int dl=0;
    for(int d=0;d<k;d++){ const char*w=(rnd()&1)?"1111":"1010"; q-=4; for(int j=0;j<4;j++) tp[q+j]=w[j]-'0'; desc[dl++]=w[1]=='1'?'1':'0'; }
    int el=strlen(E[e]); q-=el; for(int j=0;j<el;j++) tp[q+j]=E[e][j]-'0'; desc[dl]=0;
    for(int kk=0;kk<NL;kk++){ const char*d=(rnd()&1)?"1111":"0101"; for(int j=0;j<4;j++) tp[hd-4*(kk+1)+j]=d[j]-'0'; }
    for(int kk=0;kk<NR;kk++){ const char*d=(rnd()&1)?"1111":"1101"; for(int j=0;j<4;j++) tp[hd+ROFF+4*kk+j]=d[j]-'0'; }
    int h=hd,st=st0; long long s;
    for(s=0;s<T;s++){ int r=tp[h]; if(NX[st][r]<0)break; tp[h]=W[st][r];h+=MV[st][r];st=NX[st][r]; if(h<2||h>N-3){s=-1;break;} }
    if(s>=0&&s<T){ halts++; if(halts<=10) printf("HALT step %lld  end '%s'  L_high digits (lsb first) %s\n",s,E[e],desc); }
    if(s<0) printf("OVERFLOW trial %ld\n",t);
    int ok=1; for(int j=0;j<SL;j++) if(tp[sp+j]!=S[j]-'0'){ok=0;break;} kept+=ok;
  }
  printf("trials %ld halts %ld S-kept-at-end %ld\n",tr,halts,kept);
}
