/* agBD_t3inv.c (agent BD, 2026-12-19): zoned closed-invariant search for the T3 segmented map
 * (REDUCED_TARGETS_2026-12-19.md §2.2; rules as in agAB_seg3.c, re-typed by AB from DeepMind's statements).
 *
 * Difference from agBB_t3abs.c: every stack prefix is summarised by
 *        (q, last J letters, exact)      q = state of a DFA read from the far end, BEFORE the top letter:
 *        (number of tape cells) mod M, optionally with a memory (MEMR / MEML, see build_dfa)
 * so the far-end ALIGNMENT of the right word (its bit length mod 2, which decides how AR/A0 cut it into
 * 2-bit chunks) is carried, not only local factors.  exact = 1 iff the prefix has at most J entries
 * (then the window is the whole prefix).
 * Letters: R digit z (tape 0^z 1, z+1 cells) -> class; L item (d,f) = 1^(d+1)0 (d+2 cells), (k,t) = 1^(2k+1)00
 * (2k+3 cells) -> b*NC + class.  Classes: exact 0..C-1, C+r = ">= C and == r mod P" (M must divide P).
 * LANGUAGE of a side: all stacks whose every PROPER prefix has its summary in a set A (the top summary is free).
 *   push x : the old top summary becomes a proper prefix -> must be in A (GROW: add it);
 *   set top: summary recomputed (q adjusted by the change of cell count), no condition;
 *   pop    : the new top is any summary s' in A whose extension by the popped letter gives the old summary
 *            (or, from an exact summary, the exact shorter one).
 * A_L, A_R are learned from concrete runs of seeds 6, 2, 9 (every summary that becomes a proper prefix), then
 * grown by the abstract step until nothing changes.  Abstract state = (mode, L summary, R summary).
 * Result CLOSED = the concretisation contains the seed, is closed under the map, and has no halting
 * configuration (relative to the map, i.e. to DeepMind's unchecked statements).  HALT = some abstract state
 * reaches a halting rule (the abstraction is too coarse, or the machine halts).
 *
 *   ./_build/agBD_t3inv SEED C P ML MR JL JR NLEARN     env MEML=1 / MEMR=1: DFA memories; WITNESS=1: abstract path
 *                                                        to the failure; GROW=0: no growth
 *   ./_build/agBD_t3inv TEST N    : hash of every concrete configuration (3 seeds), to compare with agAB_seg3's stepm
 *                                   (done: 3 x 300000 configurations, all equal; AGBD_2026-12-19.md) 
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
static int C, P, NC, ML, MR, JL, JR;
#define JMAX 10
/* ---------- classes ---------- */
static int ncls(ll v){ return v<C ? (int)v : C + (int)(v % P); }
static ll cval(int c){ return c<C ? c : (c-C) + (ll)P*((C+P-1)/P) ; } /* a representative value >= C with right residue */
static int cadd(int a, int b){ if(a<C && b<C) return ncls(a+b); ll va=cval(a), vb=cval(b); ll s=va+vb; if(s<C) s+= P*((C/P)+1); return C + (int)(s%P); }
/* subtract k: possible classes */
static int csub(int c, int k, int *out){ if(c<C){ if(c-k<0) return 0; out[0]=c-k; return 1; } int r=c-C, n=0, rr=((r-k)%P+P)%P;
  for(int v=C-k; v<C; v++) if(v>=0 && v%P==rr) out[n++]=v; out[n++]=C+rr; return n; }
static int cmod(int c, int m){ return (int)(cval(c)%m); }
/* ---------- side DFAs (read from the far end) ---------- */
/* DFA state 0 = start (empty prefix), never re-entered.  Letter alphabet: R digits 0..NC-1; L items 0..2NC-1.
 * Kinds: R: state = (cells mod MR [, memory]); memory (MEMR=1) = (class of the last digit >= 2, cells mod MR just
 * after it).  L: state = (cells mod ML [, memory]); memory (MEML=1) = (last item not 0f/0t, cells mod ML after it). */
static int MEML, MEMR;
static int NQ[2], NLET[2]; static int *DT[2];   /* DT[side][q*NLET+x] */
static int cellsR(int z){ return (cmod(z,MR)+1)%MR; }
static int cellsL(int x){ int b=x/NC, c=x%NC; return b ? (int)((2*cval(c)+3)%ML) : (int)((cval(c)+2)%ML); }
static void build_dfa(int side){
  int M = side?MR:ML, mem = side?MEMR:MEML, nl = side?NC:2*NC; NLET[side]=nl;
  int nmem = mem ? (nl+1)*M : 1;        /* memory value: (letter+1)*M + cells, 0 = none (cells 0) */
  int nq = 1 + M*nmem; NQ[side]=nq; DT[side]=malloc(sizeof(int)*nq*nl);
  for(int q=0;q<nq;q++) for(int x=0;x<nl;x++){
    int cur=0, mv=0; if(q>0){ cur=(q-1)%M; mv=(q-1)/M; }
    int nc = (cur + (side?cellsR(x):cellsL(x)))%M;
    int nmv = mv;
    if(mem){ int skip = side ? (x<2) : (x==0 || x==NC); if(!skip) nmv = (x+1)*M + nc; }
    DT[side][q*nl+x] = 1 + nc + M*nmv; } }
static int dstep(int side, int q, int x){ return DT[side][q*NLET[side]+x]; }
/* ---------- summaries ---------- */
typedef struct { int16_t q; int8_t n, ex; int8_t w[JMAX]; } SM;   /* q = DFA state before the top letter; w bottom..top */
typedef struct { int8_t m; SM l, r; } AS;
static void smnorm(SM*s){ for(int i=s->n;i<JMAX;i++) s->w[i]=0; if(s->n==0) s->q=0; }
/* hash set of summaries */
typedef struct { SM *v; size_t n, cap; int32_t *t; size_t tc; } HS;
static uint64_t hsh(const void*p, size_t len){ uint64_t h=1469598103934665603ULL; const unsigned char*c=p; for(size_t i=0;i<len;i++){ h^=c[i]; h*=1099511628211ULL; } return h; }
static int hs_find(HS*h, const SM*s){ if(!h->tc) return -1; size_t i=hsh(s,sizeof(SM))&(h->tc-1); while(h->t[i]>=0){ if(!memcmp(&h->v[h->t[i]],s,sizeof(SM))) return h->t[i]; i=(i+1)&(h->tc-1);} return -1; }
static int hs_add(HS*h, SM s){ smnorm(&s); if(hs_find(h,&s)>=0) return 0;
  if(h->n*2>=h->tc){ size_t oc=h->tc; h->tc=oc?oc*2:1024; free(h->t); h->t=malloc(h->tc*sizeof(int32_t)); memset(h->t,-1,h->tc*sizeof(int32_t));
    for(size_t j=0;j<h->n;j++){ size_t i=hsh(&h->v[j],sizeof(SM))&(h->tc-1); while(h->t[i]>=0) i=(i+1)&(h->tc-1); h->t[i]=j; } }
  if(h->n==h->cap){ h->cap=h->cap?h->cap*2:1024; h->v=realloc(h->v,h->cap*sizeof(SM)); }
  h->v[h->n]=s; size_t i=hsh(&s,sizeof(SM))&(h->tc-1); while(h->t[i]>=0) i=(i+1)&(h->tc-1); h->t[i]=h->n; h->n++; return 1; }
static HS AL, AR_;
static int GROW=1, grew=0;
static int Jside(int side){ return side ? JR : JL; }
static HS* Aside(int side){ return side ? &AR_ : &AL; }
static void smpush(int side, SM*s, int x){ smnorm(s); HS*A=Aside(side); if(hs_find(A,s)<0){ if(GROW){ hs_add(A,*s); grew=1; } }
  int J=Jside(side);
  if(s->n==0){ s->q=0; s->n=1; s->ex=1; s->w[0]=x; return; }
  s->q = dstep(side, s->q, s->w[s->n-1]);
  if(s->n<J){ s->w[s->n++]=x; } else { memmove(s->w,s->w+1,J-1); s->w[J-1]=x; s->ex=0; } smnorm(s); }
static void smset(int side, SM*s, int x){ (void)side; s->w[s->n-1]=x; }
/* ---------- nondeterminism by re-execution ---------- */
static int chv[256], chn, chdepth, chlim[256];
static int choose(int n){ if(n<=0){ return -1; } if(chdepth<chn){ return chv[chdepth++]; } chv[chn]=0; chlim[chn]=n; chn++; chdepth++; return 0; }
static int dead;   /* current branch infeasible */
/* pop: returns the popped letter, updates s */
static int smpop(int side, SM*s){ int J=Jside(side); if(s->n==0){ dead=1; return 0; } int a=s->w[s->n-1];
  if(s->n==1){ if(!s->ex){ fprintf(stderr,"bad summary\n"); exit(3);} s->n=0; s->q=0; smnorm(s); return a; }
  int nt = s->w[s->n-2];
  if(s->ex){ int q=0; for(int i=0;i<s->n-2;i++) q=dstep(side,q,s->w[i]); s->q=q; s->n--; smnorm(s); return a; }
  static SM cand[1<<16]; int nc=0; HS*A=Aside(side);
  for(int y=0;y<NLET[side];y++){
    SM t; memset(&t,0,sizeof t); t.n=J; t.w[0]=y; for(int i=0;i<J-1;i++) t.w[i+1]=s->w[i];
    /* exact: q determined */
    { int q=0; for(int i=0;i<J-1;i++) q=dstep(side,q,t.w[i]); if(dstep(side,q,nt)==s->q){ t.q=q; t.ex=1; if(hs_find(A,&t)>=0) cand[nc++]=t; } }
    t.ex=0; for(int q=1;q<NQ[side];q++){ if(dstep(side,q,nt)!=s->q) continue; t.q=q; if(hs_find(A,&t)>=0) cand[nc++]=t; } }
  int k=choose(nc); if(k<0){ dead=1; return 0; } *s=cand[k]; return a; }
/* ---------- the abstract / concrete step, written once ---------- */
static int halted; static const char *why;
static AS S;  /* working state */
#define LPOP() smpop(0,&S.l)
#define RPOP() smpop(1,&S.r)
#define LPUSH(x) smpush(0,&S.l,(x))
#define RPUSH(x) smpush(1,&S.r,(x))
#define LTOP() (S.l.w[S.l.n-1])
#define RTOP() (S.r.w[S.r.n-1])
#define F(c) (c)
#define T(c) (NC+(c))
static int SUB(int c,int k){ int o[16]; int n=csub(c,k,o); int i=choose(n); if(i<0){ dead=1; return 0; } return o[i]; }
static void absstep(void){
  int m=S.m;
  if(m==0){
    if(S.l.n==0){ if(S.r.n==0){ LPUSH(F(0)); S.m=2; why="CL nil nil"; return; }
      if(RTOP()==0){ halted=1; why="CL L=[] R head 0"; return; }
      smset(1,&S.r,SUB(RTOP(),1)); LPUSH(F(0)); S.m=2; why="CL nil succ"; return; }
    int e=LTOP(), b=e/NC, v=e%NC;
    if(b==0 && v==0){
      LPOP(); if(dead) return;
      if(S.l.n==0){ LPUSH(F(0)); S.m=2; why="CL [0f]"; return; }   /* L was [(0,f)]: unchanged, A0 */
      int e2=LPOP(); if(dead) return; int b2=e2/NC, v2=e2%NC;
      if(b2==0 && v2==0){ if(S.r.n) smset(1,&S.r,cadd(RTOP(),1)); RPUSH(0); RPUSH(1); why="CL 0f 0f"; return; }
      if(b2==1 && v2==0){ LPUSH(F(0)); if(S.r.n) smset(1,&S.r,cadd(RTOP(),1)); RPUSH(0); RPUSH(0); why="CL 0f 0t"; return; }
      if(b2==0 && v2==1){ LPUSH(T(0)); LPUSH(F(0)); S.m=1; why="CL 0f 1f"; return; }
      if(b2==0){ int d=SUB(v2,2); if(dead) return; LPUSH(F(d)); LPUSH(F(0)); LPUSH(F(0)); S.m=1; why="CL 0f d+2f"; return; }
      { int k=SUB(v2,1); if(dead) return; LPUSH(T(k)); LPUSH(F(0)); LPUSH(F(0)); S.m=1; why="CL 0f k+1t"; return; } }
    if(b==1 && v==0){ LPOP(); if(dead) return; LPUSH(F(0)); S.m=2; why="CL 0t"; return; }
    if(b==0){ smset(0,&S.l,F(0)); if(S.r.n) smset(1,&S.r,cadd(RTOP(),v)); why="CL d+1 f"; return; }
    smset(0,&S.l,T(0)); if(S.r.n) smset(1,&S.r,cadd(RTOP(),cadd(v,v))); why="CL k+1 t"; return;
  }
  int t=(m==2);
  if(S.r.n==0){ if(!t){ RPUSH(1); S.m=0; why="AR nil"; return; } LPUSH(F(0)); RPUSH(0); S.m=0; why="A0 nil"; return; }
  int z=RTOP();
  if(z==0){ RPOP(); if(dead) return;
    if(S.r.n==0){ LPUSH(t?T(0):F(0)); S.m=1; why="A 0 nil"; return; }
    int z2=RPOP(); if(dead) return;
    if(z2==0){
      if(S.r.n==0){ LPUSH(t?T(0):F(0)); S.m=2; why="A 0 0 nil"; return; }
      int z3=RTOP(); if(z3==0){ halted=1; why=t?"A0 reads 0 0 0":"AR reads 0 0 0"; return; }
      int nz=SUB(z3,1); if(dead) return; smset(1,&S.r,nz); LPUSH(t?T(0):F(0)); S.m=2; why="A 0 0 z+1"; return; }
    { int nz=SUB(z2,1); if(dead) return; RPUSH(nz); LPUSH(t?T(0):F(0)); S.m=1; why="A 0 z+1"; return; } }
  if(z==1){ RPOP(); if(dead) return;
    if(!t){ if(S.l.n==0) LPUSH(F(1)); else { int e=LTOP(), b2=e/NC, v2=e%NC; smset(0,&S.l, b2? T(cadd(v2,1)) : F(cadd(v2,2))); } }
    else LPUSH(F(1));
    S.m=1; why="A 1"; return; }
  { int nz=SUB(z,2); if(dead) return; smset(1,&S.r,nz); if(!t) RPUSH(1); else { LPUSH(F(0)); RPUSH(0); } S.m=0; why="A z+2"; return; }
}
/* ---------- abstract state table ---------- */
typedef struct { AS *v; size_t n, cap; int32_t *par; const char **why; int32_t *t; size_t tc; } TB;
static TB tb;
static void asnorm(AS*a){ smnorm(&a->l); smnorm(&a->r); }
static int tb_add(AS a, int par, const char*w){ asnorm(&a);
  if(tb.n*2>=tb.tc){ size_t oc=tb.tc; tb.tc=oc?oc*2:1<<16; free(tb.t); tb.t=malloc(tb.tc*sizeof(int32_t)); memset(tb.t,-1,tb.tc*sizeof(int32_t));
    for(size_t j=0;j<tb.n;j++){ size_t i=hsh(&tb.v[j],sizeof(AS))&(tb.tc-1); while(tb.t[i]>=0) i=(i+1)&(tb.tc-1); tb.t[i]=j; } }
  size_t i=hsh(&a,sizeof(AS))&(tb.tc-1); while(tb.t[i]>=0){ if(!memcmp(&tb.v[tb.t[i]],&a,sizeof(AS))) return 0; i=(i+1)&(tb.tc-1); }
  if(tb.n==tb.cap){ tb.cap=tb.cap?tb.cap*2:1<<16; tb.v=realloc(tb.v,tb.cap*sizeof(AS)); tb.par=realloc(tb.par,tb.cap*sizeof(int32_t)); tb.why=realloc(tb.why,tb.cap*sizeof(char*)); }
  tb.v[tb.n]=a; tb.par[tb.n]=par; tb.why[tb.n]=w; tb.t[i]=tb.n; tb.n++; return 1; }
static void prcls(int c){ if(c<C) printf("%d",c); else printf("%d~%d",C,c-C); }
static void prsm(int side, const SM*s){ printf("[q%d %s", s->q, s->ex?"|":".."); for(int i=0;i<s->n;i++){ int x=s->w[i]; printf(" "); if(side){ prcls(x);} else { prcls(x%NC); printf("%c", x/NC?'t':'f'); } } printf("]"); }
static void pras(const AS*a){ const char*mn[3]={"CL","AR","A0"}; printf("%s L",mn[a->m]); prsm(0,&a->l); printf(" R"); prsm(1,&a->r); }
/* ---------- concrete simulation with summaries (for learning) ---------- */
typedef struct { ll *v; int *pq; ll n, cap; } CS;   /* pq[i] = DFA state after entries 0..i */
static CS cl, cr; static int cm;
static int letter(int side, ll e){ return side? ncls(e) : (int)((e&1)*NC + ncls(e>>1)); }
static void csum(int side, CS*s, SM*t){ memset(t,0,sizeof *t); int J=Jside(side); if(s->n==0){ t->ex=1; return; }
  t->q = s->n>=2 ? s->pq[s->n-2] : 0; ll k=s->n<J?s->n:J; t->n=k; t->ex = s->n<=J;
  for(ll i=0;i<k;i++) t->w[i]=letter(side,s->v[s->n-k+i]); }
static void cs_rec(int side, CS*s){ SM t; csum(side,s,&t); hs_add(Aside(side),t); }
static void cpush(int side, CS*s, ll x){ cs_rec(side,s); if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*8); s->pq=realloc(s->pq,s->cap*sizeof(int)); }
  s->pq[s->n]=dstep(side, s->n?s->pq[s->n-1]:0, letter(side,x)); s->v[s->n++]=x; }
static void cfix(int side, CS*s){ s->pq[s->n-1]=dstep(side, s->n>1?s->pq[s->n-2]:0, letter(side,s->v[s->n-1])); }
#define CTOP(s,k) ((s).v[(s).n-1-(k)])
#define CPL(d,b) cpush(0,&cl,2*(ll)(d)+(b))
#define CPR(z) cpush(1,&cr,(z))
static void cincR(ll k){ if(cr.n){ CTOP(cr,0)+=k; cfix(1,&cr);} }
static int cstep(void){
  if(cm==0){
    if(cl.n==0){ if(cr.n==0){ CPL(0,0); cm=2; return 0; } if(CTOP(cr,0)==0) return 1; CTOP(cr,0)--; cfix(1,&cr); CPL(0,0); cm=2; return 0; }
    ll e=CTOP(cl,0), d=e>>1, b=e&1;
    if(e==0){ if(cl.n==1){ cm=2; return 0; }
      ll e2=CTOP(cl,1), d2=e2>>1, b2=e2&1;
      if(e2==0){ cl.n-=2; cincR(1); CPR(0); CPR(1); return 0; }
      if(e2==1){ cl.n-=2; CPL(0,0); cincR(1); CPR(0); CPR(0); return 0; }
      if(b2==0 && d2==1){ cl.n-=2; CPL(0,1); CPL(0,0); cm=1; return 0; }
      if(b2==0){ cl.n-=2; CPL(d2-2,0); CPL(0,0); CPL(0,0); cm=1; return 0; }
      cl.n-=2; CPL(d2-1,1); CPL(0,0); CPL(0,0); cm=1; return 0; }
    if(e==1){ cl.n--; CPL(0,0); cm=2; return 0; }
    if(b==0){ CTOP(cl,0)=0; cfix(0,&cl); cincR(d); return 0; }
    CTOP(cl,0)=1; cfix(0,&cl); cincR(2*d); return 0;
  }
  int t=(cm==2);
  if(cr.n==0){ if(!t){ CPR(1); cm=0; return 0; } CPL(0,0); CPR(0); cm=0; return 0; }
  ll z=CTOP(cr,0);
  if(z==0){
    if(cr.n==1){ cr.n--; if(!t){ CPL(0,0); cm=1; } else { CPL(0,1); cm=1; } return 0; }
    ll z2=CTOP(cr,1);
    if(z2==0){
      if(cr.n==2){ cr.n-=2; CPL(0,t); cm=2; return 0; }
      ll z3=CTOP(cr,2); if(z3==0) return 1;
      cr.n-=2; CTOP(cr,0)=z3-1; cfix(1,&cr); CPL(0,t); cm=2; return 0; }
    cr.n--; CTOP(cr,0)=z2-1; cfix(1,&cr); CPL(0,t); cm=1; return 0; }
  if(z==1){ cr.n--; if(!t){ if(!cl.n) CPL(1,0); else { if(CTOP(cl,0)&1) CTOP(cl,0)+=2; else CTOP(cl,0)+=4; cfix(0,&cl);} } else CPL(1,0); cm=1; return 0; }
  CTOP(cr,0)=z-2; cfix(1,&cr); if(!t) CPR(1); else { CPL(0,0); CPR(0); }
  cm=0; return 0;
}
static void cseed(int s){ cl.n=cr.n=0; if(s==6){ cm=0; CPL(0,0); CPR(0);} else if(s==2){ cm=0; CPL(0,0); CPL(0,0); CPR(0);} else { cm=1; CPL(0,0);} }
static void c2abs(AS*a){ memset(a,0,sizeof *a); a->m=cm; csum(0,&cl,&a->l); csum(1,&cr,&a->r); }
int main(int argc,char**argv){
  if(argc>=3 && !strcmp(argv[1],"TEST")){ /* print a hash of every configuration, for comparison with agAB_seg3's stepm */
    C=3; P=2; ML=2; MR=2; JL=3; JR=3; NC=5; GROW=0; MEML=MEMR=1; build_dfa(0); build_dfa(1); ll N=atoll(argv[2]); int seeds[3]={6,2,9};
    for(int si=0;si<3;si++){ cseed(seeds[si]); for(ll i=0;i<N;i++){ uint64_t h=cm; for(ll k=0;k<cl.n;k++) h=h*1000003+cl.v[k]+7; h=h*31+99; for(ll k=0;k<cr.n;k++) h=h*1000003+cr.v[k]+7; printf("%d %lld %llx\n",seeds[si],i,(unsigned long long)h); if(cstep()){ printf("HALT\n"); break; } } }
    return 0; }
  if(argc<9){ fprintf(stderr,"usage: SEED C P ML MR JL JR NLEARN\n"); return 2; }
  int SEED=atoi(argv[1]); C=atoi(argv[2]); P=atoi(argv[3]); ML=atoi(argv[4]); MR=atoi(argv[5]); JL=atoi(argv[6]); JR=atoi(argv[7]); ll NLEARN=atoll(argv[8]);
  MEML = getenv("MEML")?atoi(getenv("MEML")):0; MEMR = getenv("MEMR")?atoi(getenv("MEMR")):0;
  NC=C+P; if(P%MR || P%ML || JL>JMAX || JR>JMAX || JR<3 || JL<2 || 2*NC>120 || C<3){ fprintf(stderr,"bad params\n"); return 2; }
  if(getenv("GROW")) GROW=atoi(getenv("GROW"));
  build_dfa(0); build_dfa(1); printf("DFA states L %d R %d\n",NQ[0],NQ[1]);
  int seeds[3]={6,2,9}; int saveG=GROW; GROW=0;
  for(int si=0;si<3;si++){ cseed(seeds[si]); for(ll i=0;i<NLEARN;i++){ if(cstep()){ printf("concrete HALT seed %d\n",seeds[si]); return 1; } } }
  GROW=saveG;
  printf("learned |A_L|=%zu |A_R|=%zu\n",AL.n,AR_.n); fflush(stdout);
  cseed(SEED); AS s0; c2abs(&s0);
  for(int pass=1;;pass++){
    tb.n=0; if(tb.t) memset(tb.t,-1,tb.tc*sizeof(int32_t)); grew=0;
    tb_add(s0,-1,"seed");
    for(size_t i=0;i<tb.n;i++){
      chn=0;
      for(;;){ chdepth=0; dead=0; halted=0; why=""; S=tb.v[i]; absstep();
        if(halted){ printf("HALT: %s at abstract state #%zu (explored %zu, pass %d, |A_L|=%zu |A_R|=%zu)\n", why, i, tb.n, pass, AL.n, AR_.n);
          if(getenv("WITNESS")){ static int path[4000000]; int np=0; int k=(int)i; while(k>=0 && np<4000000){ path[np++]=k; k=tb.par[k]; }
            int st= np>200? 200: np; if(np>200) printf("  ... (%d earlier)\n", np-200);
            for(int j=st-1;j>=0;j--){ printf("  %-14s ", tb.why[path[j]]); pras(&tb.v[path[j]]); printf("\n"); } }
          return 1; }
        if(!dead) tb_add(S,(int)i,why);
        /* next choice vector */
        while(chn>0 && chv[chn-1]+1>=chlim[chn-1]) chn--;
        if(chn==0) break; chv[chn-1]++; }
      if(tb.n>40000000){ printf("TOOBIG\n"); return 1; } }
    printf("pass %d: %zu states, |A_L|=%zu |A_R|=%zu grew=%d\n", pass, tb.n, AL.n, AR_.n, grew); fflush(stdout);
    if(!grew) break; }
  printf("CLOSED: %zu abstract states (seed %d, C=%d P=%d ML=%d MR=%d JL=%d JR=%d), |A_L|=%zu |A_R|=%zu\n", tb.n, SEED, C, P, ML, MR, JL, JR, AL.n, AR_.n);
  return 0;
}
