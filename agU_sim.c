/* agU_sim.c -- reviewer U (2026-12-19): independent checks of agent R's [PROVEN?] items for
   candidate 4  1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---  (written from scratch; no agR_/agI_ code).

   Big numbers are little-endian bit arrays (unsigned char per bit).

   ./_build/agU_sim ep  NRAND SEED JMAX JTOTMAX   random (j,U) overflows: real machine to the next overflow vs the map
   ./_build/agU_sim epu J b0 b1 ...               one overflow, U given as bit list (positions of 1s)
   ./_build/agU_sim run J g0 g1 ... -- MAXSTEPS   all-odd (or any) digit list at overflow, run the machine to halt/budget
   ./_build/agU_sim pred GMAX LMAX JEXTRA         enumerate all-odd chains: R's reading rule vs our reading of resolveA1
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* machine: states A..F = 0..5 */
static const int WR[6][2]={{1,0},{1,1},{1,1},{1,0},{1,0},{1,-1}};
static const int MV[6][2]={{1,1},{1,-1},{-1,1},{-1,-1},{1,1},{1,0}};
static const int NX[6][2]={{1,5},{2,1},{3,4},{1,3},{5,2},{0,-1}};

#define TL (1<<24)
static unsigned char *tp; static long hp; static int st; static long lo,hi; /* visited range */

static void tape_overflow(long j, const long *dg, int nd){
  /* $ 11 (01)^j [B0] 1^3 0^(5d0+3) 1 0^(5d1+4) 1 ... $ */
  memset(tp,0,TL); long p=TL/4; lo=p;
  tp[p++]=1; tp[p++]=1; for(long i=0;i<j;i++){ tp[p++]=0; tp[p++]=1; }
  hp=p; st=1; tp[p++]=0; tp[p++]=1; tp[p++]=1; tp[p++]=1;
  for(int i=0;i<nd;i++){ long z= i==0? 5*dg[i]+3 : 5*dg[i]+4; p+=z; tp[p++]=1; }
  hi=p;
}

/* parse an overflow S-form at the current [B0]; returns 1 and fills j, digits */
static int parse_overflow(long *j, long *dg, int *nd){
  if(st!=1 || tp[hp]!=0) return 0;
  long a=lo; while(a<hp && !tp[a]) a++;           /* first nonblank on the left */
  if(a>=hp) return 0;
  long L=hp-a; if(L<2 || (L&1)) return 0;
  if(!(tp[a]==1&&tp[a+1]==1)) return 0;
  for(long q=a+2;q<hp;q+=2) if(!(tp[q]==0&&tp[q+1]==1)) return 0;
  if(!(tp[hp+1]&&tp[hp+2]&&tp[hp+3])) return 0;
  if(tp[hp+4]) return 0;
  *j=(L-2)/2;
  long last=hi; while(last>hp && !tp[last]) last--;
  long q=hp+4; int n=0;
  while(q<=last){ long z=0; while(!tp[q]){ z++; q++; } q++;
    long off= n==0? 3:4; if(z<off || (z-off)%5) return -1; dg[n++]=(z-off)/5; if(n>=4000) return -1; }
  *nd=n; return 1;
}

/* run; returns: 1 = next overflow parsed, 2 = halted, 0 = budget. *steps updated */
static int run_to(long long maxst, long long *steps, int want_ovf, long *j, long *dg, int *nd, long long *firstleft){
  long long t=*steps; int left_ev=0; long oldlo=lo;
  while(t<maxst){
    int x=tp[hp]; int w=WR[st][x];
    if(w<0){ *steps=t; return 2; }
    tp[hp]=w; hp+=MV[st][x]; st=NX[st][x]; t++;
    if(hp<lo){ lo=hp; if(!left_ev){ left_ev=1; if(firstleft && *firstleft<0) *firstleft=t; } }
    if(hp>hi) hi=hp;
    if(hp<16 || hp>TL-16){ fprintf(stderr,"tape bound\n"); *steps=t; return -1; }
    if(want_ovf && left_ev && st==1 && tp[hp]==0){ int r=parse_overflow(j,dg,nd); if(r==1){ *steps=t; return 1; } }
  }
  (void)oldlo; *steps=t; return 0;
}

/* ---- the map of agent R, written again here: (U,j) -> (U',j') ---- */
typedef struct { unsigned char *b; long n; } BN; /* n = allocated bits */
static BN bn(long n){ BN x; x.n=n; x.b=calloc(n,1); return x; }
static long blen(BN x){ long k=x.n; while(k>0&&!x.b[k-1]) k--; return k; }

/* returns 0 if chain all odd (x2), 1 otherwise; out: U',j', also Q, sh, chain */
static int epmap(long j, BN U, BN *Up, long *jp, long *chain_len, long *c_top){
  long t[100000]; long nt=0; for(long k=0;k<U.n;k++) if(U.b[k]) t[nt++]=k;
  if(nt==0) return -1;
  long N=j+64; for(long i=0;i<nt;i++){ long g= i? t[i]-t[i-1]-1 : t[0]; N+= (5*g)/2+3; }
  BN Q=bn(N+8); long sh=0, L=-1; long csum=0;
  for(long i=0;i<nt;i++){
    long g= i? t[i]-t[i-1]-1 : t[0]; long n= (g&1)? (5*g+1)/2 : 5*g/2;
    /* Q += 2^g */ { long k=g; while(Q.b[k]){ Q.b[k]=0; k++; } Q.b[k]=1; }
    /* Q = Q*2^(n+2) - 2^n */
    memmove(Q.b+n+2,Q.b,N-n-2); memset(Q.b,0,n+2);
    { long k=n; while(!Q.b[k]){ Q.b[k]=1; k++; } Q.b[k]=0; }
    sh+=n+2; csum+=n+g+3;
    if(!(g&1)){ L=i; break; }
  }
  if(L<0) return 0;
  long J=j+sh;
  if(blen(Q) > J-1){ fprintf(stderr,"Q >= 2^(J-1): j=%ld\n",j); exit(3); }
  /* U' = (U >> (t_L+1)) + 2^J - Q */
  BN R=bn(J+8); long s=t[L]+1;
  for(long k=s;k<U.n;k++) if(k-s<J+8) R.b[k-s]=U.b[k];
  /* add 2^J - Q : add 2^J then subtract Q */
  { long k=J; while(R.b[k]){ R.b[k]=0; k++; } R.b[k]=1; }
  { int br=0; for(long k=0;k<J+8;k++){ int v=R.b[k]-(k<N?Q.b[k]:0)-br; br=v<0; R.b[k]=v&1; } if(br){ fprintf(stderr,"neg\n"); exit(3);} }
  *Up=R; *jp=J+1; *chain_len=L+1; *c_top=csum; free(Q.b); return 1;
}

static void digits_of(BN U, long *dg, int *nd){ long prev=-1; int n=0; for(long k=0;k<U.n;k++) if(U.b[k]){ dg[n++]=k-prev-1; prev=k; } *nd=n; }

static unsigned long long rs=88172645463325252ULL; static unsigned long long rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return rs; }

static long dgA[5000], dgB[5000];

static int one_ep(long j, BN U, int verbose, long long budget){
  BN Up; long jp, cl, ct; int r=epmap(j,U,&Up,&jp,&cl,&ct);
  if(r!=1) return 9;
  int nd; digits_of(U,dgA,&nd);
  tape_overflow(j,dgA,nd);
  long long steps=0; long jj; int nd2; long long fl=-1;
  int rr=run_to(budget,&steps,1,&jj,dgB,&nd2,&fl);
  if(rr!=1){ if(verbose) printf("j=%ld: machine result %d at %lld\n",j,rr,steps); return rr==0? 7 : 8; }
  int ndp; static long dgP[5000]; digits_of(Up,dgP,&ndp);
  int ok = (jj==jp && nd2==ndp); for(int i=0;ok&&i<nd2;i++) if(dgB[i]!=dgP[i]) ok=0;
  if(verbose||!ok){ printf("%s j=%ld U digits:",ok?"OK":"MISMATCH",j); for(int i=0;i<nd;i++) printf(" %ld",dgA[i]);
    printf(" | chain %ld | map j'=%ld digits:",cl,jp); for(int i=0;i<ndp;i++) printf(" %ld",dgP[i]);
    printf(" | machine j'=%ld digits:",jj); for(int i=0;i<nd2;i++) printf(" %ld",dgB[i]); printf(" | steps %lld\n",steps); }
  free(Up.b); return ok?0:1;
}

/* ---- item 4: outcome of resolveC1R0 (DeepMind b4d84c3, read as data) after an all-odd U_end, ---- */
/* computed by our own reading: z = bits of M >> (nu+1), M = 2^Jp - Q', window = Jp-nu-1 bits.     */
enum { O_C=0, O_C1=1, O_HALT=2, O_CYC=3, O_BAD=4 };
static const char *ON[]={"C","C1","HALT","A0[R1]-cycler","?"};
static int read_z(const unsigned char *z, long nz){ /* resolveA1 on z (list from index 0), trimmed */
  long e=nz; while(e>0&&!z[e-1]) e--;
  long i=0;
  for(;;){
    if(i>=e) return O_CYC;                         /* trimB z = [] -> A0 [(R1,0)] */
    if(z[i]) return O_HALT;                         /* true :: _ -> A0 with R2 -> stepMacro none */
    if(i+1<e && z[i+1]){ i+=2; continue; }          /* false true */
    if(i+2<e && !z[i+1] && z[i+2]) return O_C;      /* false false true */
    if(i+3<e && !z[i+1] && !z[i+2] && z[i+3]){      /* 0001 then run of trues, then drop one false */
      long q=i+4, r=0; while(q<e && z[q]){ r++; q++; } long r0=r+1;
      if(r0%2) return O_C1;
      i = (q<e)? q+1 : e; continue; }
    if(i+3<e && !z[i+1] && !z[i+2] && !z[i+3]){ i+=4; continue; }
    return O_CYC;                                   /* fallthrough `_` -> A0 [(R1,0)] (z shorter than the pattern) */
  }
}
/* R's rule as written in AGR section 5 (W read from the bottom, zero beyond its top) */
static int r_rule(const unsigned char *W, long nW){
  long i=0;
  for(int guard=0;guard<1000000;guard++){
    int b0=i<nW?W[i]:0,b1=i+1<nW?W[i+1]:0,b2=i+2<nW?W[i+2]:0,b3=i+3<nW?W[i+3]:0;
    if(!b0) return O_HALT;
    if(!b1){ i+=2; continue; }
    if(!b2) return O_C;
    if(b3){ i+=4; continue; }
    long q=i+3, r=0; while(q<nW && !W[q]){ r++; q++; } if(q>=nW) return O_HALT;
    if(r%2==0){ i=q+1; continue; } return O_C1;
  }
  return O_BAD;
}
/* R's rule as WRITTEN in the text of AGR section 5 item 3: `1110 0^r 1` -> r even: read on, r odd: C1 */
static int r_text(const unsigned char *W, long nW){
  long i=0;
  for(int guard=0;guard<1000000;guard++){
    int b0=i<nW?W[i]:0,b1=i+1<nW?W[i+1]:0,b2=i+2<nW?W[i+2]:0,b3=i+3<nW?W[i+3]:0;
    if(!b0) return O_HALT;
    if(!b1){ i+=2; continue; }
    if(!b2) return O_C;
    if(b3){ i+=4; continue; }
    long q=i+4, r=0; while(q<nW && !W[q]){ r++; q++; } if(q>=nW) return O_HALT;
    if(r%2==0){ i=q+1; continue; } return O_C1;
  }
  return O_BAD;
}
static int g_text;
/* outcome for chain g[0..L] (all odd) at overflow length j; fills Jprev,nu */
static int outcome(long j, const long *g, int ng, int *rr, long *Jp_out, long *nu_out, long *wlen_out){
  long N=j+16; for(int i=0;i<ng;i++) N+=(5*g[i])/2+3;
  unsigned char *Q=calloc(N+8,1); long sh=0; long nu=0, Jp=0; int res=O_BAD;
  for(int i=0;i<ng;i++){
    long gg=g[i], n=(5*gg+1)/2;
    { long k=gg; while(Q[k]){ Q[k]=0; k++; } Q[k]=1; }
    if(i==ng-1){
      Jp=j+sh; nu=0; while(!Q[nu]) nu++;
      if(gg%4==1) { res=O_C; *rr=O_C; g_text=O_C; }
      else if(nu%2==0){ res=O_C1; *rr=O_C1; g_text=O_C1; }
      else {
        /* M = 2^Jp - Q' ; z = M >> (nu+1), window Jp-nu-1 */
        long wl=Jp-nu-1; if(wl<0) wl=0;
        unsigned char *M=calloc(Jp+8,1); int br=0; for(long k=0;k<Jp;k++){ int v=0-Q[k]-br; br=v<0; M[k]=v&1; }
        res=read_z(M+nu+1,wl);
        long nW=0; unsigned char *W=Q+nu+1; long top=N-nu-1; for(long k=0;k<top;k++) if(W[k]) nW=k+1;
        *rr=r_rule(W,nW); g_text=r_text(W,nW); *wlen_out=wl; free(M);
      }
    }
    memmove(Q+n+2,Q,N-n-2); memset(Q,0,n+2); { long k=n; while(!Q[k]){ Q[k]=1; k++; } Q[k]=0; } sh+=n+2;
  }
  *Jp_out=Jp; *nu_out=nu; free(Q); return res;
}

int main(int c, char **v){
  tp=calloc(TL,1);
  if(c>1 && !strcmp(v[1],"ep")){
    long NR=atol(v[2]); rs^=atoll(v[3])*0x9E3779B97F4A7C15ULL; long JMAX=atol(v[4]); long JT=atol(v[5]);
    long ok=0,bad=0,skip=0,other=0;
    for(long it=0;it<NR;it++){
      long j=1+rnd()%JMAX; BN U=bn(j+2);
      int mode=rnd()%4;
      for(long k=0;k<j;k++) U.b[k]= mode==0? (rnd()%2) : mode==1? (rnd()%4!=0) : mode==2? (rnd()%5==0) : (rnd()%3!=0);
      if(!blen(U)) U.b[rnd()%j]=1;
      /* cost filter: J = j+sh */
      BN Up; long jp,cl,ct; int r=epmap(j,U,&Up,&jp,&cl,&ct);
      if(r!=1 || jp>JT){ skip++; free(U.b); if(r==1) free(Up.b); continue; } free(Up.b);
      int x=one_ep(j,U,0,40000000000LL);
      if(x==0) ok++; else if(x==1) bad++; else other++;
      free(U.b);
    }
    printf("ep: OK %ld MISMATCH %ld other %ld skipped %ld\n",ok,bad,other,skip); return 0;
  }
  if(c>1 && !strcmp(v[1],"epu")){
    long j=atol(v[2]); BN U=bn(j+2); for(int i=3;i<c;i++) U.b[atol(v[i])]=1;
    int x=one_ep(j,U,1,40000000000LL); return x; }
  if(c>1 && !strcmp(v[1],"run")){
    long j=atol(v[2]); long g[512]; int ng=0; int i=3; while(i<c && strcmp(v[i],"--")) g[ng++]=atol(v[i++]); i++;
    long long MX=atoll(v[i]);
    tape_overflow(j,g,ng);
    long long steps=0; long long fl=-1; long jj; int nd; long dgs[8]; (void)dgs;
    int rr=run_to(MX,&steps,0,&jj,dgB,&nd,&fl);
    long width=hi-lo;
    printf("run j=%ld digits",j); for(int k=0;k<ng;k++) printf(" %ld",g[k]);
    printf(": %s at %lld steps; first left excursion at %lld; visited width %ld; state %c\n",
      rr==2?"HALT":rr==0?"no halt (budget)":"tape bound", steps, fl, width, "ABCDEF"[st]);
    { long a=hp-40, b=hp+12; printf("  local: "); for(long q=a;q<=b;q++){ if(q==hp) printf("[%c%d]","ABCDEF"[st],tp[q]); else printf("%d",tp[q]); }
      long ones=0; for(long q=hp-1;q>lo && tp[q];q--) ones++; long nz=0; for(long q=hp+6;q<=hi;q++) if(tp[q]) nz++;
      printf("\n  run of 1s left of head: %ld; nonzero cells beyond head+5: %ld; head-start %ld, lo-start %ld\n",ones,nz,hp-TL/4,lo-TL/4); }
    return 0; }
  if(c>1 && !strcmp(v[1],"pred")){
    long GM=atol(v[2]); int LM=atoi(v[3]); long JX=atol(v[4]);
    long g[64]; long cnt[5][5]; memset(cnt,0,sizeof cnt); long shown=0;
    /* enumerate odd digit lists of length 1..LM, each in {1,3,..,GM} */
    for(int L=1;L<=LM;L++){
      long tot=1; long nodd=(GM+1)/2; for(int i=0;i<L;i++) tot*=nodd;
      for(long code=0;code<tot;code++){
        long cc=code; long tL=-1; for(int i=0;i<L;i++){ g[i]=2*(cc%nodd)+1; cc/=nodd; tL+=g[i]+1; }
        for(long j=tL+1;j<=tL+JX;j++){
          int rr; long Jp,nu,wl=-1; int o=outcome(j,g,L,&rr,&Jp,&nu,&wl);
          cnt[o][rr]++;
          if(o!=rr && shown<40){ shown++; printf("DIFF j=%ld g=",j); for(int i=0;i<L;i++) printf("%ld ",g[i]);
            printf(" -> ours %s, R-rule %s (Jprev=%ld nu=%ld window=%ld)\n",ON[o],ON[rr],Jp,nu,wl); }
        }
      }
    }
    for(int a=0;a<4;a++) for(int b=0;b<4;b++) if(cnt[a][b]) printf("ours %-14s R %-14s : %ld\n",ON[a],ON[b],cnt[a][b]);
    return 0; }
  if(c>1 && !strcmp(v[1],"predr")){
    /* predr NR SEED LMAX GMAX: random all-odd chains, j = t_L+1 .. t_L+3 */
    long NR=atol(v[2]); rs^=atoll(v[3])*0x9E3779B97F4A7C15ULL; int LM=atoi(v[4]); long GM=atol(v[5]);
    long cnt[5][5], cntT[5][5]; memset(cnt,0,sizeof cnt); memset(cntT,0,sizeof cntT); long g[4096]; long shown=0;
    for(long it=0;it<NR;it++){
      int L=1+rnd()%LM; long tL=-1; for(int i=0;i<L;i++){ int m=rnd()%3; long gm= m==0? 3 : m==1? 11 : GM; g[i]=2*(rnd()%((gm+1)/2))+1; tL+=g[i]+1; }
      long j=tL+1+rnd()%3;
      int rr; long Jp,nu,wl=-1; int o=outcome(j,g,L,&rr,&Jp,&nu,&wl);
      cnt[o][rr]++; cntT[o][g_text]++;
      if(o!=g_text && o!=O_CYC && shown<12){ long sh=0; for(int i=0;i<L;i++) sh+=(5*g[i]+1)/2+2; shown++; printf("TEXTDIFF j=%ld J'=%ld g=",j,j+sh); for(int i=0;i<L;i++) printf("%ld ",g[i]); printf(": ours %s, R-text %s\n",ON[o],ON[g_text]); }
      if(o!=rr && !(L==1 && j==g[0]+1) && shown<20){ shown++; printf("DIFF(code) L=%d j=%ld ours %s R %s\n",L,j,ON[o],ON[rr]); }
    }
    for(int a=0;a<4;a++) for(int b=0;b<4;b++) if(cnt[a][b]) printf("ours %-14s R-code %-14s : %ld\n",ON[a],ON[b],cnt[a][b]);
    for(int a=0;a<4;a++) for(int b=0;b<4;b++) if(cntT[a][b]) printf("ours %-14s R-text %-14s : %ld\n",ON[a],ON[b],cntT[a][b]);
    return 0; }
  if(c>1 && !strcmp(v[1],"textdiff")){
    /* textdiff GMAX LMAX JEXTRA JTMAX: list small cases where R's text rule differs from ours */
    long GM=atol(v[2]); int LM=atoi(v[3]); long JX=atol(v[4]); long JT=atol(v[5]); long g[64]; long nodd=(GM+1)/2;
    for(int L=1;L<=LM;L++){ long tot=1; for(int i=0;i<L;i++) tot*=nodd;
      for(long code=0;code<tot;code++){ long cc=code; long tL=-1, sh=0; for(int i=0;i<L;i++){ g[i]=2*(cc%nodd)+1; cc/=nodd; tL+=g[i]+1; sh+=(5*g[i]+1)/2+2; }
        for(long j=tL+1;j<=tL+JX;j++){ if(j+sh>JT) continue; int rr; long Jp,nu,wl; int o=outcome(j,g,L,&rr,&Jp,&nu,&wl);
          if(o!=g_text){ printf("j=%ld J'=%ld g=",j,j+sh); for(int i=0;i<L;i++) printf("%ld ",g[i]); printf(": ours %s, R-text %s\n",ON[o],ON[g_text]); } } } }
    return 0; }
  if(c>1 && !strcmp(v[1],"sweep")){
    /* sweep GMAX LMAX JEXTRA JTMAX: all-odd chains, real machine vs predictions.
       machine is run until halt, tape bound, or (first left excursion + 4*first + 1e8) steps */
    long GM=atol(v[2]); int LM=atoi(v[3]); long JX=atol(v[4]); long JT=atol(v[5]);
    long g[64]; long nodd=(GM+1)/2; long tab[5][4]; memset(tab,0,sizeof tab);
    for(int L=1;L<=LM;L++){ long tot=1; for(int i=0;i<L;i++) tot*=nodd;
      for(long code=0;code<tot;code++){
        long cc=code; long tL=-1, sh=0; for(int i=0;i<L;i++){ g[i]=2*(cc%nodd)+1; cc/=nodd; tL+=g[i]+1; sh+=(5*g[i]+1)/2+2; }
        for(long j=tL+1;j<=tL+JX;j++){
          if(j+sh>JT) continue;
          int rr; long Jp,nu,wl=-1; int o=outcome(j,g,L,&rr,&Jp,&nu,&wl);
          tape_overflow(j,g,L);
          long long t=0, fl=-1; int res=0; long hp0=hp;
          for(;;){ int x=tp[hp]; int w=WR[st][x]; if(w<0){ res=2; break; }
            tp[hp]=w; hp+=MV[st][x]; st=NX[st][x]; t++;
            if(hp<lo){ lo=hp; if(fl<0) fl=t; } if(hp>hi) hi=hp;
            if(hp<16||hp>TL-16){ res=3; break; }
            if(fl>=0 && t>fl*5+100000000LL){ res=0; break; } }
          /* classify machine: 2 halt, 3 ran off to the right (cycler-like), 0 no halt in window */
          int mcls = res==2? 2 : res==3? 3 : 0;
          int expect = o==O_HALT? 2 : o==O_CYC? 3 : 0;
          int okm = (mcls==expect);
          tab[o][mcls]++;
          if(!okm || o!=rr){ printf("CASE j=%ld g=",j); for(int i=0;i<L;i++) printf("%ld ",g[i]);
            printf("ours %s R-rule %s | machine %s at %lld (first left %lld, after %lld) head moved %ld\n",ON[o],ON[rr],
              mcls==2?"HALT":mcls==3?"runs right off tape":"no halt in window",t,fl,fl>=0?t-fl:-1,hp-hp0); fflush(stdout);}
        } } }
    for(int a=0;a<4;a++){ printf("ours %-14s : machine halt %ld, runs-right %ld, no-halt-in-window %ld\n",ON[a],tab[a][2],tab[a][3],tab[a][0]); }
    return 0; }
  fprintf(stderr,"usage: see header\n"); return 2;
}
