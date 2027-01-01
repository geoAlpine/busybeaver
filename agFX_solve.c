/* agFX_solve.c (agent FX, 2027-01-01): least-fixpoint search on M08 event configurations of F08 in an abstract
 * domain that never loses either end of the tape.  Symbolic block rules: no count sampling.
 *
 * Machine F08 1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB.  Rules: the base rules of agFC_m08.rule
 * (CWALK, ES, K, CDE, F0, FCH1, FCH2, AFP, A1, A0, B0Z, B0O, BCH1, BCH2; no CK/CKM), written as operations on
 * run blocks with their parametric P -> Q (see the note AGFX §2).
 *
 * Domain (note AGFX §1).  Item = (q, head cell, L, R).  A side (read outward from the head) is
 *   near blocks e_1..e_n (n <= K), then a tail:
 *     BLANK                      : 0 forever;
 *     TAIL(S, tb, f_1..f_p)      : any sequence m_1..m_t (t >= 0) of blocks of the set S (alternation-consistent,
 *                                  the first starting with bit tb), then the far blocks f_1..f_p (p >= 1), then 0 forever.
 *   Block RUN(b,c) = b^v, REP(b,c) = (b, 1-b)^v, v in the count class c:
 *     c in 1..N-1: v = c;   c = N + r: v >= N and v = r (mod M).
 *   Consecutive blocks alternate: after RUN(b) the next starts with 1-b, after REP(b) with b.
 * S is joined (union) per item key; the key keeps whether S is empty.
 * The left end is never dropped: truncation of a BLANK side keeps its outermost FK blocks as far blocks.
 *
 *   agFX_solve N M K FK Q OUT [MAXITEMS] [STOP] [REALSTEPS]
 *     STOP: 0 run to fixpoint/limit, 2 stop at first X08, 1 stop at first X08 or BCH2.
 *     OUT : set file for agFX_check ("-" none).  REALSTEPS: plain TM steps for the real-orbit marks of the chains.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <setjmp.h>
#include <time.h>
static double TLIM=0; static time_t T0;
typedef unsigned char u8; typedef uint64_t u64; typedef uint32_t u32;

static int N=8, M=8, K=8, FK=2, Q=2, CHAINMAX=400, MC=3;
#define EB(e) ((e)&1)
#define ET(e) (((e)>>1)&1)
#define EC(e) ((e)>>2)
static u8 mk(int b,int t,int c){ return (u8)((c<<2)|(t<<1)|b); }
static int nsb(u8 e){ return ET(e)? EB(e) : 1-EB(e); }      /* start bit of the next block */
/* ---------------- count classes ---------------- */
static int alpha(long v){ return v<N? (int)v : N + (int)(v%M); }
static int firstv(int c){ int r=c-N; return N + ((r - N%M) % M + M) % M; }
static int cadd(int a,int b){ if(a<N&&b<N) return alpha(a+b); int r=0; long e=0; if(a<N) e+=a; else r+=a-N; if(b<N) e+=b; else r+=b-N; return N+(int)((r+e)%M); }

/* ---------------- choice oracle ---------------- */
static int ovec[4096], onopt[4096], on, opos;
static u64 ntoomany;
static jmp_buf deadjb; static u64 ndead;
static int choose(int k){
  if(k<=0) longjmp(deadjb,1);   /* no concrete configuration on this path */
  if(k==1) return 0;
  if(opos<on){ if(onopt[opos]!=k){ fprintf(stderr,"oracle mismatch %d %d\n",onopt[opos],k); exit(3);} return ovec[opos++]; }
  if(on>=4096){ fprintf(stderr,"too many choices\n"); exit(4); }
  ovec[on]=0; onopt[on]=k; on++; opos++; return 0; }
static int onext(void){ while(on>0 && ovec[on-1]+1>=onopt[on-1]) on--; if(on==0) return 0; ovec[on-1]++; return 1; }
/* v-1 for v in class c (c >= 1): exact set */
static int cdec(int c){ if(c<N) return c-1; int r=c-N; if(firstv(c)==N){ if(choose(2)==0) return N-1; } return N+((r-1)%M+M)%M; }
/* chain over a 1-run of length class Lr: returns parity (1 odd) and n = (Lr-1)/2 (odd) or (Lr-2)/2 (even) as a class */
static int chalf(int Lr,int*odd){
  if(Lr<N){ *odd=Lr&1; return (*odd)? (Lr-1)/2 : (Lr-2)/2; }
  int f=firstv(Lr); *odd=f&1; int d=(*odd)?1:2; long n0=(f-d)/2; int opts[64], no=0; int seenb[64]; memset(seenb,0,sizeof seenb); int nb=0;
  for(long k=0;;k++){ long n=n0+k*(M/2); if(n<N){ opts[no++]=(int)n; continue; } int c=alpha(n); if(!seenb[c-N]){ seenb[c-N]=1; opts[no++]=c; nb++; } else break; if(nb>=2) break; }
  return opts[choose(no)]; }

/* ---------------- sides during a step ---------------- */
#define EMAX 200
#define FKMAX 6
typedef struct { u8 a[EMAX]; int n; int tail; u64 S[4]; int tb; u8 far[FKMAX+EMAX]; int nf; int mc; } Side;  /* mc: number of middle blocks, exact 0..MC-1 or MC = '>= MC' */  /* a[n-1] is the front */
static Side sd[2]; static int hc; static u32 curid; static void print_item(FILE*f,u32 id); static int popmid_forbid, popmid_hit;
static int sin_(const u64*S,u8 e){ return (S[e>>6]>>(e&63))&1; }
static void sadd(u64*S,u8 e){ S[e>>6]|=1ull<<(e&63); }
static int sempty(const u64*S){ return !S[0]&&!S[1]; }
static void madd(u64*S,u8 e){ if(sin_(S,e)) sadd(S+2,e); else sadd(S,e); }   /* multiset bound +1 (1 -> many) */
static int startb(u8 e){ return EB(e); }
static void ins_bottom(Side*s,u8 e){ if(s->n>=EMAX-4){ fprintf(stderr,"EMAX at item: "); print_item(stderr,curid); exit(5);} memmove(s->a+1,s->a,s->n); s->a[0]=e; s->n++; }
/* append one tail block beyond the near list; returns 0 if the side is blank */
static int need(int si){
  Side*s=&sd[si]; if(!s->tail) return 0;
  if(s->mc>0 && popmid_forbid){ popmid_hit=1; return -1; }
  u8 opts[200]; int no=0, farok=0;
  if(s->mc>0) for(int e=0;e<128;e++) if(sin_(s->S,(u8)e) && startb((u8)e)==s->tb) opts[no++]=(u8)e;
  if(s->mc==0 && s->nf>0 && startb(s->far[0])==s->tb) farok=1;   /* the far blocks come only after every middle block */
  int c=choose(no+farok);
  if(c<no){ u8 e=opts[c]; ins_bottom(s,e); s->tb=nsb(e); if(!sin_(s->S+2,e)) s->S[e>>6]&=~(1ull<<(e&63)); /* bound 1 -> 0 */
    if(s->mc<MC) s->mc--; else if(choose(2)) s->mc=MC-1; if(s->mc==0){ memset(s->S,0,sizeof s->S); } }
  else { u8 f=s->far[0]; ins_bottom(s,f); memmove(s->far,s->far+1,s->nf-1); s->nf--; memset(s->S,0,sizeof s->S); s->mc=0; s->tb=nsb(f); if(s->nf==0) s->tail=0; }
  return 1; }
static void push(Side*s,u8 e){ if(s->n>=EMAX-4){ fprintf(stderr,"EMAX at item: "); print_item(stderr,curid); exit(5);} s->a[s->n++]=e; }
/* front cell, popping from the tail if needed */
static int ensure(int si){ Side*s=&sd[si]; if(s->n>0) return 1; int r=need(si); return r; }
static int avail(int si,int k){ while(sd[si].n<k){ int r=need(si); if(r<0) return 0; if(r==0) return 1; } return 1; }
static int peek(int si,int k){ /* k-th cell outward, k>=1 (k <= 4 < N); -1 if a forbidden mid pop */
  Side*s=&sd[si]; long acc=0; int i=s->n-1;
  for(;;){
    if(i<0){ int r=need(si); if(r<0) return -1; if(r==0) return 0; i=0; /* new bottom */
      /* recompute: the new block is at index 0, and all blocks above it were accounted */ }
    u8 e=s->a[i]; int c=EC(e); long len = ET(e)? (c<N? 2L*c : 2L*N) : (c<N? c : N);
    if(acc+len>=k){ long off=k-1-acc; if(!ET(e)) return EB(e); return (off&1)? 1-EB(e) : EB(e); }
    acc+=len; i--; } }
static int pop_cell(int si){
  Side*s=&sd[si]; int r=ensure(si); if(r<=0) return 0;
  u8 f=s->a[s->n-1]; int b=EB(f), c=EC(f);
  if(!ET(f)){ int c2=cdec(c); if(c2==0) s->n--; else s->a[s->n-1]=mk(b,0,c2); return b; }
  int c2=cdec(c); s->n--; if(c2>0) push(s,mk(b,1,c2)); push(s,mk(1-b,0,1)); return b; }
static void push_cell(int si,int x){
  Side*s=&sd[si]; if(s->n==0){ int r=ensure(si); if(r<=0){ push(s,mk(x,0,1)); return; } }
  u8 f=s->a[s->n-1];
  if(EB(f)!=x){ push(s,mk(x,0,1)); return; }
  if(!ET(f)){ s->a[s->n-1]=mk(x,0,cadd(EC(f),1)); return; }
  int c2=cdec(EC(f)); s->n--; if(c2>0) push(s,mk(x,1,c2)); push(s,mk(1-x,0,1)); push(s,mk(x,0,2)); }
/* the maximal 1-run at the front (removed); its length class (0 if the front is 0) */
static int pop_lead1(int si){
  Side*s=&sd[si]; int r=ensure(si); if(r<=0) return 0;
  u8 f=s->a[s->n-1]; if(EB(f)==0) return 0;
  if(!ET(f)){ s->n--; return EC(f); }
  pop_cell(si); return 1; }
static void push_run1(int si,int c){
  Side*s=&sd[si]; if(c==0) return; if(s->n==0){ int r=ensure(si); if(r<=0){ push(s,mk(1,0,c)); return; } }
  u8 f=s->a[s->n-1];
  if(EB(f)!=1){ push(s,mk(1,0,c)); return; }
  if(!ET(f)){ s->a[s->n-1]=mk(1,0,cadd(EC(f),c)); return; }
  int c2=cdec(EC(f)); s->n--; if(c2>0) push(s,mk(1,1,c2)); push(s,mk(0,0,1)); push(s,mk(1,0,cadd(c,1))); }
static void push_rep(int si,int b,int c){   /* push REP(b,c) (outward b,1-b,...,1-b) at the front */
  if(c==0) return; Side*s=&sd[si];
  if(s->n==0){ int r=ensure(si); if(r<=0){ push(s,mk(b,1,c)); return; } }
  u8 f=s->a[s->n-1];
  if(EB(f)!=1-b){ push(s,mk(b,1,c)); return; }
  int c2=cdec(c); push_cell(si,1-b); push_cell(si,b); if(c2>0) push(s,mk(b,1,c2)); }
static void shift_right(void){ push_cell(0,hc); hc=pop_cell(1); }
static void shift_left(void){ push_cell(1,hc); hc=pop_cell(0); }

enum { SA=0, SB=1, SC=2, SF=3 };
static const char *QN="ABCF";
enum { R_INIT, R_CWALK, R_ES, R_K, R_CDE, R_F0, R_FCH1, R_FCH2, R_AFP, R_AFPS, R_A1, R_A0, R_B0Z, R_B0O, R_BCH1, R_BCH2, R_X08, NR };
static const char *RN[NR]={"INIT","CWALK","ES","K","CDE","F0","FCH1","FCH2","AFP","AFP*","A1","A0","B0Z","B0O","BCH1","BCH2","X08"};

/* one M08 base rule on the symbolic sides.  Returns the rule id and the new state */
static int rule(int q,int*nq){
  switch(q){
  case SC:
    if(hc==1){ int v=pop_lead1(0); int z=pop_cell(0); if(z!=0){ fprintf(stderr,"CWALK: no 0\n"); exit(6);} push_run1(1,cadd(v,1)); hc=0; *nq=SC; return R_CWALK; }
    if(peek(1,1)==0) return R_X08;
    if(peek(1,2)==1){ hc=1; shift_right(); shift_right(); shift_right(); *nq=SF; return R_CDE; }
    if(peek(1,3)==1){ hc=1; shift_right(); shift_right(); *nq=SC; return R_ES; }
    hc=1; shift_right(); shift_right(); shift_right(); *nq=SC; return R_K;
  case SF:
    if(hc==0){ hc=1; shift_right(); *nq=SA; return R_F0; }
    { int v=pop_lead1(0); int Lr=cadd(v,1); int odd; int n=chalf(Lr,&odd); int z=pop_cell(0); if(z!=0){ fprintf(stderr,"FCH: no 0\n"); exit(6);} hc=0;
      if(odd){ push_rep(1,1,n); push_cell(1,0); *nq=SB; return R_FCH1; }
      push_rep(1,1,cadd(n,1)); *nq=SF; return R_FCH2; }
  case SA:
    if(hc==1 && peek(1,1)==0){ int early=0;
      for(int it=0;;it++){ Side*r=&sd[1];
        if(it>0){ /* later pairs: stop (at an A-event) rather than pop the middle set */
          popmid_forbid=1; int p=peek(1,1);
          if(p==0 && r->n>0 && !ET(r->a[r->n-1]) && EC(r->a[r->n-1])==1){ if(!avail(1,2)) p=-1; else if(r->n>=2 && ET(r->a[r->n-2]) && EB(r->a[r->n-2])==1 && !avail(1,3)) p=-1; }
          popmid_forbid=0; if(p<0){ early=1; break; } if(p!=0) break; }
        ensure(1); u8 f= r->n>0? r->a[r->n-1] : 0;
        if(r->n>0 && ET(f) && EB(f)==0){ r->n--; push_rep(0,1,EC(f)); hc=1; }
        else { pop_cell(1);
          if(r->n>0 && ET(r->a[r->n-1]) && EB(r->a[r->n-1])==1){ /* 1 | 0 (1 0)^c : c+1 pairs at once */
            int c=EC(r->a[r->n-1]); r->n--; push_rep(0,1,cadd(c,1)); hc=pop_cell(1); }
          else { push_cell(0,0); push_cell(0,1); hc=pop_cell(1); } }
        if(hc!=1) break;
        if(it>100000){ fprintf(stderr,"AFP loop\n"); exit(8); } }
      *nq=SA; return early? R_AFPS : R_AFP; }
    if(hc==1){ hc=0; shift_right(); *nq=SF; return R_A1; }
    hc=1; shift_right(); *nq=SB; return R_A0;
  case SB:
    if(hc==0){ int z=(peek(0,1)==0); hc=1; shift_left(); *nq=SC; return z? R_B0Z:R_B0O; }
    { int v=pop_lead1(0); int Lr=cadd(v,1); int odd; int n=chalf(Lr,&odd); int z=pop_cell(0); if(z!=0){ fprintf(stderr,"BCH: no 0\n"); exit(6);} hc=0;
      if(odd){ push_cell(1,1); push_rep(1,1,n); *nq=SF; return R_BCH1; }
      push_rep(1,0,cadd(n,1)); *nq=SB; return R_BCH2; }
  }
  return -1; }

/* ---------------- normal form of a side ---------------- */
/* outward array helpers: o[0] adjacent to the head */
static int canon(u8*E,int n){
  u8 out[EMAX+16]; int no=0;
  for(int i=0;i<n;){
    u8 e=E[i];
    if(!(ET(e)==1 || EC(e)==1)){ out[no++]=e; i++; continue; }
    int j=i; long ex=0; int nbig=0, rsum=0; long singles=0;
    while(j<n && (ET(E[j])==1 || EC(E[j])==1)){ u8 f=E[j]; if(ET(f)==0) singles++; else { int c=EC(f); if(c<N) ex+=c; else { nbig++; rsum+=c-N; } } j++; }
    int b0=EB(e); long cells_ex=2*ex+singles;
    if(nbig==0 && cells_ex<2*Q){ for(long t=0;t<cells_ex;t++) out[no++]=mk((int)((b0+t)&1),0,1); i=j; continue; }  /* short stretch: written as single cells */
    long k_ex=ex+singles/2; int odd=(int)(singles&1);
    int code = nbig==0? alpha(k_ex) : N+(int)((rsum+k_ex)%M);
    out[no++]=mk(b0,1,code); if(odd) out[no++]=mk(b0,0,1);
    i=j; }
  memcpy(E,out,no); return no; }
/* final side description (key part + S) */
typedef struct { u8 e[EMAX]; int n; int tail; int tb; u8 far[FKMAX]; int nf; u64 S[4]; int mc; } SideD;
static u64 nlviol, naviol;
static u64 nl4viol;
static int outer_is1(u8 e){ return ET(e)? 1-EB(e) : EB(e); }   /* the outermost cell of a block */
static void l4check(const SideD*d){ if(d->tail){ if(d->nf>0 && !outer_is1(d->far[d->nf-1])) nl4viol++; } else if(d->n>0 && !outer_is1(d->e[d->n-1])) nl4viol++; }
static int lshape_bad(const SideD*d){
  for(int i=0;i<d->n;i++) if(!ET(d->e[i]) && EB(d->e[i])==0 && EC(d->e[i])!=1) return 1;
  if(d->tail){ for(int i=0;i<d->nf;i++) if(!ET(d->far[i]) && EB(d->far[i])==0 && EC(d->far[i])!=1) return 1;
    for(int e=0;e<128;e++) if(sin_(d->S,(u8)e) && !ET(e) && EB(e)==0 && EC(e)!=1) return 1; }
  return 0; }
static void finish_side(int si,SideD*d){
  Side*s=&sd[si]; u8 o[EMAX+16]; int n=0; for(int i=s->n-1;i>=0;i--) o[n++]=s->a[i];
  int tail=s->tail;
  if(tail && s->mc==0){ /* no middle block left: the far blocks follow the near ones directly -> exact BLANK side */
    if(s->nf>0 && EB(s->far[0])!=s->tb) longjmp(deadjb,1);
    for(int i=0;i<s->nf;i++) o[n++]=s->far[i]; tail=0; memset(s->S,0,sizeof s->S); }
  if(!tail){ /* strip trailing zeros */
    while(n>0){ u8 e=o[n-1]; if(!ET(e)&&EB(e)==0){ n--; continue; }
      if(ET(e)&&EB(e)==1){ int c2=cdec(EC(e)); n--; if(c2>0) o[n++]=mk(1,1,c2); o[n++]=mk(1,0,1); }
      break; } }
  n=canon(o,n);
  d->tail=tail; memcpy(d->S,s->S,sizeof d->S); d->nf=0; d->tb=s->tb; d->mc=tail? s->mc : 0; if(!tail) memset(d->S,0,sizeof d->S);
  if(tail){ for(int i=0;i<s->nf;i++) d->far[i]=s->far[i]; d->nf=s->nf;
    if(n>K){ for(int i=K;i<n;i++) madd(d->S,o[i]); d->mc+=n-K; if(d->mc>MC) d->mc=MC; d->tb=EB(o[K]); n=K; }
    if(n>0) d->tb=nsb(o[n-1]); }
  else if(n>K){
    int nm=n-K; if(nm<=FK){ for(int i=0;i<nm;i++) d->far[i]=o[K+i]; d->nf=nm; }
    else { for(int i=0;i<FK;i++) d->far[i]=o[n-FK+i]; d->nf=FK; for(int i=K;i<n-FK;i++) madd(d->S,o[i]); d->mc= nm-FK<MC? nm-FK : MC; }
    d->tail=1; n=K; d->tb=nsb(o[K-1]); }
  if(d->tail && d->mc==0 && d->nf>0 && EB(d->far[0])!=d->tb) longjmp(deadjb,1);   /* alternation cannot hold */
  memcpy(d->e,o,n); d->n=n; }
static int side_key(const SideD*d,u8*k){ int p=0; k[p++]=(u8)d->n; memcpy(k+p,d->e,d->n); p+=d->n; k[p++]=(u8)(d->tail? 1+d->tb*2+4*d->mc:0);
  if(d->tail){ k[p++]=(u8)d->nf; memcpy(k+p,d->far,d->nf); p+=d->nf; } return p; }

/* ---------------- item store ---------------- */
typedef struct { u8 *pool; u64 used, cap; u64 *off; u32 cnt, ocap; u32 *tab; u64 tcap; } BSet;
static u64 hsh(const u8*k,int n){ u64 h=1469598103934665603ull; for(int i=0;i<n;i++){ h^=k[i]; h*=1099511628211ull; } return h^(h>>29); }
static void bs_init(BSet*s){ memset(s,0,sizeof *s); s->cap=1<<20; s->pool=malloc(s->cap); s->ocap=1<<16; s->off=malloc(8*(u64)s->ocap); s->tcap=1<<17; s->tab=calloc(s->tcap,4); }
static int bs_eq(BSet*s,u32 id,const u8*k,int n){ u8*p=s->pool+s->off[id]; return p[0]==n && !memcmp(p+1,k,n); }
static void bs_grow(BSet*s){ u64 nc=s->tcap*2; u32*nt=calloc(nc,4); for(u64 i=0;i<s->tcap;i++) if(s->tab[i]){ u32 id=s->tab[i]-1; u8*p=s->pool+s->off[id]; u64 h=hsh(p+1,p[0])&(nc-1); while(nt[h]) h=(h+1)&(nc-1); nt[h]=id+1; } free(s->tab); s->tab=nt; s->tcap=nc; }
static u32 bs_add(BSet*s,const u8*k,int n,int*isnew){
  u64 h=hsh(k,n)&(s->tcap-1);
  while(s->tab[h]){ u32 id=s->tab[h]-1; if(bs_eq(s,id,k,n)){ *isnew=0; return id; } h=(h+1)&(s->tcap-1); }
  if(s->used+n+1 > s->cap){ while(s->used+n+1 > s->cap) s->cap*=2; s->pool=realloc(s->pool,s->cap); if(!s->pool){fprintf(stderr,"oom\n");exit(9);} }
  if(s->cnt>=s->ocap){ s->ocap*=2; s->off=realloc(s->off,8*(u64)s->ocap); }
  u32 id=s->cnt++; s->off[id]=s->used; s->pool[s->used]=(u8)n; memcpy(s->pool+s->used+1,k,n); s->used+=n+1; s->tab[h]=id+1;
  *isnew=1; if((u64)s->cnt*2 > s->tcap) bs_grow(s); return id; }
static long bs_find(BSet*s,const u8*k,int n){ u64 h=hsh(k,n)&(s->tcap-1); while(s->tab[h]){ u32 id=s->tab[h]-1; if(bs_eq(s,id,k,n)) return id; h=(h+1)&(s->tcap-1);} return -1; }
static u8* bs_key(BSet*s,u32 id,int*n){ u8*p=s->pool+s->off[id]; *n=p[0]; return p+1; }

static BSet items; static u64 (*IS)[8]; static u32 *parent; static u8 *prule, *inq, *xfl; static u32 icap;
static u32 *work; static u64 wcap, whead, wtail;
static void enqueue(u32 id){ if(!inq[id]){ inq[id]=1; if(wtail>=wcap){ if(whead>0){ memmove(work,work+whead,4*(wtail-whead)); wtail-=whead; whead=0; } if(wtail>=wcap){ wcap*=2; work=realloc(work,4*wcap);} } work[wtail++]=id; } }
static u8 key[2*EMAX+64];
static int mkkey(int q,int h,const SideD*L,const SideD*R){ int p=0; key[p++]=(u8)q; key[p++]=(u8)h; p+=side_key(L,key+p); p+=side_key(R,key+p); return p; }
typedef struct { u8 k[2*EMAX+64]; int n; u64 S[8]; u32 par; u8 r; } Pend;
static Pend *pend; static int npend, pendcap;
static void addpend(int n,const u64*S,u32 par,int r){ if(npend>=pendcap){ pendcap=pendcap? pendcap*2:4096; pend=realloc(pend,sizeof(Pend)*(size_t)pendcap);} Pend*p=&pend[npend++]; memcpy(p->k,key,n); p->n=n; memcpy(p->S,S,64); p->par=par; p->r=(u8)r; }
static u64 njoins;
static void flush(void){
  for(int i=0;i<npend;i++){ Pend*p=&pend[i]; int nw; u32 id=bs_add(&items,p->k,p->n,&nw);
    if(nw){ if(id>=icap){ u32 nc=icap*2; IS=realloc(IS,64*(u64)nc); parent=realloc(parent,4*(u64)nc); prule=realloc(prule,nc); inq=realloc(inq,nc); memset(inq+icap,0,nc-icap); xfl=realloc(xfl,nc); memset(xfl+icap,0,nc-icap); icap=nc; }
      memcpy(IS[id],p->S,64); parent[id]=p->par; prule[id]=p->r; inq[id]=0; enqueue(id); }
    else { int ch=0; for(int j=0;j<8;j++){ if((IS[id][j]|p->S[j])!=IS[id][j]){ IS[id][j]|=p->S[j]; ch=1; } } if(ch){ njoins++; enqueue(id); } } }
  npend=0; }

/* ---------------- printing ---------------- */
static void pblk(FILE*f,u8 e,int left){ int c=EC(e); char cs[32]; if(c<N) sprintf(cs,"%d",c); else sprintf(cs,"%d+%d*",firstv(c),M);
  if(!ET(e)) fprintf(f," %d^%s",EB(e),cs); else { if(left) fprintf(f," (%d%d)^%s",1-EB(e),EB(e),cs); else fprintf(f," (%d%d)^%s",EB(e),1-EB(e),cs); } }
static void pS(FILE*f,const u64*S,int left){ fprintf(f," {"); int first=1; for(int e=0;e<128;e++) if(sin_(S,(u8)e)){ if(!first) fprintf(f,","); first=0; pblk(f,(u8)e,left); fprintf(f,"%s",sin_(S+2,(u8)e)?"*":"!"); } fprintf(f," }"); }
/* decode a key side */
static const u8* dside(const u8*k,SideD*d){ d->n=*k++; memcpy(d->e,k,d->n); k+=d->n; int t=*k++; d->tail=t?1:0; d->tb=t? ((t-1)>>1)&1 : 0; d->mc=t? (t-1)>>2 : 0; d->nf=0; if(d->tail){ d->nf=*k++; memcpy(d->far,k,d->nf); k+=d->nf; } return k; }
static int Iq, Ih; static SideD IL, IR;
static void decodek(const u8*k,const u64*S){ Iq=k[0]; Ih=k[1]; k=dside(k+2,&IL); dside(k,&IR); memcpy(IL.S,S,32); memcpy(IR.S,S+4,32); }
static void decode(u32 id){ int n; const u8*k=bs_key(&items,id,&n); decodek(k,IS[id]); }
static void print_body(FILE*f);
static void print_item(FILE*f,u32 id){ decode(id); fprintf(f,"#%u ",id); print_body(f); }
static void print_key(FILE*f,const u8*k,const u64*S){ decodek(k,S); print_body(f); }
static void print_body(FILE*f){ fprintf(f,"%c ",QN[Iq]);
  if(!IL.tail) fprintf(f,"$"); else { fprintf(f,"$:"); for(int i=IL.nf-1;i>=0;i--) pblk(f,IL.far[i],1); if(IL.mc){ pS(f,IL.S,1); fprintf(f,"%s%d",IL.mc==MC?">=":"=",IL.mc); } }
  for(int i=IL.n-1;i>=0;i--) pblk(f,IL.e[i],1);
  fprintf(f," [%d]",Ih);
  for(int i=0;i<IR.n;i++) pblk(f,IR.e[i],0);
  if(IR.tail){ if(IR.mc){ pS(f,IR.S,0); fprintf(f,"%s%d",IR.mc==MC?">=":"=",IR.mc); } for(int i=0;i<IR.nf;i++) pblk(f,IR.far[i],0); }
  fprintf(f," $\n"); }

/* ---------------- processing ---------------- */
static u64 rcount[NR], npaths; static u32 firstX08=0xFFFFFFFF, firstBCH2=0xFFFFFFFF; static u64 nX08items, nBCH2items;
static void load_side(Side*s,const SideD*d){ s->n=d->n; for(int i=0;i<d->n;i++) s->a[i]=d->e[d->n-1-i]; s->tail=d->tail; memcpy(s->S,d->S,sizeof s->S); s->tb=d->tb; s->mc=d->mc; s->nf=d->nf; memcpy(s->far,d->far,d->nf); }
static void process(u32 id){
  curid=id; decode(id); on=0; volatile int more=1; volatile int sawX=0,sawB=0; u64 p0=npaths;
  SideD L0=IL, R0=IR; int q0=Iq, h0=Ih;
  while(more){
    opos=0; npaths++;
    load_side(&sd[0],&L0); load_side(&sd[1],&R0); hc=h0; popmid_forbid=0;
    if(setjmp(deadjb)){ ndead++; more=onext(); continue; }
    int nq=0; int r=rule(q0,&nq); rcount[r]++;
    if(r==R_X08){ xfl[id]=1; if(!sawX){ sawX=1; nX08items++; if(firstX08==0xFFFFFFFF) firstX08=id; } }
    else {
      if(r==R_BCH2 && !sawB){ sawB=1; nBCH2items++; if(firstBCH2==0xFFFFFFFF) firstBCH2=id; }
      SideD L,R; finish_side(0,&L); finish_side(1,&R);
      if(lshape_bad(&L)) nlviol++; l4check(&L);
      if(nq==SA && !(L.n>0 && EB(L.e[0])==1)) naviol++;
      int n=mkkey(nq,hc,&L,&R); u64 S[8]; memcpy(S,L.S,32); memcpy(S+4,R.S,32); addpend(n,S,id,r); }
    more=onext(); }
  if(npaths-p0>100000){ fprintf(stderr,"many paths %llu: ",(unsigned long long)(npaths-p0)); print_item(stderr,id); }
  flush(); }

/* ---------------- real orbit (plain TM) for chain marks ---------------- */
static BSet realset; static u64 (*RS)[8]; static u32 rscap; static int realon;
static void abstract_concrete(int q,const u8*T,long h,long lo,long hi,int*kn,u64*S){
  /* fill sd[] with exact blocks of the concrete tape, then finish */
  for(int si=0;si<2;si++){ Side*s=&sd[si]; s->n=0; s->tail=0; memset(s->S,0,sizeof s->S); s->nf=0; s->tb=0; s->mc=0;
    u8 o[EMAX*4]; int no=0; long i= si? h+1 : h-1; long end= si? hi+1 : lo-1; int d= si? 1:-1;
    while(i!=end){ int b=T[i]; long j=i; long len=0; while(j!=end && T[j]==b){ len++; j+=d; } if(no>=EMAX-8){ *kn=-1; return; } o[no++]=mk(b,0,alpha(len)); i=j; }
    for(int k=no-1;k>=0;k--) s->a[s->n++]=o[k]; }
  on=0; opos=0; SideD L,R; finish_side(0,&L); finish_side(1,&R); *kn=mkkey(q,T[h],&L,&R); memcpy(S,L.S,32); memcpy(S+4,R.S,32); }
static u64 dumpa=1, dumpb=0;
static void real_run(u64 steps){ if(getenv("DUMPA")){ dumpa=strtoull(getenv("DUMPA"),0,10); dumpb=strtoull(getenv("DUMPB"),0,10); }
  long W=1<<22; u8*T=calloc(W,1); long h=W/2, lo=h, hi=h; int s=0;
  int wr[6][2]={{1,0},{1,1},{1,1},{-1,1},{0,1},{1,0}}, mv[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}}, ns[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
  bs_init(&realset); rscap=1<<16; RS=calloc(rscap,64); realon=1; static const int ev[6]={SA,SB,SC,-1,-1,SF};
  for(u64 t=0;t<steps;t++){
    if(ev[s]>=0 && t>0){ long a=lo,b=hi; while(a<h&&!T[a])a++; while(b>h&&!T[b])b--; int kn; u64 S[8];
      if(b-a<EMAX*2){ abstract_concrete(ev[s],T,h,a,b,&kn,S); if(kn>0){ int nw; u32 id=bs_add(&realset,key,kn,&nw); if(id>=rscap){ RS=realloc(RS,128*(u64)rscap); memset(RS+rscap,0,64*(u64)rscap); rscap*=2; } for(int j=0;j<8;j++) RS[id][j]|=S[j]; if(dumpa<=t && t<dumpb){ printf("REAL t=%llu new=%d ",(unsigned long long)t,nw); print_key(stdout,key,S); } } } }
    int c=T[h]; if(s==3&&c==0){ printf("real: HALT\n"); break; }
    int w=wr[s][c], m=mv[s][c], n2=ns[s][c]; T[h]=(u8)w; h+=m; s=n2; if(h<lo)lo=h; if(h>hi)hi=h; if(h<10||h>W-10){ printf("real: edge\n"); break; } }
  printf("real abstract keys: %u\n",realset.cnt); free(T); }
static int isreal(u32 id){ if(!realon) return 0; int n; u8*k=bs_key(&items,id,&n); long r=bs_find(&realset,k,n); if(r<0) return 0;
  for(int j=0;j<8;j++) if((RS[r][j]|IS[id][j])!=IS[id][j]) return 1; /* real S not inside: still same key */ return 2; }
static void chain(u32 id,int maxlen){
  static u32 st[2000000]; int n=0; while(id!=0xFFFFFFFF && n<2000000){ st[n++]=id; if(id==0) break; id=parent[id]; }
  int from=n>maxlen? maxlen:n; printf("derivation (%d items, last %d shown, oldest first):\n",n,from);
  for(int i=from-1;i>=0;i--){ int r=isreal(st[i]); printf("  %-6s %s ", i==n-1? "start": RN[prule[st[i]]], r==2?"R":(r==1?"r":"-")); print_item(stdout,st[i]); } }

int main(int argc,char**argv){
  if(argc<7){ fprintf(stderr,"usage: agFX_solve N M K FK Q OUT [MAXITEMS] [STOP] [REALSTEPS]\n"); return 1; }
  N=atoi(argv[1]); M=atoi(argv[2]); K=atoi(argv[3]); FK=atoi(argv[4]); Q=atoi(argv[5]); const char*OUT=argv[6];
  if(getenv("MC")) MC=atoi(getenv("MC"));
  if(getenv("TLIM")) TLIM=atof(getenv("TLIM"));
  T0=time(0); setvbuf(stdout,0,_IOLBF,0);
  if(getenv("CHAINMAX")) CHAINMAX=atoi(getenv("CHAINMAX"));
  u64 MAXI=argc>7? strtoull(argv[7],0,10):20000000ull; int STOP=argc>8? atoi(argv[8]):0; u64 REAL=argc>9? strtoull(argv[9],0,10):0;
  if(N+M>31||M%2||N<5||K<1||K>60||FK<1||FK>FKMAX){ fprintf(stderr,"bad params (N+M<=31, M even, N>=5)\n"); return 1; }
  bs_init(&items); icap=1<<16; IS=calloc(icap,64); parent=malloc(4*(u64)icap); prule=malloc(icap); inq=calloc(icap,1); xfl=calloc(icap,1); wcap=1<<16; work=malloc(4*wcap);
  if(REAL) real_run(REAL);
  /* INIT: A $|$ -> C $| 0 1 1 $ */
  { SideD L={0}, R={0}; R.n=1; R.e[0]=mk(1,0,alpha(2)); int n=mkkey(SC,0,&L,&R); u64 S[8]={0}; addpend(n,S,0xFFFFFFFF,R_INIT); flush(); }
  u64 done=0;
  while(whead<wtail){
    u32 id=work[whead++]; inq[id]=0; process(id); done++;
    if((done&0xFFFF)==0) fprintf(stderr,"processed %llu items %u work %llu joins %llu X08 %llu BCH2 %llu\n",(unsigned long long)done,items.cnt,(unsigned long long)(wtail-whead),(unsigned long long)njoins,(unsigned long long)nX08items,(unsigned long long)nBCH2items);
    if(items.cnt>MAXI){ printf("STOP: item limit\n"); break; }
    if((done&0xFFF)==0 && TLIM>0 && difftime(time(0),T0)>TLIM){ printf("STOP: time limit\n"); break; }
    if((STOP==1&&(nX08items||nBCH2items))||(STOP==2&&nX08items)){ printf("STOP: first X08/BCH2\n"); break; } }
  printf("PARAMS N=%d M=%d K=%d FK=%d Q=%d MC=%d\n",N,M,K,FK,Q,MC);
  printf("%s items=%u processed=%llu paths=%llu dead=%llu joins=%llu lviol=%llu aviol=%llu l4viol=%llu\n", whead<wtail?"UNFINISHED":"FIXPOINT", items.cnt,(unsigned long long)done,(unsigned long long)npaths,(unsigned long long)ndead,(unsigned long long)njoins,(unsigned long long)nlviol,(unsigned long long)naviol,(unsigned long long)nl4viol);
  printf("rules:"); for(int i=0;i<NR;i++) printf(" %s=%llu",RN[i],(unsigned long long)rcount[i]); printf("\n");
  printf("X08 items=%llu BCH2(R1) items=%llu\n",(unsigned long long)nX08items,(unsigned long long)nBCH2items);
  if(firstX08!=0xFFFFFFFF){ printf("FIRST X08 item:\n"); chain(firstX08,CHAINMAX); }
  if(firstBCH2!=0xFFFFFFFF){ printf("FIRST BCH2 item:\n"); chain(firstBCH2,CHAINMAX); }
  if(strcmp(OUT,"-")){ FILE*f=fopen(OUT,"w"); fprintf(f,"AGFX 3 %d %d %d %d %d %d\nITEMS %u\n",N,M,K,FK,Q,MC,items.cnt);
    for(u32 i=0;i<items.cnt;i++){ int kn; u8*k=bs_key(&items,i,&kn); fprintf(f,"%d %d",(inq[i]||xfl[i])?0:1,kn); for(int j=0;j<kn;j++) fprintf(f," %d",k[j]);
      for(int j=0;j<8;j++) fprintf(f," %llx",(unsigned long long)IS[i][j]); fprintf(f,"\n"); }
    fclose(f); }
  return 0; }
