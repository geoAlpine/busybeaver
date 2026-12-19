/* agAB_seg1.c (agent AB, 2026-12-19): the 2-mode segmented system of DeepMind's
 * BusyBeaver/BB6/Accelerations/SegmentedReduction/M_1RB0LC_1RC0RC_1LD0RB_1LA0LE_1LD1LF_1LDHHH/Proof.lean
 * (cryptids b4d84c3), re-typed from the statements step_mCR_*, step_mDL_* (their code is not run).
 * Left digits z <-> 0^z 1 (head outward), right digits c <-> (10)^c 1. Modes CR = state C reading R's first
 * cell, DL = state D reading L's first cell. Halt: DL with L = 0::0::0::_. Start CR [0,0] [].
 * The same rule statements (sides mirrored, CR <-> mDL, DL <-> mAR) are in
 * .../SegmentedReduction/M_1RB0RE_1LC0RD_1LD0LD_1RA0LC_1RA1RF_1RAHHH/Proof.lean, start mDL [] [1] = our CR [1] [].
 *   ./_build/agAB_seg1 N 1 [SEED QCR QDL MIRROR] : print the first N configurations as raw tapes for agAB_rawchk2
 *   ./_build/agAB_seg1 N 0 [SEED]   : run N macro steps; statistics of zero-digit runs in L (candidate invariant)
 * SEED 1 (default) = CR [0,0] [] (1RB0LC_1RC0RC_...), SEED 5 = CR [1] [] (1RB0RE_1LC0RD_..., letters D A, mirrored) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static St L,R; static int M; /* 0 = CR, 1 = DL */
#define TOP(s,k) ((s).v[(s).n-1-(k)])
static void push0L(void){ if(L.n) TOP(L,0)++; }
static void incR(void){ if(R.n) TOP(R,0)++; else push(&R,0); }
static int stepm(void){
  if(M==0){
    if(R.n==0){ push(&R,0); M=1; return 0; }
    ll d=TOP(R,0);
    if(d==0){ if(R.n==1){ TOP(R,0)=1; M=1; return 0; }
      R.n--; ll c=TOP(R,0); R.n--; for(ll k=0;k<c;k++) push(&L,1); push0L(); push0L(); M=0; return 0; }
    TOP(R,0)=d-1; push0L(); push(&L,0); M=0; return 0;
  }
  /* DL */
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
static char *buf; static ll bl;
static char QCR='C',QDL='D'; static int MIR=0;
static void outcfg(void){ /* raw tape: left part far->near, head, right part near->far */
  bl=0; for(ll i=0;i<L.n;i++){ ll z=L.v[i]; buf[bl++]='1'; for(ll k=0;k<z;k++) buf[bl++]='0'; }
  /* buf holds the left half from far to near: encLeft(z::L) = zWord z +> encLeft L, nearest cell first, so far->near is reverse of zWord per digit: 1 then 0^z */
  ll hpos; ll lstart=0;
  char *r=malloc(1<<22); ll rl=0;
  for(ll i=R.n-1;i>=0;i--){ ll c=R.v[i]; for(ll k=0;k<c;k++){ r[rl++]='1'; r[rl++]='0'; } r[rl++]='1'; }
  if(M==1){ /* head on nearest left cell */ if(bl==0){ buf[bl++]='0'; } hpos=bl-1; }
  else { hpos=bl; if(rl==0) r[rl++]='0'; }
  memcpy(buf+bl,r,rl); ll tot=bl+rl; free(r);
  /* trim blanks outside [first1,last1] but keep head */
  ll a=0,b=tot-1; while(a<hpos&&buf[a]=='0')a++; while(b>hpos&&buf[b]=='0')b--; (void)lstart;
  if(!MIR) printf("%c %.*s %lld\n", M==0?QCR:QDL, (int)(b-a+1), buf+a, hpos-a);
  else { printf("%c ", M==0?QCR:QDL); for(ll k=b;k>=a;k--) putchar(buf[k]); printf(" %lld\n", b-hpos); }
}
int main(int c,char**v){ ll N=atoll(v[1]); int mode=atoi(v[2]); buf=malloc(1<<23);
  int seed=c>3?atoi(v[3]):1; if(c>6){ QCR=v[4][0]; QDL=v[5][0]; MIR=atoi(v[6]); }
  M=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
  if(mode==1){ for(ll i=0;i<N;i++){ outcfg(); if(stepm()){ printf("HALT\n"); return 0; } } return 0; }
  ll gmax=0,gchk=0; ll dl=0, top00=0, maxrun=0, hist[8]={0};
  for(ll i=0;i<N;i++){
    if((i&((1<<20)-1))==0){ ll run=0,best=0; for(ll k=0;k<L.n;k++){ if(L.v[k]==0){ run++; if(run>best) best=run; } else run=0; } if(best>gmax) gmax=best; gchk++; }
    if(M==1){ dl++; ll r=0; while(r<L.n && TOP(L,r)==0) r++; if(r>maxrun) maxrun=r; hist[r<7?r:7]++; }
    if(stepm()){ printf("HALT at macro %lld\n",i); return 0; } }
  printf("RUN %lld macro steps; DL visits %lld; zero-digit run at top of L: max %lld; hist",N,dl,maxrun);
  for(int k=0;k<8;k++) printf(" %lld",hist[k]); printf("; |L|=%lld |R|=%lld; longest run of 0-digits anywhere in L over %lld samples: %lld\n",L.n,R.n,gchk,gmax); (void)top00; }
