/* agBB_t3abs.c (agent BB, 2026-12-19): search for a strictly-locally-testable closed invariant of the T3
 * segmented map (REDUCED_TARGETS_2026-12-19.md §2.2; rules re-typed by agent AB in agAB_seg3.c from DeepMind's
 * theorem statements step_mCL_* / step_mAR_* / step_mA0_*).
 *
 * Numbers (L item values d or k, R digits z) are abstracted to classes: exact 0..C-1, and ">= C with residue r
 * mod P" (C >= 3).  +const, -const (when legal) and class+class are computed exactly on classes
 * (subtraction from a ">= C" class branches).
 * A stack (L: items (class, b) ; R: digit classes) is abstracted by its top window of at most k entries and a
 * flag "deep" (more entries below).  The LANGUAGE of a side is: all stacks whose every k-factor that does NOT end
 * at the top lies in a set A ("deep factors"), and whose bottom k-factor (if the stack has > k entries) lies in B.
 * Both sets are first learned from concrete runs of seeds 6, 2, 9 (factors ending at depth 1..3 after every macro
 * step, which catches every deep factor that ever exists) and then, with env GROW=1, enlarged by every factor the
 * abstract step forces (repeat until no growth).  So
 *   push: the old window becomes a deep factor and must be in A (else it is added, GROW);
 *   change of the top entry: no condition (the topmost factor is free);
 *   pop of a deep window: the entry y entering from below is any y with (y, w_0..w_{k-2}) in A; the stack below
 *        may be empty (then the window must be in B) or deep.
 * Abstract state = (mode, L window, L deep, R window, R deep).  The least set containing the seed and closed
 * under the abstract step is computed.  Results: HALT (a halting rule applies to some abstract state),
 * VIOLATION (without GROW: a push leaves A), or CLOSED (then the concretisation is closed under the map, contains
 * the seed, and contains no halting configuration -- relative to the map, which is DeepMind's unchecked statement).
 * Never got CLOSED (AGBB_2026-12-19.md §4).
 *
 *   ./_build/agBB_t3abs SEED C P KL KR NLEARN        (learn A from NLEARN concrete macro steps of each seed 6,2,9)
 * env WITNESS=1 prints the abstract path to the failure. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
static int C, P, NC, KL, KR, SEED;
/* ---------- concrete map (verbatim logic of agAB_seg3.c stepm) ---------- */
typedef struct { ll *v; ll n, cap; } St;
static void cpush(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); } s->v[s->n++]=x; }
static St cL,cR; static int cM;
#define CTOP(s,k) ((s).v[(s).n-1-(k)])
#define CPL(d,b) cpush(&cL,2*(ll)(d)+(b))
static void cpush0R(void){ if(cR.n) CTOP(cR,0)++; }
static void cbump2L(void){ if(!cL.n){ CPL(1,0); return; } ll e=CTOP(cL,0); if(e&1) CTOP(cL,0)=e+2; else CTOP(cL,0)=e+4; }
static int cstep(void){
  if(cM==0){
    if(cL.n==0){ if(cR.n==0){ CPL(0,0); cM=2; return 0; } if(CTOP(cR,0)==0) return 1; CTOP(cR,0)--; CPL(0,0); cM=2; return 0; }
    ll e=CTOP(cL,0), d=e>>1, b=e&1;
    if(e==0){ if(cL.n==1){ cM=2; return 0; }
      ll e2=CTOP(cL,1), d2=e2>>1, b2=e2&1;
      if(e2==0){ cL.n-=2; cpush0R(); cpush(&cR,0); cpush(&cR,1); return 0; }
      if(e2==1){ cL.n-=2; CPL(0,0); cpush0R(); cpush(&cR,0); cpush(&cR,0); return 0; }
      if(b2==0 && d2==1){ cL.n-=2; CPL(0,1); CPL(0,0); cM=1; return 0; }
      if(b2==0){ cL.n-=2; CPL(d2-2,0); CPL(0,0); CPL(0,0); cM=1; return 0; }
      cL.n-=2; CPL(d2-1,1); CPL(0,0); CPL(0,0); cM=1; return 0; }
    if(e==1){ cL.n--; CPL(0,0); cM=2; return 0; }
    if(b==0){ CTOP(cL,0)=0; if(cR.n) CTOP(cR,0)+=d; return 0; }
    CTOP(cL,0)=1; if(cR.n) CTOP(cR,0)+=2*d; return 0;
  }
  int t=(cM==2);
  if(cR.n==0){ if(!t){ cpush(&cR,1); cM=0; return 0; } CPL(0,0); cpush(&cR,0); cM=0; return 0; }
  ll z=CTOP(cR,0);
  if(z==0){
    if(cR.n==1){ cR.n--; if(!t){ CPL(0,0); cM=1; } else { CPL(0,1); cM=1; } return 0; }
    ll z2=CTOP(cR,1);
    if(z2==0){
      if(cR.n==2){ cR.n-=2; CPL(0,t); cM=2; return 0; }
      ll z3=CTOP(cR,2); if(z3==0) return 1;
      cR.n-=2; CTOP(cR,0)=z3-1; CPL(0,t); cM=2; return 0; }
    cR.n--; CTOP(cR,0)=z2-1; CPL(0,t); cM=1; return 0; }
  if(z==1){ cR.n--; if(!t) cbump2L(); else CPL(1,0); cM=1; return 0; }
  CTOP(cR,0)=z-2; if(!t) cpush(&cR,1); else { CPL(0,0); cpush(&cR,0); }
  cM=0; return 0;
}
static void cseed(int s){ cL.n=cR.n=0; if(s==6){ cM=0; CPL(0,0); cpush(&cR,0);} else if(s==2){ cM=0; CPL(0,0); CPL(0,0); cpush(&cR,0);} else { cM=1; CPL(0,0);} }
/* ---------- classes ---------- */
static int ncls(ll v){ return v<C ? (int)v : C + (int)(v % P); }
static int cadd(int c, int k){ if(c<C){ return ncls(c+k); } return C + (c-C+k)%P; }
static int caddc(int a, int b){ if(a<C && b<C) return ncls(a+b); int ra= a<C? a%P : a-C, rb= b<C? b%P : b-C; return C + (ra+rb)%P; }
/* subtract k from class c (value >= k assumed); out[] gets the possible classes */
static int csub(int c, int k, int *out){ if(c<C){ out[0]=c-k; return 1; } int r=c-C, n=0; for(int v=C-k; v<C; v++) if(v>=0 && ((v%P)+P)%P==((r-k)%P+P)%P) out[n++]=v; out[n++]=C+((r-k)%P+P)%P; return n; }
static int cge(int c, int k){ return c>=C || c>=k; }  /* value >= k for sure? (only used when C>k) */
/* L entry class: b*NC + numclass */
/* ---------- allowed factor sets (hash of k-factors) ---------- */
typedef struct { uint64_t *k; size_t cap, n; } HS;
static int hs_has(HS*h, uint64_t x){ if(!h->cap) return 0; size_t i=(x*0x9E3779B97F4A7C15ULL)>>(64-__builtin_ctzll(h->cap)); while(h->k[i]){ if(h->k[i]==x) return 1; i=(i+1)&(h->cap-1);} return 0; }
static int hs_add(HS*h, uint64_t x){ if(h->n*2>=h->cap){ size_t oc=h->cap; uint64_t*ok=h->k; h->cap=oc?oc*2:1024; h->k=calloc(h->cap,8); h->n=0; for(size_t j=0;j<oc;j++) if(ok[j]) hs_add(h,ok[j]); free(ok);} size_t i=(x*0x9E3779B97F4A7C15ULL)>>(64-__builtin_ctzll(h->cap)); while(h->k[i]){ if(h->k[i]==x) return 0; i=(i+1)&(h->cap-1);} h->k[i]=x; h->n++; return 1; }
static HS AL, AR_, BL, BR;   /* A: deep k-factors; B: bottom k-factors of stacks with > k entries */
/* factor encoding: entries bottom..top, each +1, base 64 */
static uint64_t fenc(const int *w, int n){ uint64_t x=0; for(int i=0;i<n;i++) x=x*64+(uint64_t)(w[i]+1); return x; }
static int Lcls(ll e){ return (int)(e&1)*NC + ncls(e>>1); }
static void learn_top(void){   /* record the k-factors ending at depth 1, 2, 3 (deep factors; <= 3 pushes per macro step) */
  int w[16];
  for(int dep=1;dep<=3;dep++){
    if(cL.n>=KL+dep){ for(int i=0;i<KL;i++) w[i]=Lcls(cL.v[cL.n-dep-KL+i]); hs_add(&AL,fenc(w,KL)); }
    if(cR.n>=KR+dep){ for(int i=0;i<KR;i++) w[i]=ncls(cR.v[cR.n-dep-KR+i]); hs_add(&AR_,fenc(w,KR)); } }
  if(cL.n>KL){ for(int i=0;i<KL;i++) w[i]=Lcls(cL.v[i]); hs_add(&BL,fenc(w,KL)); }
  if(cR.n>KR){ for(int i=0;i<KR;i++) w[i]=ncls(cR.v[i]); hs_add(&BR,fenc(w,KR)); }
}
/* ---------- abstract states ---------- */
typedef struct { int8_t m, ln, ld, rn, rd; int8_t l[12], r[12]; } AS;
static int okL(const AS*s){ if(s->ln<KL) return 1; int w[16]; for(int i=0;i<KL;i++) w[i]=s->l[i]; return hs_has(&AL,fenc(w,KL)); }
static int okBL(const AS*s){ if(s->ln<KL) return 1; int w[16]; for(int i=0;i<KL;i++) w[i]=s->l[i]; return hs_has(&BL,fenc(w,KL)); }
static int okBR(const AS*s){ if(s->rn<KR) return 1; int w[16]; for(int i=0;i<KR;i++) w[i]=s->r[i]; return hs_has(&BR,fenc(w,KR)); }
static int okR(const AS*s){ if(s->rn<KR) return 1; int w[16]; for(int i=0;i<KR;i++) w[i]=s->r[i]; return hs_has(&AR_,fenc(w,KR)); }
/* windows stored bottom..top: l[0..ln-1], top = l[ln-1] */
static int violation=0; static char vwhy[256]; static int grew=0; static int GROW=0;
static void growL(AS*s){ int w[16]; for(int i=0;i<KL;i++) w[i]=s->l[i]; hs_add(&AL,fenc(w,KL)); grew=1; }
static void growR(AS*s){ int w[16]; for(int i=0;i<KR;i++) w[i]=s->r[i]; hs_add(&AR_,fenc(w,KR)); grew=1; }
static void growBL(AS*s){ int w[16]; for(int i=0;i<KL;i++) w[i]=s->l[i]; hs_add(&BL,fenc(w,KL)); grew=1; }
static void growBR(AS*s){ int w[16]; for(int i=0;i<KR;i++) w[i]=s->r[i]; hs_add(&BR,fenc(w,KR)); grew=1; }
static void pushL(AS*s,int x){ int chk=0; if(s->ln<KL){ s->l[s->ln++]=x; } else { if(!s->ld && !okBL(s)) growBL(s); chk=!okL(s); if(chk&&GROW){ growL(s); chk=0; } memmove(s->l,s->l+1,KL-1); s->l[KL-1]=x; s->ld=1; } if(chk){ if(GROW) growL(s); else { violation=1; snprintf(vwhy,256,"L push %d leaves A_L",x);} } }
static void pushR(AS*s,int x){ int chk=0; if(s->rn<KR){ s->r[s->rn++]=x; } else { if(!s->rd && !okBR(s)) growBR(s); chk=!okR(s); if(chk&&GROW){ growR(s); chk=0; } memmove(s->r,s->r+1,KR-1); s->r[KR-1]=x; s->rd=1; } if(chk){ if(GROW) growR(s); else { violation=1; snprintf(vwhy,256,"R push %d leaves A_R",x);} } }
static void setL(AS*s,int x){ s->l[s->ln-1]=x; }
static void setR(AS*s,int x){ s->r[s->rn-1]=x; }
/* pops: produce all successors */
static int popL(const AS*s, AS*out){ int n=0;
  if(!s->ld){ out[0]=*s; out[0].ln--; return 1; }
  int NLc=2*NC; int w[16]; for(int y=0;y<NLc;y++){ w[0]=y; for(int i=0;i<KL-1;i++) w[i+1]=s->l[i]; if(!hs_has(&AL,fenc(w,KL))) continue;
    for(int dd=0; dd<2; dd++){ AS t=*s; memmove(t.l+1,t.l,KL-1); t.l[0]=y; t.ld=dd; if(!dd && !okBL(&t)) continue; out[n++]=t; } }
  return n; }
static int popR(const AS*s, AS*out){ int n=0;
  if(!s->rd){ out[0]=*s; out[0].rn--; return 1; }
  int w[16]; for(int y=0;y<NC;y++){ w[0]=y; for(int i=0;i<KR-1;i++) w[i+1]=s->r[i]; if(!hs_has(&AR_,fenc(w,KR))) continue;
    for(int dd=0; dd<2; dd++){ AS t=*s; memmove(t.r+1,t.r,KR-1); t.r[0]=y; t.rd=dd; if(!dd && !okBR(&t)) continue; out[n++]=t; } }
  return n; }
/* ---------- state set ---------- */
static uint64_t akey(const AS*s){ /* pack into 128 bits -> hash to 64 (store full in table) */ return 0; }
typedef struct { AS *v; size_t n, cap; int *par; char **why; } Q;
static Q q; static AS *tab; static size_t tcap; static int32_t *tidx;
static uint64_t ah(const AS*s){ uint64_t h=1469598103934665603ULL; const unsigned char*p=(const unsigned char*)s; for(size_t i=0;i<sizeof(AS);i++){ h^=p[i]; h*=1099511628211ULL;} return h; }
static int cur=-1; static const char*curwhy="";
static void norm(AS*s){ for(int i=s->ln;i<12;i++) s->l[i]=0; for(int i=s->rn;i<12;i++) s->r[i]=0; }
static void add(AS s){
  norm(&s);
  if(q.n*2>=tcap){ size_t oc=tcap; tcap=oc?oc*2:1<<16; free(tidx); tidx=malloc(tcap*sizeof(int32_t)); memset(tidx,-1,tcap*sizeof(int32_t));
    for(size_t j=0;j<q.n;j++){ size_t i=ah(&q.v[j])&(tcap-1); while(tidx[i]>=0) i=(i+1)&(tcap-1); tidx[i]=j; } }
  size_t i=ah(&s)&(tcap-1); while(tidx[i]>=0){ if(!memcmp(&q.v[tidx[i]],&s,sizeof(AS))) return; i=(i+1)&(tcap-1); }
  if(q.n==q.cap){ q.cap=q.cap?q.cap*2:1<<16; q.v=realloc(q.v,q.cap*sizeof(AS)); q.par=realloc(q.par,q.cap*sizeof(int)); q.why=realloc(q.why,q.cap*sizeof(char*)); }
  q.v[q.n]=s; q.par[q.n]=cur; q.why[q.n]=(char*)curwhy; tidx[i]=q.n; q.n++;
}
static int halted=0; static char hwhy[256];
static void emit(AS s,const char*w){ curwhy=w; if(violation){ return; } add(s); }
static void showAS(const AS*s){ const char*mn[3]={"CL","AR","A0"}; printf("%s L[%s", mn[s->m], s->ld?"..":"|"); for(int i=0;i<s->ln;i++){ int c=s->l[i]; int b=c/NC, v=c%NC; if(v<C) printf(" %d%c",v,b?'t':'f'); else printf(" >=%d~%d%c",C,v-C,b?'t':'f'); } printf(" ] R[%s",s->rd?"..":"|"); for(int i=0;i<s->rn;i++){ int v=s->r[i]; if(v<C) printf(" %d",v); else printf(" >=%d~%d",C,v-C);} printf(" ]"); }
static void succ(const AS*s){
  AS a[512], b[512*64]; int na, nb;
  int m=s->m;
  if(m==0){
    if(s->ln==0){
      if(s->rn==0){ AS t=*s; pushL(&t,0); t.m=2; emit(t,"CL nil nil"); return; }
      int z=s->r[s->rn-1]; if(z==0){ halted=1; snprintf(hwhy,256,"CL L=[] R head 0"); return; }
      int o[8]; int no=csub(z,1,o); for(int j=0;j<no;j++){ AS t=*s; setR(&t,o[j]); pushL(&t,0); t.m=2; emit(t,"CL nil succ"); } return; }
    int e=s->l[s->ln-1], bb=e/NC, v=e%NC;
    if(bb==0 && v==0){
      if(s->ln==1 && !s->ld){ AS t=*s; t.m=2; emit(t,"CL [0f]"); return; }
      na=popL(s,a);
      for(int i=0;i<na;i++){ if(a[i].ln==0) { AS t=*s; t.m=2; emit(t,"CL [0f]"); continue; }   /* cannot happen: ld implies more */
        int e2=a[i].l[a[i].ln-1], b2=e2/NC, v2=e2%NC;
        nb=popL(&a[i],b);
        for(int j=0;j<nb;j++){ AS t=b[j];
          if(b2==0 && v2==0){ if(t.rn) { AS u=t; int o=cadd(u.r[u.rn-1],1); setR(&u,o); t=u; } pushR(&t,0); pushR(&t,1); emit(t,"CL 0f 0f"); }
          else if(b2==1 && v2==0){ pushL(&t,0); if(t.rn){ setR(&t,cadd(t.r[t.rn-1],1)); } pushR(&t,0); pushR(&t,0); emit(t,"CL 0f 0t"); }
          else if(b2==0 && v2==1){ pushL(&t,NC+0); pushL(&t,0); t.m=1; emit(t,"CL 0f 1f"); }
          else if(b2==0){ int o[8]; int no=csub(v2,2,o); for(int k=0;k<no;k++){ AS u=t; pushL(&u,o[k]); pushL(&u,0); pushL(&u,0); u.m=1; emit(u,"CL 0f d+2f"); } }
          else { int o[8]; int no=csub(v2,1,o); for(int k=0;k<no;k++){ AS u=t; pushL(&u,NC+o[k]); pushL(&u,0); pushL(&u,0); u.m=1; emit(u,"CL 0f k+1t"); } }
        } }
      return; }
    if(bb==1 && v==0){ na=popL(s,a); for(int i=0;i<na;i++){ AS t=a[i]; pushL(&t,0); t.m=2; emit(t,"CL 0t"); } return; }
    if(bb==0){ AS t=*s; setL(&t,0); if(t.rn) setR(&t,caddc(t.r[t.rn-1],v)); emit(t,"CL d+1 f (accelerated)"); return; }
    { AS t=*s; setL(&t,NC+0); if(t.rn) setR(&t,caddc(t.r[t.rn-1],caddc(v,v))); emit(t,"CL k+1 t (accelerated)"); return; }
  }
  int tt=(m==2);
  if(s->rn==0){ AS t=*s; if(!tt){ pushR(&t,1); t.m=0; emit(t,"AR nil"); } else { pushL(&t,0); pushR(&t,0); t.m=0; emit(t,"A0 nil"); } return; }
  int z=s->r[s->rn-1];
  if(z==0){
    if(s->rn==1 && !s->rd){ AS t=*s; t.rn=0; pushL(&t, tt?NC+0:0); t.m=1; emit(t,"A 0 nil"); return; }
    na=popR(s,a);
    for(int i=0;i<na;i++){ int z2=a[i].r[a[i].rn-1];
      if(z2==0){
        if(a[i].rn==1 && !a[i].rd){ AS t=a[i]; t.rn=0; pushL(&t, tt?NC:0); t.m=2; emit(t,"A 0 0 nil"); continue; }
        nb=popR(&a[i],b);
        for(int j=0;j<nb;j++){ int z3=b[j].r[b[j].rn-1]; if(z3==0){ halted=1; snprintf(hwhy,256,"%s reads 0 0 0", tt?"A0":"AR"); return; }
          int o[8]; int no=csub(z3,1,o); for(int k=0;k<no;k++){ AS t=b[j]; setR(&t,o[k]); pushL(&t, tt?NC:0); t.m=2; emit(t,"A 0 0 z+1"); } }
      } else { int o[8]; int no=csub(z2,1,o); for(int k=0;k<no;k++){ AS t=a[i]; setR(&t,o[k]); pushL(&t, tt?NC:0); t.m=1; emit(t,"A 0 z+1"); } }
    }
    return; }
  if(z==1){ na=popR(s,a); for(int i=0;i<na;i++){ AS t=a[i];
      if(!tt){ if(t.ln==0) pushL(&t,1); else { int e=t.l[t.ln-1]; int b2=e/NC, v2=e%NC; setL(&t, b2? NC+cadd(v2,1) : cadd(v2,2)); } }
      else pushL(&t,1);
      t.m=1; emit(t,"A 1"); } return; }
  { int o[8]; int no=csub(z,2,o); for(int k=0;k<no;k++){ AS t=*s; setR(&t,o[k]); if(!tt) pushR(&t,1); else { pushL(&t,0); pushR(&t,0); } t.m=0; emit(t,"A z+2"); } }
}
int main(int argc,char**argv){
  if(argc<7){ fprintf(stderr,"usage\n"); return 2; }
  SEED=atoi(argv[1]); C=atoi(argv[2]); P=atoi(argv[3]); KL=atoi(argv[4]); KR=atoi(argv[5]); ll NLEARN=atoll(argv[6]);
  NC=C+P; if(KL>12||KR>12||2*NC>62||C<3){ fprintf(stderr,"bad params\n"); return 2; }
  int seeds[3]={6,2,9};
  for(int si=0;si<3;si++){ cseed(seeds[si]); learn_top(); for(ll i=0;i<NLEARN;i++){ if(cstep()){ printf("concrete HALT\n"); return 1;} learn_top(); } }
  printf("learned |A_L|=%zu |A_R|=%zu |B_L|=%zu |B_R|=%zu\n",AL.n,AR_.n,BL.n,BR.n);
  /* seed abstract state */
  AS s; memset(&s,0,sizeof s);
  if(SEED==6){ s.m=0; pushL(&s,0); pushR(&s,0); } else if(SEED==2){ s.m=0; pushL(&s,0); pushL(&s,0); pushR(&s,0); } else { s.m=1; pushL(&s,0); }
  if(violation){ printf("seed violates\n"); return 1; }
  GROW = getenv("GROW") ? 1 : 0;
  for(int pass=1;;pass++){
  q.n=0; if(tidx) memset(tidx,-1,tcap*sizeof(int32_t)); grew=0;
  cur=-1; curwhy="seed"; add(s);
  for(size_t i=0;i<q.n;i++){ cur=(int)i; AS x=q.v[i]; succ(&x);
    if(halted||violation){ printf("%s: %s at abstract state #%zu (explored %zu, pass %d, |A_L|=%zu |A_R|=%zu)\n", halted?"HALT":"VIOLATION", halted?hwhy:vwhy, i, q.n, pass, AL.n, AR_.n);
      if(getenv("WITNESS")){ int k=(int)i; static int path[1000000]; int np=0; while(k>=0 && np<1000000){ path[np++]=k; k=q.par[k]; }
        for(int j=np-1;j>=0;j--){ printf("  %-26s ", q.why[path[j]]); showAS(&q.v[path[j]]); printf("\n"); } }
      return 1; }
    if(q.n>50000000){ printf("TOOBIG\n"); return 1; } }
  printf("pass %d: %zu states, |A_L|=%zu |A_R|=%zu grew=%d\n", pass, q.n, AL.n, AR_.n, grew); fflush(stdout);
  if(!grew) break; }
  printf("CLOSED: %zu abstract states (seed %d, C=%d P=%d KL=%d KR=%d)\n", q.n, SEED, C, P, KL, KR);
  return 0;
}
