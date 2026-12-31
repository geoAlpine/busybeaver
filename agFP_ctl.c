/* agFP_ctl.c -- agent FP, 2026-12-31.
 * Least fixpoint of a "window + gram + DFA" abstraction of F08 (generalises agFP_cps.c; flag = 2-state DFA "0111").
 *
 * Abstract item (q, sL, l[0..n-1], h, r[0..n-1], sR):
 *   l[i] = c(x-n+i), h = c(x), r[i] = c(x+1+i);
 *   sL = state of DFA DL after reading all cells < x-n from the far left towards the head (start s=0 on the blank);
 *   sR = state of DFA DR after reading all cells > x+n from the far right towards the head (start s=0).
 *   Both DFAs must have delta(0,0)=0 so that the infinite blank leaves them in state 0.
 * Grams: GL = {(s,g)}: g = c(i..i+n-1), i+n-1 <= x-1, s = DL state after cells < i.
 *        GR = {(s,g)}: g = c(i..i+n-1), i >= x+1,     s = DR state after cells > i+n-1.
 * Invariant I(config): its item is in LOC, all its left grams in GL, all its right grams in GR.
 * One-step rules (sound by construction; re-checked by agFP_check.c):
 *   right move (write w):  sL' = dL(sL,l[0]); l' = l[1..n-1]w; add (sL',l') to GL;
 *                          h' = r[0]; for each (s',g) in GR with g[0..n-2] = r[1..n-1] and dR(s',g[n-1]) = sR:
 *                          add item (q', sL', l', h', g, s').
 *   left move (write w):   sR' = dR(sR,r[n-1]); r' = w r[0..n-2]; add (sR',r') to GR;
 *                          h' = l[n-1]; for each (s',g) in GL with g[1..n-1] = l[0..n-2] and dL(s',g[0]) = sL:
 *                          add item (q', s', g, h', r', sR').
 * usage: agFP_ctl n DL DR outfile [query...]
 *   DFA = "@file" (K, then d(i,0) d(i,1) for i<K) or "K:t" with t = d(0,0)d(0,1)d(1,0)d(1,1)... digits, e.g. flag = "2:0111";  "1:00" = no information.
 *   query "Q:left:h:right" as in agFP_cps (left = suffix of l, right = prefix of r, both length <= n), '-' = empty.
 * Output file: n, KL, KR, dL[KL][2], dR[KR][2], then the bitsets LOC, GL, GR.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static const char *TM = "1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
static int W[6][2], D[6][2], NQ[6][2];
static int n, KL, KR, dL[8192][2], dR[8192][2]; static uint64_t M;
static uint8_t *LOC, *GL, *GR;
#define LIDX(q,sl,l,h,r,sr) ((((((uint64_t)(q)*KL+(sl))*M+(l))*2+(h))*M+(r))*KR+(sr))
#define GLIDX(s,g) ((uint64_t)(s)*M+(g))
#define GRIDX(s,g) ((uint64_t)(s)*M+(g))
static int getb(uint8_t*a,uint64_t i){return (a[i>>3]>>(i&7))&1;}
static int setb(uint8_t*a,uint64_t i){if(getb(a,i))return 0;a[i>>3]|=1<<(i&7);return 1;}
static int pdfa(const char*s,int d[8192][2]){ if(s[0]=='@'){ FILE*f=fopen(s+1,"r"); int K; if(!f||fscanf(f,"%d",&K)!=1||K<1||K>8192){fprintf(stderr,"bad dfa file\n");exit(1);}
    for(int i=0;i<K;i++)for(int c=0;c<2;c++){ if(fscanf(f,"%d",&d[i][c])!=1||d[i][c]<0||d[i][c]>=K){fprintf(stderr,"bad dfa file\n");exit(1);} }
    fclose(f); if(d[0][0]!=0){fprintf(stderr,"dfa needs d(0,0)=0\n");exit(1);} return K; }
  int K=atoi(s);const char*t=strchr(s,':');
  if(!t||K<1||K>16||(int)strlen(t+1)!=2*K){fprintf(stderr,"bad dfa %s\n",s);exit(1);}
  for(int i=0;i<K;i++)for(int c=0;c<2;c++){char ch=t[1+2*i+c];d[i][c]=(ch>='a')?ch-'a'+10:ch-'0';if(d[i][c]>=K){fprintf(stderr,"bad dfa\n");exit(1);}}
  if(d[0][0]!=0){fprintf(stderr,"dfa needs d(0,0)=0\n");exit(1);} return K;}

static uint64_t countq(int q,const char*Ls,int hh,const char*Rs){ int nl=strlen(Ls), nr=strlen(Rs); uint64_t hits=0;
    for(int sl=0;sl<KL;sl++)for(uint64_t l=0;l<M;l++){
      int ok=1; for(int i=0;i<nl;i++) if((int)((l>>(n-nl+i))&1)!=Ls[i]-'0'){ok=0;break;} if(!ok)continue;
      for(uint64_t r=0;r<M;r++){
        int ok2=1; for(int i=0;i<nr;i++) if((int)((r>>i)&1)!=Rs[i]-'0'){ok2=0;break;} if(!ok2)continue;
        for(int sr=0;sr<KR;sr++) hits+=getb(LOC,LIDX(q,sl,l,hh,r,sr));
      }} return hits; }
/* worklist fixpoint: same rules as described at the top; an item is (re)processed whenever it is new or a gram it can use is new */
static uint64_t *QU; static size_t qn, qcap;
static void push(uint64_t id){ if(qn==qcap){ qcap=qcap?2*qcap:1<<20; QU=realloc(QU,qcap*8); if(!QU){fprintf(stderr,"mem\n");exit(1);} } QU[qn++]=id; }
static void addL(uint64_t id){ if(setb(LOC,id)) push(id); }
static void addGR(int s2,uint64_t g){ if(!setb(GR,GRIDX(s2,g))) return;
  uint64_t mask=M-1; int sr=dR[s2][(g>>(n-1))&1];
  for(int q=0;q<6;q++)for(int h=0;h<2;h++){ if(NQ[q][h]<0||D[q][h]<0) continue;
    for(int sl=0;sl<KL;sl++)for(uint64_t l=0;l<M;l++)for(int r0=0;r0<2;r0++){ uint64_t r=((g<<1)&mask)|(uint64_t)r0;
      uint64_t id=LIDX(q,sl,l,h,r,sr); if(getb(LOC,id)) push(id); } } }
static void addGL(int s2,uint64_t g){ if(!setb(GL,GLIDX(s2,g))) return;
  int sl=dL[s2][g&1];
  for(int q=0;q<6;q++)for(int h=0;h<2;h++){ if(NQ[q][h]<0||D[q][h]>0) continue;
    for(int b=0;b<2;b++){ uint64_t l=(g>>1)|((uint64_t)b<<(n-1));
      for(uint64_t r=0;r<M;r++)for(int sr=0;sr<KR;sr++){ uint64_t id=LIDX(q,sl,l,h,r,sr); if(getb(LOC,id)) push(id); } } } }
static void fix(uint64_t*cntp,int*haltp){
  uint64_t NL=6ull*KL*M*2*M*KR, NGL=(uint64_t)KL*M, NGR=(uint64_t)KR*M;
  LOC=calloc(NL/8+1,1); GL=calloc(NGL/8+1,1); GR=calloc(NGR/8+1,1);
  if(!LOC||!GL||!GR){fprintf(stderr,"mem\n");exit(1);}
  qn=0; setb(GL,GLIDX(0,0)); setb(GR,GRIDX(0,0)); addL(LIDX(0,0,0,0,0,0));
  uint64_t mask=M-1; int haltable=0;
  while(qn){ uint64_t id=QU[--qn];
      uint64_t t=id; int sr=t%KR; t/=KR; uint64_t r=t%M; t/=M; int h=t%2; t/=2; uint64_t l=t%M; t/=M; int sl=t%KL; t/=KL; int q=(int)t;
      if(NQ[q][h]<0){ haltable=1; continue; }
      int w=W[q][h], d=D[q][h], q2=NQ[q][h];
      if(d>0){
        int sl2 = dL[sl][l&1];
        uint64_t l2 = (l>>1) | ((uint64_t)w<<(n-1));
        addGL(sl2,l2);
        int h2 = r&1;
        for(int c=0;c<2;c++){ uint64_t g=(r>>1)|((uint64_t)c<<(n-1));
          for(int s2=0;s2<KR;s2++){ if(dR[s2][c]!=sr) continue; if(!getb(GR,GRIDX(s2,g))) continue;
            addL(LIDX(q2,sl2,l2,h2,g,s2)); } }
      } else {
        int sr2 = dR[sr][(r>>(n-1))&1];
        uint64_t r2 = (uint64_t)w | ((r<<1)&mask);
        addGR(sr2,r2);
        int h2 = (l>>(n-1))&1;
        for(int c=0;c<2;c++){ uint64_t g=(uint64_t)c|((l<<1)&mask);
          for(int s2=0;s2<KL;s2++){ if(dL[s2][c]!=sl) continue; if(!getb(GL,GLIDX(s2,g))) continue;
            addL(LIDX(q2,s2,g,h2,r2,sr2)); } }
      }
  }
  uint64_t cnt=0; for(uint64_t i=0;i<NL;i++) cnt+=getb(LOC,i); *cntp=cnt; *haltp=haltable; }
int main(int argc,char**argv){
  if(argc<5){fprintf(stderr,"usage\n");return 1;}
  n=atoi(argv[1]); M=1ull<<n; KL=pdfa(argv[2],dL); KR=pdfa(argv[3],dR);
  for(int q=0;q<6;q++)for(int s=0;s<2;s++){const char*p=TM+q*7+s*3;
    if(p[0]=='-'){NQ[q][s]=-1;}else{W[q][s]=p[0]-'0';D[q][s]=(p[1]=='R')?1:-1;NQ[q][s]=p[2]-'A';}}
  if(argc>5 && !strcmp(argv[5],"ENUM")){ /* enumerate all right DFAs with KR states (argv[3] gives KR), report LOC counts and T0 */
    int K=KR; int tot=1; for(int i=0;i<2*K-1;i++) tot*=K;
    for(int code=0; code<tot; code++){ int c=code; dR[0][0]=0; dR[0][1]=c%K; c/=K;
      for(int i=1;i<K;i++){ dR[i][0]=c%K; c/=K; dR[i][1]=c%K; c/=K; }
      uint64_t cnt; int hal; fix(&cnt,&hal);
      uint64_t t0=countq(0,"11",0,"1"), t1=countq(0,"01",1,"101"), x8=countq(2,"",0,"0");
      printf("DR=%d:",K); for(int i=0;i<K;i++)printf("%d%d",dR[i][0],dR[i][1]);
      printf(" LOC=%llu T0=%llu T1=%llu X08=%llu\n",(unsigned long long)cnt,(unsigned long long)t0,(unsigned long long)t1,(unsigned long long)x8);
      fflush(stdout); free(LOC);free(GL);free(GR); }
    return 0; }
  uint64_t NL,NGL,NGR; int pass,haltable; { uint64_t cc; fix(&cc,&haltable); pass=0; NL=6ull*KL*M*2*M*KR; NGL=(uint64_t)KL*M; NGR=(uint64_t)KR*M; }
  uint64_t cnt=0; for(uint64_t i=0;i<NL;i++) cnt+=getb(LOC,i);
  uint64_t cl=0,cr=0; for(uint64_t i=0;i<NGL;i++)cl+=getb(GL,i); for(uint64_t i=0;i<NGR;i++)cr+=getb(GR,i);
  printf("n=%d DL=%s DR=%s passes=%d LOC=%llu GL=%llu GR=%llu haltable=%d\n",n,argv[2],argv[3],pass,
     (unsigned long long)cnt,(unsigned long long)cl,(unsigned long long)cr,haltable);
  if(strcmp(argv[4],"-")){ FILE*fo=fopen(argv[4],"wb"); int hd[3]={n,KL,KR}; fwrite(hd,sizeof hd,1,fo);
    fwrite(dL,sizeof(int),KL*2,fo); fwrite(dR,sizeof(int),KR*2,fo);
    fwrite(LOC,1,NL/8+1,fo); fwrite(GL,1,NGL/8+1,fo); fwrite(GR,1,NGR/8+1,fo); fclose(fo); }
  for(int a=5;a<argc;a++){
    char qs[64]; strncpy(qs,argv[a],63); qs[63]=0;
    char*Q=strtok(qs,":"),*Ls=strtok(NULL,":"),*Hs=strtok(NULL,":"),*Rs=strtok(NULL,":");
    if(!Q||!Ls||!Hs||!Rs){printf("bad query %s\n",argv[a]);continue;}
    if(Ls[0]=='-') Ls="";
    if(Rs[0]=='-') Rs="";
    int q=Q[0]-'A', hh=Hs[0]-'0'; int nl=strlen(Ls), nr=strlen(Rs);
    if(nl>n||nr>n){printf("query %s longer than n\n",argv[a]);continue;}
    uint64_t hits=0;
    for(int sl=0;sl<KL;sl++)for(uint64_t l=0;l<M;l++){
      int ok=1; for(int i=0;i<nl;i++) if((int)((l>>(n-nl+i))&1)!=Ls[i]-'0'){ok=0;break;} if(!ok)continue;
      for(uint64_t r=0;r<M;r++){
        int ok2=1; for(int i=0;i<nr;i++) if((int)((r>>i)&1)!=Rs[i]-'0'){ok2=0;break;} if(!ok2)continue;
        for(int sr=0;sr<KR;sr++) hits+=getb(LOC,LIDX(q,sl,l,hh,r,sr));
      }}
    printf("query %s : %s (%llu items)\n",argv[a],hits?"IN":"EXCLUDED",(unsigned long long)hits);
  }
  return 0;
}
