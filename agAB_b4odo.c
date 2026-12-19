/* agAB_b4odo.c (agent AB, 2026-12-19): the 5-mode stack system that DeepMind's Lean file
 * BusyBeaver/BB6/Accelerations/StackReduction/M_1RB1LF_0RC1RC_1LD0RD_0LE0LA_1RA0LB_HHH1LD.lean (cryptids b4d84c3)
 * proves for 1RB1LF_0RC1RC_1LD0RD_0LE0LA_1RA0LB_---1LD (rules rule_A_* .. rule_E_*, start cfg_B [0] []).
 * Re-typed from the theorem statements (their code is not run).
 *   ./_build/agAB_b4odo N [mode]
 *   mode 0: run N macro steps; check candidate invariants; print each era (visit of mode D with L=[])
 *   mode 1: print the first N configurations "mode L | R" (L,R head-first) for the raw cross-check
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;   /* v[n-1] is the head digit (nearest the TM head) */
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static void bump(St*s){ if(s->n==0) push(s,0); else s->v[s->n-1]++; }
static void pushones(St*s, ll k){ for(ll i=0;i<k;i++) push(s,1); }
static St L,R; static int M; /* 0..4 = A..E */
static void show(FILE*f){ fprintf(f,"%c",'A'+M); for(ll i=L.n-1;i>=0&&i>=L.n-12;i--) fprintf(f," %lld",L.v[i]); if(L.n>12) fprintf(f," ..(%lld)",L.n); fprintf(f," |"); for(ll i=R.n-1;i>=0&&i>=R.n-12;i--) fprintf(f," %lld",R.v[i]); if(R.n>12) fprintf(f," ..(%lld)",R.n); fprintf(f,"\n"); }
static void showfull(FILE*f){ fprintf(f,"%c",'A'+M); for(ll i=L.n-1;i>=0;i--) fprintf(f," %lld",L.v[i]); fprintf(f," |"); for(ll i=R.n-1;i>=0;i--) fprintf(f," %lld",R.v[i]); fprintf(f,"\n"); }
static void rle(void){ ll run=0; int cnt=0; for(ll i=R.n-1;i>=0;i--){ if(R.v[i]==1){run++;continue;} printf(" 1^%lld %lld",run,R.v[i]); run=0; if(++cnt>40){printf(" ...");break;} } if(run) printf(" 1^%lld",run); printf("\n"); fflush(stdout); }
#define LH (L.v[L.n-1])
#define RH (R.v[R.n-1])
/* returns 0 ok, 1 halt */
static int stepm(void){
  ll a,d,k;
  switch(M){
  case 0: /* A */
    if(R.n==0){ bump(&L); M=1; return 0; }
    d=RH;
    if(d==0){ R.n--; bump(&L); bump(&L); M=2; return 0; }
    if(d==1){ if(R.n==1){ R.n--; bump(&L); bump(&L); M=4; return 0; }
              R.n--; bump(&L);bump(&L);bump(&L); M=0; return 0; }
    if(d==2){ if(R.n==1){ R.n--; bump(&L); bump(&L); M=0; return 0; }
              R.n--; RH++; bump(&L);bump(&L);bump(&L); M=3; return 0; }
    RH=d-3; bump(&L);bump(&L);bump(&L); M=1; return 0;
  case 1: /* B */
    if(R.n==0){ if(L.n==0){ M=2; return 0; } push(&R,0); M=3; return 0; }
    d=RH;
    if(d==0){ if(L.n==0){ R.n--; M=3; return 0; } R.n--; push(&L,0); M=0; return 0; }
    if(d==1){ if(R.n==1){ if(L.n==0){ R.n--; M=0; return 0; } R.n--; push(&L,0); M=1; return 0; }
              R.n--; RH++; push(&L,0); M=3; return 0; }
    /* d>=2 : accelerate rule_B_sub_two_all */
    k=d/2; RH=d-2*k; for(ll i=0;i<k;i++) push(&L,0); M=1; return 0;
  case 2: /* C */
    if(L.n==0){ bump(&R); M=3; return 0; }
    a=LH; k=a/3;
    if(a%3==0){ L.n--; bump(&L); bump(&R); pushones(&R,k); M=1; return 0; }
    if(a%3==1) return 1;
    L.n--; bump(&R); pushones(&R,k+1); M=3; return 0;
  case 3: /* D */
    if(R.n==0){ if(L.n==0){ M=4; return 0; } a=LH; if(a==0){ L.n--; M=1; return 0; } LH=a-1; M=2; return 0; }
    if(L.n==0){ push(&L,0); M=0; return 0; }
    a=LH; k=a/3; d=RH;
    if(a%3==0){ L.n--; push(&R,0); pushones(&R,k); M=3; return 0; }
    if(a%3==1){ L.n--; bump(&L); push(&R,0); pushones(&R,k); M=1; return 0; }
    return 1;
  case 4: /* E */
    if(R.n==0){ bump(&L); M=0; return 0; }
    if(L.n==0){ RH++; M=3; return 0; }
    a=LH; k=a/3;
    if(a%3==0){ L.n--; bump(&L); RH++; pushones(&R,k); M=1; return 0; }
    if(a%3==1) return 1;
    L.n--; RH++; pushones(&R,k+1); M=3; return 0;
  }
  return 1;
}
int main(int c,char**v){
  ll N=atoll(v[1]); int mode=c>2?atoi(v[2]):0;
  M=1; push(&L,0);
  if(mode==1){ for(ll i=0;i<N;i++){ showfull(stdout); if(stepm()){ printf("HALT\n"); return 0; } } return 0; }
  ll eras=0, hres[3]={0}, dchk=0, tailbad=0, zz=0;
  for(ll i=0;i<N;i++){
    if(M==3 && R.n>0 && L.n>0){ hres[LH%3]++; }
    if(M==3 && R.n>0 && (i&((1<<16)-1))==0){ dchk++; for(ll k=0;k+1<L.n;k++){ ll x=L.v[k]; if(x%3!=0) tailbad++; if(x==0 && k+1<L.n-1 && L.v[k+1]==0) zz++; } }
    if(M==3 && L.n==0){ eras++; if(mode==2 || (eras&(eras-1))==0){ printf("t=%lld visit %lld: R=",i,eras); rle(); } }
    if(stepm()){ printf("HALT at macro %lld: ",i); show(stdout); return 0; }
  }
  printf("RUN %lld macro steps, |L|=%lld |R|=%lld\n",N,L.n,R.n);
  printf("D visits with R nonempty: head of L mod 3 = 0: %lld, 1: %lld, 2: %lld; sampled D configs %lld: tail entries not = 0 mod 3: %lld, adjacent 0,0 in tail: %lld\n",hres[0],hres[1],hres[2],dchk,tailbad,zz);
}
