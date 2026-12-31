/* agFP_real.c -- agent FP. Plain TM run of F08 from the blank tape; collects the local items
 * (q,fL,l,h,r,fR) and grams of agFP_cps.c that the real run produces, and (optionally) checks that each one
 * lies in a fixpoint file written by agFP_ctl (flag DFAs) (soundness sanity check), and counts query patterns.
 * usage: agFP_real n steps [fixpoint.bin [dump.bin]]   (dump: the real sets in agFP_ctl format, DL = DR = flag)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static const char *TM = "1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
static int W[6][2], D[6][2], NQ[6][2];
#define TAPE (1<<24)
static uint8_t tape[TAPE];
static int n; static uint64_t M;
#define LIDX(q,fl,l,h,r,fr) ((((((uint64_t)(q)*2+(fl))*M+(l))*2+(h))*M+(r))*2+(fr))
#define GIDX(f,g) ((uint64_t)(f)*M+(g))
static int getb(uint8_t*a,uint64_t i){return (a[i>>3]>>(i&7))&1;}
static int setb(uint8_t*a,uint64_t i){if(getb(a,i))return 0;a[i>>3]|=1<<(i&7);return 1;}
int main(int argc,char**argv){
  n=atoi(argv[1]); M=1ull<<n; long long T=atoll(argv[2]);
  for(int q=0;q<6;q++)for(int s=0;s<2;s++){const char*p=TM+q*7+s*3;
    if(p[0]=='-'){NQ[q][s]=-1;}else{W[q][s]=p[0]-'0';D[q][s]=(p[1]=='R')?1:-1;NQ[q][s]=p[2]-'A';}}
  uint64_t NL=6ull*2*M*2*M*2, NG=2*M;
  uint8_t *LOC=calloc(NL/8+1,1),*GL=calloc(NG/8+1,1),*GR=calloc(NG/8+1,1);
  uint8_t *FL=0,*FGL=0,*FGR=0;
  if(argc>3){ /* fixpoint file in agFP_ctl format, flag DFAs only */
    FILE*f=fopen(argv[3],"rb"); int hd[3], dd[8];
    if(!f||fread(hd,sizeof hd,1,f)!=1||hd[0]!=n||hd[1]!=2||hd[2]!=2||fread(dd,sizeof(int),8,f)!=8||dd[0]||dd[1]!=1||dd[2]!=1||dd[3]!=1||dd[4]||dd[5]!=1||dd[6]!=1||dd[7]!=1){fprintf(stderr,"need an agFP_ctl file with n=%d and flag DFAs\n",n);return 1;}
    FL=malloc(NL/8+1);FGL=malloc(NG/8+1);FGR=malloc(NG/8+1);
    if(fread(FL,1,NL/8+1,f)!=NL/8+1||fread(FGL,1,NG/8+1,f)!=NG/8+1||fread(FGR,1,NG/8+1,f)!=NG/8+1){fprintf(stderr,"short\n");return 1;} fclose(f);}
  long x=TAPE/2, lo=x, hi=x;   /* lo..hi: cells ever 1 lie inside */
  int q=0; long long t; long long bad=0;
  for(t=0;t<=T;t++){
    /* local item */
    uint64_t l=0,r=0; for(int i=0;i<n;i++){ l|=(uint64_t)tape[x-n+i]<<i; r|=(uint64_t)tape[x+1+i]<<i; }
    int fl=0,fr=0; for(long j=lo;j<x-n;j++) if(tape[j]){fl=1;break;}
    for(long j=hi;j>x+n;j--) if(tape[j]){fr=1;break;}
    uint64_t id=LIDX(q,fl,l,tape[x],r,fr); setb(LOC,id); if(FL&&!getb(FL,id))bad++;
    /* grams adjacent to the head on both sides (every gram is adjacent at some time) */
    setb(GL,GIDX(fl,l)); setb(GR,GIDX(fr,r));
    if(FL){ if(!getb(FGL,GIDX(fl,l)))bad++; if(!getb(FGR,GIDX(fr,r)))bad++; }
    int h=tape[x]; if(NQ[q][h]<0){printf("halt at %lld\n",t);break;}
    tape[x]=W[q][h]; if(tape[x]){ if(x<lo)lo=x; if(x>hi)hi=x; }
    x+=D[q][h]; q=NQ[q][h];
    if(x<n+2||x>TAPE-n-2){printf("tape overflow\n");break;}
    if(x-n-1<lo) lo=x-n-1; if(x+n+1>hi) hi=x+n+1;  /* keep scan bounds safe (cells there may be 0) */
  }
  uint64_t c=0,cl=0,cr=0; for(uint64_t i=0;i<NL;i++)c+=getb(LOC,i); for(uint64_t i=0;i<NG;i++){cl+=getb(GL,i);cr+=getb(GR,i);}
  printf("n=%d steps=%lld realLOC=%llu realGL=%llu realGR=%llu notInFixpoint=%lld\n",n,t,(unsigned long long)c,(unsigned long long)cl,(unsigned long long)cr,bad);
  if(argc>4){ FILE*fo=fopen(argv[4],"wb"); int hd[3]={n,2,2}; int dd[4]={0,1,1,1}; fwrite(hd,sizeof hd,1,fo); fwrite(dd,sizeof(int),4,fo); fwrite(dd,sizeof(int),4,fo);
    fwrite(LOC,1,NL/8+1,fo); fwrite(GL,1,NG/8+1,fo); fwrite(GR,1,NG/8+1,fo); fclose(fo); }
  return 0;
}
