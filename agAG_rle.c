/* agAG_rle.c (agent AG, 2026-12-19): the T1 system of machines #1/#2 on a RUN-LENGTH representation of L, with exact
 * accelerations (each one is a repetition of a single T1 rule of agAB_seg1.c / agAF_chain.c `stepm`):
 *   DL, L = 0 1^n W (n >= 1), R nonempty:  n times D2d  ->  L = 0 W, R top += n
 *   CR, R = d::R' (d >= 1), after one C4 step L = 0 X:  d-1 more C4  ->  L = 0 1^(d-1) X (the 0 becomes 1), R top = 0
 *   C3 / D4 with c: 1^c pushed as one run.
 * Every other step is one T1 rule.  Macro steps are counted exactly (accelerated steps count n).
 * Checks at every step the exceptions of AGAC Lemma K:  K-a (CR, L top (3,0), R = 0::c::R', c >= 1),  K-b (DL, L top (1,0,2,0)),
 * K-c (DL, L top (5,0)), and the halting form (DL, L top (0,0,0)).
 * Modes:
 *   check  N seed : runs N macro steps with this simulator and with the plain stepm side by side and compares L, R, mode at every
 *                   round start (DL entry); prints mismatches (0 expected).
 *   tail   ROUNDS seed : (env INIT="digits top first": start from DL(L,[1]) instead) runs ROUNDS rounds, prints the bottom part of L (from the first non-standard segment, as agAG_tail2.c) whenever
 *                   it changes, with the round number, exact macro step and the number of standard segments above.
 *   gram KMAX ROUNDS : closure test of the hierarchical grammar H (AGAG_2026-12-19.md 4) on small instances: every L (k >= 1) =
 *                   0 g_1 0 g_2 ... 0 g_k s_1 1^h_2 s_2 ... 1^h_m s_m beta  (top first; g = 1^a X 1^b, a in 0..2, X in {2,4}, b in 1..2;
 *                   s in {3, "2 0", "0 2"}; h in 1..2; beta in {"", 2, "0 2", 3, 0, "0 3", "3 2", "2 0 2"}; k, m <= KMAX), with r = 1,
 *                   is run ROUNDS rounds; counts instances that reach an exception or the halting form, prints the first few.
 *   cc -O2 -o _build/agAG_rle agAG_rle.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
/* ---------- plain reference (copied from agAF_chain.c) ---------- */
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static St L,R; static int M;
#define TOP(s,k) ((s).v[(s).n-1-(k)])
static void push0L(void){ if(L.n) TOP(L,0)++; }
static void incR(void){ if(R.n) TOP(R,0)++; else push(&R,0); }
static int ev;
static int stepm(void){ ev=0;
  if(M==0){
    if(R.n==0){ push(&R,0); M=1; ev=1; return 0; }
    ll d=TOP(R,0);
    if(d==0){ if(R.n==1){ TOP(R,0)=1; M=1; ev=2; return 0; }
      R.n--; ll c=TOP(R,0); R.n--; for(ll k=0;k<c;k++) push(&L,1); push0L(); push0L(); M=0; return 0; }
    TOP(R,0)=d-1; push0L(); push(&L,0); M=0; return 0;
  }
  if(L.n==0){ push(&L,1); M=0; return 0; }
  ll a=TOP(L,0);
  if(a==0){
    if(L.n==1){ L.n--; incR(); return 0; }
    ll b=TOP(L,1);
    if(b==0){ if(L.n==2){ L.n-=2; incR(); push(&R,0); return 0; }
      ll z=TOP(L,2); if(z==0) return 1;
      L.n-=2; TOP(L,0)=z-1; incR(); push(&R,0); return 0; }
    L.n-=1; TOP(L,0)=b-1; incR(); return 0;
  }
  if(a==1){
    if(L.n==1){ L.n--; push(&R,1); return 0; }
    ll b=TOP(L,1);
    if(b==0){ L.n-=2; push0L(); push(&L,0);
      if(R.n==0){ push(&R,1); return 0; }
      ll c=TOP(R,0); R.n--; for(ll k=0;k<c;k++) push(&L,1); push0L(); push0L(); M=0; return 0; }
    L.n-=1; TOP(L,0)=b-1; push(&R,1); return 0;
  }
  TOP(L,0)=a-2; push(&L,1); M=0; return 0;
}
/* ---------- run-length simulator ---------- */
typedef struct { ll v, c; } Run;           /* c copies of digit v; only v == 1 has c > 1 */
static Run *Q; static ll qn, qcap;         /* Q[qn-1] is the top */
static ll *S; static ll sn, scap;           /* R (top = S[sn-1]) */
static int QM;                              /* 0 = CR, 1 = DL */
static ll QL;                               /* number of digits in L */
static void qgrow(void){ if(qn>=qcap){ qcap=qcap?2*qcap:1024; Q=realloc(Q,qcap*sizeof(Run)); if(!Q){fprintf(stderr,"oom\n");exit(2);} } }
static void spush(ll x){ if(sn>=scap){ scap=scap?2*scap:1024; S=realloc(S,scap*sizeof(ll)); if(!S){fprintf(stderr,"oom\n");exit(2);} } S[sn++]=x; }
static void qpush(ll v, ll c){ if(c<=0) return; QL+=c; if(v==1 && qn && Q[qn-1].v==1){ Q[qn-1].c+=c; return; }
  if(v!=1){ for(ll k=0;k<c;k++){ qgrow(); Q[qn].v=v; Q[qn].c=1; qn++; } return; } qgrow(); Q[qn].v=1; Q[qn].c=c; qn++; }
static ll qpop(void){ ll v=Q[qn-1].v; if(--Q[qn-1].c==0) qn--; QL--; return v; }
static ll qget(int k){ /* k-th digit from the top, -1 if none */ ll i=qn-1; while(i>=0){ if(k<Q[i].c) return Q[i].v; k-=Q[i].c; i--; } return -1; }
static void qinc(void){ if(QL==0) return; ll v=qpop(); qpush(v+1,1); }
static void sinc(void){ if(sn) S[sn-1]++; else spush(0); }
static ll steps; static int qev; static ll Ka,Kb,Kc;
static int qstep(void){ qev=0;
  if(QM==0){
    if(sn==0){ spush(0); QM=1; qev=1; steps++; return 0; }
    ll d=S[sn-1];
    if(d==0){ if(sn==1){ S[0]=1; QM=1; qev=2; steps++; return 0; }
      ll c=S[sn-2];
      if(c>=1 && QL>=2 && qget(0)==3 && qget(1)==0) Ka++;
      sn-=2; qpush(1,c); qinc(); qinc(); steps++; return 0; }
    /* one C4 */
    S[sn-1]=d-1; qinc(); qpush(0,1); steps++;
    ll e=S[sn-1]; if(e>=1){ /* e more C4 on L = 0 X: L = 0 1^e X */ qpop(); qpush(1,e); qpush(0,1); S[sn-1]=0; steps+=e; }
    return 0;
  }
  if(QL==0){ qpush(1,1); QM=0; steps++; return 0; }
  ll a=qget(0);
  if(a==0){
    if(QL==1){ qpop(); sinc(); steps++; return 0; }
    ll b=qget(1);
    if(b==0){ if(QL==2){ qpop(); qpop(); sinc(); spush(0); steps++; return 0; }
      ll z=qget(2); if(z==0) return 1;
      qpop(); qpop(); qpop(); qpush(z-1,1); sinc(); spush(0); steps++; return 0; }
    if(b==1 && sn>0){ /* accelerate: eat the run of 1s below the 0 */
      qpop(); ll n=Q[qn-1].c; qn--; QL-=n; qpush(0,1); S[sn-1]+=n; steps+=n; return 0; }
    qpop(); qpop(); qpush(b-1,1); sinc(); steps++; return 0;   /* D2d */
  }
  if(a==1){
    if(QL==1){ qpop(); spush(1); steps++; return 0; }
    ll b=qget(1);
    if(b==0){
      if(QL>=4 && qget(2)==2 && qget(3)==0) Kb++;
      qpop(); qpop(); qinc(); qpush(0,1);
      if(sn==0){ spush(1); steps++; return 0; }
      ll c=S[sn-1]; sn--; qpush(1,c); qinc(); qinc(); QM=0; steps++; return 0; }
    qpop(); qpop(); qpush(b-1,1); spush(1); steps++; return 0;
  }
  if(a==5 && QL>=2 && qget(1)==0) Kc++;
  qpop(); qpush(a-2,1); qpush(1,1); QM=0; steps++; return 0;
}
static void qinit(int seed){ qn=0; sn=0; QL=0; QM=0; steps=0; if(seed==5) qpush(1,1); else { qpush(0,1); qpush(0,1); } }
static int same(void){ /* compare Q,S,QM with L,R,M */
  if(QM!=M || sn!=R.n || QL!=L.n) return 0;
  for(ll i=0;i<sn;i++) if(S[i]!=R.v[i]) return 0;
  ll p=0; for(ll i=0;i<qn;i++) for(ll k=0;k<Q[i].c;k++){ if(L.v[p]!=Q[i].v) return 0; p++; }
  return 1; }
/* ---------- tail extraction on Q ---------- */
static char cur[1<<16], prv[1<<16]; static ll nstd;
/* digit stream top-first: iterate runs from qn-1 down */
static void tailstr(char *out){
  /* expand the top part into a small token list: (v,c) runs top first, already in Q */
  ll i=qn-1; ll off=0; /* position inside run i: digits consumed */
  #define CURV (Q[i].v)
  /* skip the top digit */
  if(i<0){ out[0]=0; nstd=0; return; }
  /* consume one digit */
  #define CONS1() do{ off++; if(off>=Q[i].c){ i--; off=0; } }while(0)
  CONS1();
  /* skip to the first 0 */
  while(i>=0 && CURV!=0) { if(CURV==1){ i--; off=0; } else CONS1(); }
  nstd=0;
  for(;;){ if(i<0) break; ll si=i, soff=off; /* at a 0 */
    ll j=i, jo=off; /* move past the 0 */
    jo++; if(jo>=Q[j].c){ j--; jo=0; }
    ll a=0; if(j>=0 && Q[j].v==1){ a=Q[j].c-jo; j--; jo=0; }
    if(j<0) break; ll X=Q[j].v; if(X!=2&&X!=4) break; jo++; if(jo>=Q[j].c){ j--; jo=0; }
    ll b=0; if(j>=0 && Q[j].v==1){ b=Q[j].c-jo; j--; jo=0; }
    if(b<1||j<0||Q[j].v!=0) break;
    nstd++; i=j; off=jo; (void)si; (void)soff; (void)a; }
  char *o=out; *o=0;
  for(;i>=0;){ if(Q[i].v==1){ o+=sprintf(o," 1^%lld",Q[i].c-off); } else { for(ll k=off;k<Q[i].c;k++) o+=sprintf(o," %lld",Q[i].v); } i--; off=0; if(o-out>60000) break; }
}
int main(int argc,char**argv){
  if(argc<4){ fprintf(stderr,"usage: check N seed | tail ROUNDS seed\n"); return 1; }
  ll N=atoll(argv[2]); int seed=atoi(argv[3]);
  if(!strcmp(argv[1],"check")){
    M=0; L.n=R.n=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
    qinit(seed); ll rounds=0, mism=0, plain=0;
    for(;;){ /* advance plain to next round start */
      int h=0; while(plain<N){ if(stepm()){ h=1; break; } plain++; if(ev) break; } if(h){ printf("plain HALT\n"); break; } if(plain>=N) break;
      int hq=0; for(;;){ if(qstep()){ hq=1; break; } if(qev) break; } if(hq){ printf("rle HALT\n"); break; }
      rounds++; if(!same() || steps!=plain){ mism++; if(mism<5) printf("mismatch at round %lld (steps %lld vs %lld)\n",rounds,steps,plain); }
    }
    printf("check seed %d: %lld macro steps, %lld round starts compared, mismatches %lld; exceptions K-a %lld K-b %lld K-c %lld\n",seed,plain,rounds,mism,Ka,Kb,Kc);
    return 0;
  }
  if(!strcmp(argv[1],"tail")){
    qinit(seed); ll rounds=0; prv[0]=0;
    if(getenv("INIT")){ /* INIT="d d d ..." top first: start from DL(L,[1]) */ const char *p=getenv("INIT"); int dg[4096]; int nd=0; while(*p){ if(*p>='0'&&*p<='9') dg[nd++]=*p-'0'; p++; } qn=0; QL=0; sn=0; for(int i=nd-1;i>=0;i--) qpush(dg[i],1); spush(1); QM=1; }
    while(rounds<N){ if(qstep()){ printf("HALT at round %lld step %lld\n",rounds,steps); return 0; }
      if(qev){ rounds++; tailstr(cur); if(strcmp(cur,prv)){ printf("%lld t=%lld r=%d n=%lld runs=%lld std=%lld :%s\n",rounds,steps,qev-1,QL,qn,nstd,cur); fflush(stdout); strcpy(prv,cur);} } }
    printf("END rounds %lld steps %lld |L| %lld runs %lld; exceptions K-a %lld K-b %lld K-c %lld\n",rounds,steps,QL,qn,Ka,Kb,Kc);
    return 0;
  }
  if(!strcmp(argv[1],"gram")){
    int KM=(int)N; ll RD=atoll(argv[3]); int haltonly=getenv("HALTONLY")!=NULL;  /* HALTONLY=1: count only halting */
    static const char *betas[]={"","2","02","3","0","03","32","202"}; static const char *ss[]={"3","20","02"};
    ll inst=0,bad=0; int dig[256]; 
    for(int k=1;k<=KM;k++) for(int m=0;m<=KM;m++){
      ll ng=1; for(int i=0;i<k;i++) ng*=12; ll nt=1; for(int j=0;j<m;j++) nt*=3; for(int j=1;j<m;j++) nt*=2; nt*=8;
      for(ll gi=0;gi<ng;gi++) for(ll ti=0;ti<nt;ti++){
        int nd=0; dig[nd++]=0; ll x=gi;
        for(int i=0;i<k;i++){ int c=x%12; x/=12; int a=c%3, X=(c/3)%2?4:2, b=1+c/6; if(i>0) dig[nd++]=0; for(int t=0;t<a;t++) dig[nd++]=1; dig[nd++]=X; for(int t=0;t<b;t++) dig[nd++]=1; }
        ll y=ti; for(int j=0;j<m;j++){ if(j>0){ int h=1+y%2; y/=2; for(int t=0;t<h;t++) dig[nd++]=1; } const char *z=ss[y%3]; y/=3; for(const char*p=z;*p;p++) dig[nd++]=*p-'0'; }
        const char *bz=betas[y%8]; for(const char*p=bz;*p;p++) dig[nd++]=*p-'0';
        /* set up DL(L,[1]) */
        qn=0; sn=0; QL=0; steps=0; for(int i=nd-1;i>=0;i--) qpush(dig[i],1); spush(1); QM=1; Ka=Kb=Kc=0;
        inst++; ll rd=0; int halt=0;
        while(rd<RD){ if(qstep()){ halt=1; break; } if(qev) rd++; if(!haltonly && (Ka||Kb||Kc)) break; if(QL>100000) break; }
        if(halt||(!haltonly && (Ka||Kb||Kc))){ bad++; if(bad<=12){ printf("bad (%s%s%s%s at round %lld):",halt?"HALT ":"",Ka?"K-a ":"",Kb?"K-b ":"",Kc?"K-c ":"",rd); for(int i=0;i<nd;i++) printf(" %d",dig[i]); printf("\n"); } }
      } }
    printf("gram KMAX %d ROUNDS %lld: instances %lld, reaching an exception or halting %lld\n",KM,RD,inst,bad);
    return 0;
  }
  return 1;
}
