/* agFP_leak.c -- agent FP. Diagnostic: computes the n-gram + DFA fixpoint of agFP_ctl in rounds,
 * remembers for each item / gram the round and the parent item that produced it, runs the real TM for T steps to get the
 * real items/grams, and prints the derivation chain of the earliest non-real right gram (and earliest non-real items).
 * usage: agFP_leak n T k DLfile DRfile  (k = how many leaks to print; DFA files as for agFP_ctl @file) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static const char *TM = "1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
static int W[6][2], D[6][2], NQ[6][2];
#define TAPE (1<<24)
static uint8_t tape[TAPE];
static int n; static uint64_t M;
static int KL,KR,dL[8192][2],dR[8192][2];
#define LIDX(q,fl,l,h,r,fr) ((((((uint64_t)(q)*KL+(fl))*M+(l))*2+(h))*M+(r))*KR+(fr))
#define GIDX(f,g) ((uint64_t)(f)*M+(g))
static int pdfa(const char*s,int d[8192][2]){ FILE*f=fopen(s,"r"); int K; if(!f||fscanf(f,"%d",&K)!=1){exit(1);} for(int i=0;i<K;i++)for(int c=0;c<2;c++) if(fscanf(f,"%d",&d[i][c])!=1) exit(1); fclose(f); return K; }
static int64_t *parL, *parGL, *parGR; static int *rdL,*rdGL,*rdGR; static uint8_t *realL,*realGL,*realGR;
static void pr(uint64_t id){uint64_t t=id; int fr=t%KR; t/=KR; uint64_t r=t%M; t/=M; int h=t%2; t/=2; uint64_t l=t%M; t/=M; int fl=t%KL; t/=KL; int q=(int)t;
 printf("%c s%d ",'A'+q,fl); for(int i=0;i<n;i++)printf("%d",(int)((l>>i)&1)); printf(" [%d] ",h); for(int i=0;i<n;i++)printf("%d",(int)((r>>i)&1)); printf(" s%d",fr);}
static void chain(int64_t id){ while(id>=0){ printf("   depth %d %s ",rdL[id],realL[id]?"real    ":"NONREAL "); pr(id); printf("\n"); if(realL[id])break; id=parL[id]; } }
int main(int argc,char**argv){
  n=atoi(argv[1]); M=1ull<<n; long long T=atoll(argv[2]); int K=atoi(argv[3]); KL=pdfa(argv[4],dL); KR=pdfa(argv[5],dR);
  for(int q=0;q<6;q++)for(int s=0;s<2;s++){const char*p=TM+q*7+s*3;
    if(p[0]=='-'){NQ[q][s]=-1;}else{W[q][s]=p[0]-'0';D[q][s]=(p[1]=='R')?1:-1;NQ[q][s]=p[2]-'A';}}
  uint64_t NL=6ull*KL*M*2*M*KR, NG=(uint64_t)(KL>KR?KL:KR)*M;
  parL=malloc(NL*8); rdL=malloc(NL*4); parGL=malloc(NG*8); parGR=malloc(NG*8); rdGL=malloc(NG*4); rdGR=malloc(NG*4);
  realL=calloc(NL,1); realGL=calloc(NG,1); realGR=calloc(NG,1);
  for(uint64_t i=0;i<NL;i++){rdL[i]=-1;} for(uint64_t i=0;i<NG;i++){rdGL[i]=rdGR[i]=-1;}
  { long x=TAPE/2, lo=x-40, hi=x+40; int q=0;
    for(long long t=0;t<=T;t++){ uint64_t l=0,r=0; for(int i=0;i<n;i++){ l|=(uint64_t)tape[x-n+i]<<i; r|=(uint64_t)tape[x+1+i]<<i; }
      int fl=0,fr=0; for(long j=lo;j<x-n;j++) fl=dL[fl][tape[j]]; for(long j=hi;j>x+n;j--) fr=dR[fr][tape[j]];
      realL[LIDX(q,fl,l,tape[x],r,fr)]=1; realGL[GIDX(fl,l)]=1; realGR[GIDX(fr,r)]=1;
      int h=tape[x]; if(NQ[q][h]<0)break; tape[x]=W[q][h]; x+=D[q][h]; q=NQ[q][h];
      if(x-n-2<lo) lo=x-n-2; if(x+n+2>hi) hi=x+n+2; } }
  { uint64_t a=0,b=0,c=0; for(uint64_t i=0;i<NL;i++)a+=realL[i]; for(uint64_t i=0;i<NG;i++){b+=realGL[i];c+=realGR[i];}
    printf("real: LOC=%llu GL=%llu GR=%llu\n",(unsigned long long)a,(unsigned long long)b,(unsigned long long)c); fflush(stdout); if(K==0) return 0; }
  /* FIFO worklist; rd = depth of first derivation, par = the item that derived it */
  uint64_t *QU=malloc(sizeof(uint64_t)*(1<<20)); size_t qh=0,qt=0,qcap=1<<20; int round=0;
  #define PUSH(id) do{ if(qt==qcap){ qcap*=2; QU=realloc(QU,qcap*8);} QU[qt++]=(id);}while(0)
  #define ADDL(ni,par) do{ uint64_t _n=(ni); if(rdL[_n]<0){ rdL[_n]=rdL[par]+1; parL[_n]=(par); if(rdL[_n]>round)round=rdL[_n]; PUSH(_n);} }while(0)
  rdL[LIDX(0,0,0,0,0,0)]=0; parL[LIDX(0,0,0,0,0,0)]=-1; rdGL[0]=rdGR[0]=0; parGL[0]=parGR[0]=-1; PUSH(LIDX(0,0,0,0,0,0));
  uint64_t mask=M-1;
  while(qh<qt){ uint64_t id=QU[qh++];
      uint64_t t=id; int fr=t%KR; t/=KR; uint64_t r=t%M; t/=M; int h=t%2; t/=2; uint64_t l=t%M; t/=M; int fl=t%KL; t/=KL; int q=(int)t;
      if(NQ[q][h]<0) continue; int w=W[q][h], d=D[q][h], q2=NQ[q][h];
      if(d>0){ int fl2=dL[fl][l&1]; uint64_t l2=(l>>1)|((uint64_t)w<<(n-1));
        if(rdGL[GIDX(fl2,l2)]<0){ rdGL[GIDX(fl2,l2)]=rdL[id]+1; parGL[GIDX(fl2,l2)]=id;
          int sl=dL[fl2][l2&1];   /* re-queue consumers: left-move items whose next left gram is this one */
          for(int qq=0;qq<6;qq++)for(int hh=0;hh<2;hh++){ if(NQ[qq][hh]<0||D[qq][hh]>0) continue;
            for(int bb=0;bb<2;bb++){ uint64_t ll=(l2>>1)|((uint64_t)bb<<(n-1));
              for(uint64_t rr=0;rr<M;rr++)for(int sr=0;sr<KR;sr++){ uint64_t ci=LIDX(qq,sl,ll,hh,rr,sr); if(rdL[ci]>=0) PUSH(ci);} } } }
        for(int c=0;c<2;c++)for(int f2=0;f2<KR;f2++){ uint64_t g=(r>>1)|((uint64_t)c<<(n-1));
          if(rdGR[GIDX(f2,g)]<0||dR[f2][c]!=fr) continue;
          ADDL(LIDX(q2,fl2,l2,r&1,g,f2),id); }
      } else { int fr2=dR[fr][(r>>(n-1))&1]; uint64_t r2=(uint64_t)w|((r<<1)&mask);
        if(rdGR[GIDX(fr2,r2)]<0){ rdGR[GIDX(fr2,r2)]=rdL[id]+1; parGR[GIDX(fr2,r2)]=id;
          int sr=dR[fr2][(r2>>(n-1))&1];
          for(int qq=0;qq<6;qq++)for(int hh=0;hh<2;hh++){ if(NQ[qq][hh]<0||D[qq][hh]<0) continue;
            for(int sl=0;sl<KL;sl++)for(uint64_t ll=0;ll<M;ll++)for(int r0=0;r0<2;r0++){ uint64_t rr=((r2<<1)&mask)|(uint64_t)r0;
              uint64_t ci=LIDX(qq,sl,ll,hh,rr,sr); if(rdL[ci]>=0) PUSH(ci);} } }
        for(int c=0;c<2;c++)for(int f2=0;f2<KL;f2++){ uint64_t g=(uint64_t)c|((l<<1)&mask);
          if(rdGL[GIDX(f2,g)]<0||dL[f2][c]!=fl) continue;
          ADDL(LIDX(q2,f2,g,(l>>(n-1))&1,r2,fr2),id); } } }
  /* earliest non-real items */
  int shown=0;
  for(int rd=0; rd<=round && shown<K; rd++) for(uint64_t id=0; id<NL && shown<K; id++) if(rdL[id]==rd && !realL[id]){
    shown++; printf("LEAK item (round %d): ",rd); pr(id); printf("\n parent: "); pr(parL[id]); printf(" real=%d\n",realL[parL[id]]); }
  shown=0;
  for(int rd=0; rd<=round && shown<K; rd++) for(uint64_t g=0; g<NG && shown<K; g++) if(rdGR[g]==rd && !realGR[g]){
    shown++; printf("LEAK right gram (round %d): f%d ",rd,(int)(g/M)); for(int i=0;i<n;i++)printf("%d",(int)((g%M>>i)&1)); printf("\n"); chain(parGR[g]); }
  return 0; }
