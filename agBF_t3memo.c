/* agBF_t3memo.c (agent BF, 2026-12-19): memoized (pushdown-summary) acceleration of the T3 segmented map.
 * The single step stepm() is copied verbatim from agAB_seg3.c (AB: 3000 configs/seed agree with the machine).
 *
 * Acceleration (exact, no guessing): a "level-h run" starts with |R| >= h and runs until the next macro step would
 * read an R cell of index < h (cells counted from the bottom of R; reading "the stack ends here" counts as reading
 * that cell). Its behaviour depends only on (mode, R[h..top], the top items of L that it reads). Every level-h run is
 * computed by single steps that read exactly down to h, and by level-h' runs (h' > h) for steps that read less deep;
 * results are memoized in a trie keyed by (mode, R[h..top], L items read from the top, "L ends" if read).
 * L items read are snapshotted on first read (every pop or write of an L cell is preceded by a read of that cell).
 *
 *   ./_build/agBF_t3memo check SEED NVIS        : run plain stepm and the memo engine side by side; compare the
 *                                                 configuration and the macro-step count at each of the first NVIS
 *                                                 right-edge visits (AR/A0 with R empty)
 *   ./_build/agBF_t3memo resets SEED NRES [MAXNODES] : print every reset (right-edge visit whose top L item is (0,*))
 *                                                 with macro-step time (as double), m = visits in the epoch, and L
 *   ./_build/agBF_t3memo visits SEED NRES        : print every right-edge visit (L) up to NRES resets
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef unsigned long long ull;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static St L,R; static int M; static ll ACC=0;
#define TOP(s,k) ((s).v[(s).n-1-(k)])
#define PL(d,b) push(&L,2*(ll)(d)+(b))
static void push0R(void){ if(R.n) TOP(R,0)++; }
static void bump2L(void){ if(!L.n){ PL(1,0); return; } ll e=TOP(L,0); if(e&1) TOP(L,0)=e+2; else TOP(L,0)=e+4; }
static int stepm(void){
  if(M==0){
    if(L.n==0){ if(R.n==0){ PL(0,0); M=2; return 0; } if(TOP(R,0)==0) return 1; TOP(R,0)--; PL(0,0); M=2; return 0; }
    ll e=TOP(L,0), d=e>>1, b=e&1;
    if(e==0){ if(L.n==1){ M=2; return 0; }
      ll e2=TOP(L,1), d2=e2>>1, b2=e2&1;
      if(e2==0){ L.n-=2; push0R(); push(&R,0); push(&R,1); return 0; }
      if(e2==1){ L.n-=2; PL(0,0); push0R(); push(&R,0); push(&R,0); return 0; }
      if(b2==0 && d2==1){ L.n-=2; PL(0,1); PL(0,0); M=1; return 0; }
      if(b2==0){ L.n-=2; PL(d2-2,0); PL(0,0); PL(0,0); M=1; return 0; }
      L.n-=2; PL(d2-1,1); PL(0,0); PL(0,0); M=1; return 0; }
    if(e==1){ L.n--; PL(0,0); M=2; return 0; }
    if(b==0){ TOP(L,0)=0; if(R.n) TOP(R,0)+=d; ACC+=d-1; return 0; }
    TOP(L,0)=1; if(R.n) TOP(R,0)+=2*d; ACC+=d-1; return 0;
  }
  int t= (M==2);
  if(R.n==0){ if(!t){ push(&R,1); M=0; return 0; } PL(0,0); push(&R,0); M=0; return 0; }
  ll z=TOP(R,0);
  if(z==0){
    if(R.n==1){ R.n--; if(!t){ PL(0,0); M=1; } else { PL(0,1); M=1; } return 0; }
    ll z2=TOP(R,1);
    if(z2==0){
      if(R.n==2){ R.n-=2; PL(0,t); M=2; return 0; }
      ll z3=TOP(R,2); if(z3==0) return 1;
      R.n-=2; TOP(R,0)=z3-1; PL(0,t); M=2; return 0; }
    R.n--; TOP(R,0)=z2-1; PL(0,t); M=1; return 0; }
  if(z==1){ R.n--; if(!t) bump2L(); else PL(1,0); M=1; return 0; }
  TOP(R,0)=z-2; if(!t) push(&R,1); else { PL(0,0); push(&R,0); }
  M=0; return 0;
}
/* number of top cells of R / L the next stepm reads (reading "no cell k" counts as reading cell k) */
static int needR(void){
  if(M==0){
    if(L.n==0) return 1;
    ll e=TOP(L,0);
    if(e==0){ if(L.n==1) return 0; ll e2=TOP(L,1); if(e2==0||e2==1) return 1; return 0; }
    if(e==1) return 0;
    return 1;
  }
  if(R.n==0) return 1;
  ll z=TOP(R,0);
  if(z==0){ if(R.n==1) return 2; if(TOP(R,1)==0) return 3; return 2; }
  return 1;
}
static int needL(void){
  if(M==0){ if(L.n==0) return 1; if(TOP(L,0)==0) return 2; return 1; }
  if(R.n>0 && TOP(R,0)==1 && M==1) return 1;
  return 0;
}
/* ---------------- memo trie ---------------- */
typedef struct { ll key; int node; int child; } Edge;
static Edge *ht; static ull htcap=0, htn=0;
static int *nres; static int nnodes=0, nodecap=0;
typedef struct { int mode, halted; long double steps; ll *Lnew; int nL; ll *Rnew; int nR; int dL; int bot; } Res;
static Res *res; static int nres_=0, rescap=0;
static ull hsh(int node, ll key){ ull h=(ull)node*0x9E3779B97F4A7C15ULL ^ (ull)(key+7)*0xC2B2AE3D27D4EB4FULL; h^=h>>29; h*=0xBF58476D1CE4E5B9ULL; h^=h>>32; return h; }
static void htgrow(void);
static int newnode(void){ if(nnodes==nodecap){ nodecap=nodecap?2*nodecap:1<<16; nres=realloc(nres,sizeof(int)*nodecap); } nres[nnodes]=-1; return nnodes++; }
static int child(int node, ll key, int create){
  if(htn*2>=htcap) htgrow();
  ull i=hsh(node,key)&(htcap-1);
  while(ht[i].child>=0){ if(ht[i].node==node && ht[i].key==key) return ht[i].child; i=(i+1)&(htcap-1); }
  if(!create) return -1;
  int c=newnode(); ht[i].node=node; ht[i].key=key; ht[i].child=c; htn++; return c; }
static void htgrow(void){ ull oc=htcap; Edge *o=ht; htcap=oc?2*oc:1<<20; ht=malloc(sizeof(Edge)*htcap); for(ull i=0;i<htcap;i++) ht[i].child=-1; htn=0;
  for(ull i=0;i<oc;i++) if(o[i].child>=0){ ull j=hsh(o[i].node,o[i].key)&(htcap-1); while(ht[j].child>=0) j=(j+1)&(htcap-1); ht[j]=o[i]; htn++; } free(o); }
static int ROOT;
/* ---------------- frames / snapshots ---------------- */
typedef struct { ll n0, front; ll *snap; ll ns, scap; int bot; } Fr;
static Fr fr[100000]; static int nfr=0;
static void snapadd(Fr *f, ll x){ if(f->ns==f->scap){ f->scap=f->scap?2*f->scap:64; f->snap=realloc(f->snap,sizeof(ll)*f->scap);} f->snap[f->ns++]=x; }
static void readL(int k){ /* the innermost frame reads the top k cells of L */
  if(nfr==0||k==0) return; Fr *f=&fr[nfr-1]; ll lo=L.n-k;
  if(lo<f->front){ ll stop=lo<0?0:lo; for(ll i=f->front-1;i>=stop;i--) snapadd(f,L.v[i]); f->front=stop; if(lo<0) f->bot=1; } }
static long double STEPS=0; static ull NODECAP=200000000ULL; static ll MAXD=1LL<<40;
static int HALTED=0;
static long double sub(ll h);
static long double level(ll h){ long double cnt=0;
  while(!HALTED){
    int nr=needR();
    if(R.n-nr<h) return cnt;
    ll hh=R.n-nr;
    if(hh>h){ cnt+=sub(hh); continue; }
    readL(needL());
    if(stepm()){ HALTED=1; return cnt; }
    cnt+=1;
  }
  return cnt;
}
static long double sub(ll h){
  /* lookup */
  int node=child(ROOT,M,1);
  for(ll i=h;i<R.n;i++) node=child(node,R.v[i],1);
  node=child(node,-2,1);
  int kn=node; ll depth=0; int hit=-1;
  for(;;){
    if(nres[kn]>=0){ hit=nres[kn]; break; }
    if(depth<L.n){ int c=child(kn,L.v[L.n-1-depth],0); if(c<0) break; kn=c; depth++; }
    else { int c=child(kn,-1,0); if(c<0) break; if(nres[c]>=0){ hit=nres[c]; } break; }
  }
  if(hit>=0){ Res *r=&res[hit];
    readL(r->bot? (int)(L.n+1) : r->dL);
    L.n-=r->dL; for(int i=0;i<r->nL;i++) push(&L,r->Lnew[i]);
    R.n=h; for(int i=0;i<r->nR;i++) push(&R,r->Rnew[i]);
    M=r->mode; if(r->halted) HALTED=1; return r->steps; }
  /* compute */
  int m0=M; ll rn=R.n-h; ll *rkey=malloc(sizeof(ll)*(rn+1)); memcpy(rkey,R.v+h,sizeof(ll)*rn);
  Fr *f=&fr[nfr++]; f->n0=L.n; f->front=L.n; f->ns=0; f->bot=0;
  long double cnt=level(h);
  f=&fr[nfr-1];
  ll front=f->front;
  /* store */
  if(!HALTED && (ull)nnodes<NODECAP && f->ns<=MAXD && rn<=MAXD){
    int nd=child(ROOT,m0,1); for(ll i=0;i<rn;i++) nd=child(nd,rkey[i],1); nd=child(nd,-2,1);
    for(ll i=0;i<f->ns;i++) nd=child(nd,f->snap[i],1);
    if(f->bot) nd=child(nd,-1,1);
    if(nres[nd]<0){
      if(nres_==rescap){ rescap=rescap?2*rescap:1<<16; res=realloc(res,sizeof(Res)*rescap); }
      Res *r=&res[nres_]; r->mode=M; r->halted=0; r->steps=cnt; r->dL=(int)f->ns; r->bot=f->bot;
      r->nL=(int)(L.n-front); r->Lnew=malloc(sizeof(ll)*(r->nL+1)); memcpy(r->Lnew,L.v+front,sizeof(ll)*r->nL);
      r->nR=(int)(R.n-h); r->Rnew=malloc(sizeof(ll)*(r->nR+1)); memcpy(r->Rnew,R.v+h,sizeof(ll)*r->nR);
      nres[nd]=nres_++; }
  }
  free(rkey);
  /* propagate snapshot to parent */
  nfr--;
  if(nfr>0){ Fr *p=&fr[nfr-1];
    /* f->snap[k] is the original value of index f->n0-1-k */
    for(ll k=0;k<f->ns;k++){ ll idx=f->n0-1-k; if(idx<p->front){ /* indices between p->front-1 and idx are covered contiguously */
        if(idx!=p->front-1){ fprintf(stderr,"snapshot gap\n"); exit(3);} snapadd(p,f->snap[k]); p->front=idx; } }
    if(f->bot){ if(p->front!=0){ /* bottom read implies all indices read */ fprintf(stderr,"bot gap\n"); exit(3);} p->bot=1; }
  }
  return cnt;
}
static void seedit(int seed){ L.n=R.n=0; if(seed==6){ M=0; PL(0,0); push(&R,0); } else if(seed==2){ M=0; PL(0,0); PL(0,0); push(&R,0); } else { M=1; PL(0,0); } }
/* top-level: advance to the next right-edge visit (AR/A0 with R empty) */
static void nextvisit(void){
  do {
    int nr=needR();
    ll hh=R.n-nr;
    if(hh<0){ readL(needL()); if(stepm()){ HALTED=1; return; } STEPS++; }
    else STEPS+=sub(hh);
  } while(!HALTED && !(M>0 && R.n==0));
}
static void pL(void){ for(ll k=0;k<L.n;k++){ ll e=L.v[k]; if(e==0) printf(" ."); else if(e==1) printf(" t"); else if(e&1) printf(" %lldt",e>>1); else printf(" %lld",e>>1);} printf("\n"); }
int main(int c,char**v){
  if(c<4){ fprintf(stderr,"usage\n"); return 2; }
  int seed=atoi(v[2]); ll N=atoll(v[3]); if(c>4) NODECAP=strtoull(v[4],0,10);
  ROOT=newnode(); htgrow(); if(getenv("MAXD")) MAXD=atoll(getenv("MAXD"));
  if(!strcmp(v[1],"check")){
    /* plain run first: record visits */
    seedit(seed); ll nv=0; ull i=0; ll **vl=malloc(sizeof(ll*)*N); ll *vn=malloc(sizeof(ll)*N); ull *vt=malloc(sizeof(ull)*N); int *vm=malloc(sizeof(int)*N);
    if(M>0&&R.n==0){ vl[nv]=malloc(8*(L.n+1)); memcpy(vl[nv],L.v,8*L.n); vn[nv]=L.n; vt[nv]=i; vm[nv]=M; nv++; }
    while(nv<N){ if(stepm()){ printf("plain HALT\n"); break; } i++; if(M>0&&R.n==0){ vl[nv]=malloc(8*(L.n+1)); memcpy(vl[nv],L.v,8*L.n); vn[nv]=L.n; vt[nv]=i; vm[nv]=M; nv++; } }
    seedit(seed); STEPS=0; ll bad=0;
    for(ll k=0;k<nv;k++){
      if(k>0 || !(M>0&&R.n==0)) nextvisit();
      if(HALTED){ printf("memo HALT\n"); break; }
      if(STEPS!=(long double)vt[k]||M!=vm[k]||L.n!=vn[k]||memcmp(L.v,vl[k],8*L.n)){ bad++; if(bad<5) printf("MISMATCH at visit %lld: t %.0Lf vs %llu\n",k,STEPS,vt[k]); }
    }
    printf("check seed %d: %lld visits (last at macro %llu), mismatches %lld, nodes %d results %d\n",seed,nv,vt[nv-1],bad,nnodes,nres_);
    return 0; }
  int vis=!strcmp(v[1],"visits");
  seedit(seed); STEPS=0; ll nresets=0, nvis=0, maxR=0;
  if(!(M>0&&R.n==0)) nextvisit();
  while(nresets<N && !HALTED){
    nvis++;
    ll top=TOP(L,0);
    if(top==0||top==1){ nresets++; printf("RESET %lld t=%.0Lf m=%lld |L|=%lld nodes=%d L:",nresets,STEPS,nvis-1,L.n,nnodes); pL(); fflush(stdout); nvis=1; }
    else if(vis){ printf("V t=%.0Lf L:",STEPS); pL(); }
    nextvisit();
  }
  if(HALTED) printf("HALT at macro %.6Le\n",STEPS);
  return 0; }
