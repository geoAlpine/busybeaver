/* agFP_check.c -- agent FP, 2026-12-31. Independent checker for the fixpoint files written by agFP_ctl.
 *
 * It does NOT trust how the file was produced. It re-derives the TM table from the standard text, and checks
 *   (0) the blank start configuration (state A, all cells 0, DFA states 0) is covered: item (A,0,0^n,0,0^n,0) in LOC,
 *       (0,0^n) in GL and in GR, and dL(0,0) = dR(0,0) = 0;
 *   (1) for every item in LOC whose transition is not the halt, every successor item allowed by the gram sets is in LOC,
 *       and the gram that the step pushes is in GL (right move) or GR (left move).
 * Cells are handled as explicit arrays (no bit tricks except for the set index), so that the code can be read
 * against the hand argument in AGFP section 2.
 *
 * Why (0)+(1) prove the invariant I (by induction on TM steps): see AGFP_2026-12-31.md, section 2.
 * Then it answers pattern queries: "Q:left:h:right" (left = cells x-|left|..x-1, right = cells x+1..x+|right|).
 * EXCLUDED means: no configuration reachable from the blank tape has state Q with these cells.
 * usage: agFP_check file [query...]       or   agFP_check file MINEX k   (list minimal excluded patterns with |left|+|right| <= k)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static int n, KL, KR, dL[8192][2], dR[8192][2]; static uint64_t M;
static uint8_t *LOC, *GL, *GR;
static int Wt[6][2], Mv[6][2], Nx[6][2];   /* Nx = -1: halt */

static uint64_t enc(const int *w){ uint64_t v=0; for(int i=0;i<n;i++) v|=(uint64_t)w[i]<<i; return v; }
static void dec(uint64_t v,int *w){ for(int i=0;i<n;i++) w[i]=(v>>i)&1; }
static uint64_t item(int q,int sl,const int*l,int h,const int*r,int sr){
  return ((((((uint64_t)q*KL+sl)*M+enc(l))*2+h)*M+enc(r))*KR+sr); }
static int bit(uint8_t*a,uint64_t i){ return (a[i>>3]>>(i&7))&1; }
static int inLOC(int q,int sl,const int*l,int h,const int*r,int sr){ return bit(LOC,item(q,sl,l,h,r,sr)); }
static int inGL(int s,const int*g){ return bit(GL,(uint64_t)s*M+enc(g)); }
static int inGR(int s,const int*g){ return bit(GR,(uint64_t)s*M+enc(g)); }

int main(int argc,char**argv){
  const char *TM="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
  for(int q=0;q<6;q++)for(int s=0;s<2;s++){ const char*p=TM+7*q+3*s;
    if(p[0]=='-'){Nx[q][s]=-1;continue;} Wt[q][s]=p[0]-'0'; Mv[q][s]=(p[1]=='R')?+1:-1; Nx[q][s]=p[2]-'A'; }
  FILE*f=fopen(argv[1],"rb"); if(!f){perror("open");return 1;}
  int hd[3]; if(fread(hd,sizeof hd,1,f)!=1) return 1; n=hd[0]; KL=hd[1]; KR=hd[2]; M=1ull<<n;
  if(hd[1]<1||hd[1]>8192||hd[2]<1||hd[2]>8192) return 1;
  if(fread(dL,sizeof(int),KL*2,f)!=(size_t)KL*2) return 1;
  if(fread(dR,sizeof(int),KR*2,f)!=(size_t)KR*2) return 1;
  if(KL<1||KL>8192||KR<1||KR>8192) return 1;
  for(int i=0;i<KL;i++)for(int x=0;x<2;x++) if(dL[i][x]<0||dL[i][x]>=KL) return 1;
  for(int i=0;i<KR;i++)for(int x=0;x<2;x++) if(dR[i][x]<0||dR[i][x]>=KR) return 1;
  uint64_t NL=6ull*KL*M*2*M*KR, NGL=(uint64_t)KL*M, NGR=(uint64_t)KR*M;
  LOC=malloc(NL/8+1); GL=malloc(NGL/8+1); GR=malloc(NGR/8+1);
  if(fread(LOC,1,NL/8+1,f)!=NL/8+1||fread(GL,1,NGL/8+1,f)!=NGL/8+1||fread(GR,1,NGR/8+1,f)!=NGR/8+1){fprintf(stderr,"short file\n");return 1;}
  fclose(f);
  int zero[64]={0};
  int ok = dL[0][0]==0 && dR[0][0]==0 && inLOC(0,0,zero,0,zero,0) && inGL(0,zero) && inGR(0,zero);
  printf("start covered: %s\n", ok?"yes":"NO");
  uint64_t items=0, fails=0, haltitems=0;
  int l[64],r[64],l2[64],r2[64],g[64];
  for(uint64_t id=0; id<NL; id++){
    if(!LOC[id>>3]){ id|=7; continue; }
    if(!bit(LOC,id)) continue;
    items++;
    uint64_t t=id; int sr=t%KR; t/=KR; dec(t%M,r); t/=M; int h=t%2; t/=2; dec(t%M,l); t/=M; int sl=t%KL; t/=KL; int q=(int)t;
    if(Nx[q][h]<0){ haltitems++; continue; }
    int w=Wt[q][h], q2=Nx[q][h];
    if(Mv[q][h]>0){
      /* new head x+1. new left window = cells x+1-n..x = l[1..n-1], w ; DL has now also read l[0] */
      for(int i=0;i<n-1;i++) l2[i]=l[i+1]; l2[n-1]=w;
      int sl2=dL[sl][l[0]];
      if(!inGL(sl2,l2)){ fails++; if(fails<10) printf("FAIL GL push at item %llu\n",(unsigned long long)id); }
      int h2=r[0];
      /* new right window = cells x+2..x+n+1 = r[1..n-1], c ; it is the right gram starting at x+2, with DR state s2
         after cells > x+n+1; consistency: dR(s2,c) must be sr (the state after cells > x+n). */
      for(int c=0;c<2;c++) for(int s2=0;s2<KR;s2++){
        for(int i=0;i<n-1;i++) g[i]=r[i+1]; g[n-1]=c;
        if(dR[s2][c]!=sr || !inGR(s2,g)) continue;
        if(!inLOC(q2,sl2,l2,h2,g,s2)){ fails++; if(fails<10) printf("FAIL right move at item %llu\n",(unsigned long long)id); }
      }
    } else {
      r2[0]=w; for(int i=1;i<n;i++) r2[i]=r[i-1];
      int sr2=dR[sr][r[n-1]];
      if(!inGR(sr2,r2)){ fails++; if(fails<10) printf("FAIL GR push at item %llu\n",(unsigned long long)id); }
      int h2=l[n-1];
      for(int c=0;c<2;c++) for(int s2=0;s2<KL;s2++){
        g[0]=c; for(int i=1;i<n;i++) g[i]=l[i-1];
        if(dL[s2][c]!=sl || !inGL(s2,g)) continue;
        if(!inLOC(q2,s2,g,h2,r2,sr2)){ fails++; if(fails<10) printf("FAIL left move at item %llu\n",(unsigned long long)id); }
      }
    }
  }
  printf("n=%d KL=%d KR=%d items=%llu halt-items=%llu closure-failures=%llu => %s\n",n,KL,KR,
     (unsigned long long)items,(unsigned long long)haltitems,(unsigned long long)fails,(ok&&!fails)?"CLOSED":"NOT CLOSED");
  if(getenv("AGFP_OBSERVED")){ printf("AGFP_OBSERVED set: the queries below are about this set only (NOT a proof unless CLOSED above)\n"); }
  else if(!ok||fails) return 2;
  /* queries */
  if(argc>3 && !strcmp(argv[2],"MINEX")){
    int k=atoi(argv[3]); if(k>n) k=n;
    /* exists[q][a][L][h][b][R]: some item with state q, last a left cells = L, head h, first b right cells = R */
    for(int tot=0; tot<=k; tot++) for(int a=0;a<=tot;a++){ int b=tot-a; if(a>n||b>n) continue;
      for(int q=0;q<6;q++) for(int h=0;h<2;h++) for(int L=0;L<(1<<a);L++) for(int R=0;R<(1<<b);R++){
        /* minimal: excluded, but both one-shorter patterns (drop the outermost left or right cell) are present */
        int ex[3]; for(int v=0; v<3; v++){ int aa=a-(v==1), bb=b-(v==2); if(aa<0||bb<0){ex[v]=-1;continue;}
          int LL=(v==1)? (L>>1) : L; /* L: bit i = cell x-a+i ; dropping the outermost = cell x-a = bit 0 */
          int RR=(v==2)? (R & ((1<<bb)-1)) : R; /* R: bit i = cell x+1+i ; dropping cell x+b = bit b-1 */
          uint64_t hits=0;
          for(int sl=0;sl<KL && !hits;sl++) for(uint64_t lw=0;lw<M && !hits;lw++){
            if(aa && ((lw>>(n-aa)) & ((1u<<aa)-1)) != (uint64_t)LL) continue;
            for(uint64_t rw=0;rw<M && !hits;rw++){
              if(bb && (rw & ((1u<<bb)-1)) != (uint64_t)RR) continue;
              for(int sr=0;sr<KR;sr++) if(bit(LOC,((((((uint64_t)q*KL+sl)*M+lw)*2+h)*M+rw)*KR+sr))){hits=1;break;} } }
          ex[v]=hits?0:1; }
        if(ex[0]==1 && ex[1]!=1 && ex[2]!=1){
          printf("MINEX %c ",'A'+q); for(int i=0;i<a;i++) putchar('0'+((L>>i)&1)); printf(" [%d] ",h);
          for(int i=0;i<b;i++) putchar('0'+((R>>i)&1)); putchar('\n'); }
      } }
    return 0; }
  for(int a=2;a<argc;a++){
    char qs[80]; strncpy(qs,argv[a],79); qs[79]=0;
    char*Q=strtok(qs,":"),*Ls=strtok(NULL,":"),*Hs=strtok(NULL,":"),*Rs=strtok(NULL,":");
    if(!Q||!Ls||!Hs||!Rs){ printf("bad query\n"); continue; }
    if(Ls[0]=='-') Ls="";
    if(Rs[0]=='-') Rs="";
    int q=Q[0]-'A', hh=Hs[0]-'0', nl=strlen(Ls), nr=strlen(Rs);
    if(nl>n||nr>n){ printf("query %s longer than n\n",argv[a]); continue; }
    uint64_t hits=0;
    for(int sl=0;sl<KL;sl++) for(uint64_t lw=0;lw<M;lw++){ dec(lw,l);
      int m=1; for(int i=0;i<nl;i++) if(l[n-nl+i]!=Ls[i]-'0'){m=0;break;} if(!m) continue;
      for(uint64_t rw=0;rw<M;rw++){ dec(rw,r);
        int m2=1; for(int i=0;i<nr;i++) if(r[i]!=Rs[i]-'0'){m2=0;break;} if(!m2) continue;
        for(int sr=0;sr<KR;sr++) hits+=inLOC(q,sl,l,hh,r,sr); } }
    printf("query %s : %s (%llu items)\n",argv[a],hits?"IN":"EXCLUDED",(unsigned long long)hits);
  }
  return 0;
}
