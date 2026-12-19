/* agAL_closure.c (agent AL, 2026-12-19): exhaustive small-state closure test (core from agAL_b4.c) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static void bump(St*s){ if(s->n==0) push(s,0); else s->v[s->n-1]++; }
static void ones(St*s, ll k){ for(ll i=0;i<k;i++) push(s,1); }
static ll pop(St*s){ return s->v[--s->n]; }
static St L,R; static int M, MACH; static ll lastanil=-1; static ll used7=0, rulecnt[64];
#define TOP(s) ((s).v[(s).n-1])
/* rule ids for statistics */
static int stepm(void){
  ll a,d,k;
  switch(M){
  case 0: /* A */
    if(R.n==0){ bump(&L); M=1; rulecnt[0]++; return 0; }
    d=TOP(R);
    if(d==0){ pop(&R); bump(&L); bump(&L); M=2; rulecnt[1]++; return 0; }
    if(d==1 && R.n==1){ pop(&R); bump(&L); bump(&L); M=4; rulecnt[2]++; return 0; }
    if(d==1){ pop(&R); bump(&L); bump(&L); bump(&L); rulecnt[3]++; return 0; }
    if(d==2 && R.n==1){ pop(&R); bump(&L); bump(&L); rulecnt[4]++; return 0; }
    if(d==2){ pop(&R); TOP(R)++; bump(&L); bump(&L); bump(&L); M=3; rulecnt[5]++; return 0; }
    TOP(R)=d-3; bump(&L); bump(&L); bump(&L); M=1; rulecnt[6]++; return 0;
  case 1: /* B */
    if(R.n==0 && L.n==0){ M=2; rulecnt[7]++; return 0; }
    if(R.n==0){ push(&R,0); M=3; rulecnt[8]++; return 0; }
    d=TOP(R);
    if(d==0 && L.n==0){ pop(&R); M=3; rulecnt[9]++; return 0; }
    if(d==0){ pop(&R); push(&L,0); M=0; rulecnt[10]++; return 0; }
    if(d==1 && R.n==1 && L.n==0){ pop(&R); M=0; rulecnt[11]++; return 0; }
    if(d==1 && R.n==1){ pop(&R); push(&L,0); rulecnt[12]++; return 0; }
    if(d==1){ pop(&R); TOP(R)++; push(&L,0); M=3; rulecnt[13]++; return 0; }
    TOP(R)=d-2; push(&L,0); rulecnt[14]++; return 0;
  case 2: /* C */
    if(L.n==0){ bump(&R); M=3; rulecnt[15]++; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ bump(&L); bump(&R); ones(&R,k); M=1; rulecnt[16]++; return 0; }
    if(a%3==1){ push(&L,a); return 1; }
    bump(&R); ones(&R,k+1); M=3; rulecnt[17]++; return 0;
  case 3: /* D */
    if(R.n==0 && L.n==0){ M=4; rulecnt[18]++; return 0; }
    if(R.n==0){
      if(MACH==6){ a=pop(&L); if(a==0){ M=1; rulecnt[19]++; return 0; } push(&L,a-1); M=2; rulecnt[20]++; return 0; }
      used7++; a=pop(&L); k=a/3;
      if(a%3==0){ push(&R,0); ones(&R,k); rulecnt[21]++; return 0; }
      if(a%3==1){ bump(&L); push(&R,0); ones(&R,k); M=1; rulecnt[22]++; return 0; }
      push(&L,a); return 1;
    }
    if(L.n==0){ push(&L,0); M=0; rulecnt[23]++; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ push(&R,0); ones(&R,k); rulecnt[24]++; return 0; }
    if(a%3==1){ bump(&L); push(&R,0); ones(&R,k); M=1; rulecnt[25]++; return 0; }
    push(&L,a); return 1;
  case 4: /* E */
    if(R.n==0){ bump(&L); M=0; rulecnt[26]++; return 0; }
    if(L.n==0){ TOP(R)++; M=3; rulecnt[27]++; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ bump(&L); TOP(R)++; ones(&R,k); M=1; rulecnt[28]++; return 0; }
    if(a%3==1){ push(&L,a); return 1; }
    TOP(R)++; ones(&R,k+1); M=3; rulecnt[29]++; return 0;
  }
  return 1;
}


/* agAL_closure: exhaustive one-step closure test of candidate invariants over all small stack states
 *   modes A..E, |L|<=NL with entries 0..VL, |R|<=NR with entries 0..VR.  (MACH 6 rules; #7 differs only in
 *   D with R=[] and L nonempty, which Inv0 excludes.)   ./_build/agAL_closure CAND NL VL NR VR */
static int CAND; static int SHOWMAX=12;
static int inv0(int m){ /* DeepMind's Inv0 */
  ll a = L.n? TOP(L) : -1;
  switch(m){
  case 0: if(!L.n) return 0; if(R.n) return a%3==0; return a%3==0 || a%3==2;
  case 1: return L.n>0;
  case 2: return L.n>0 && a%3==2;
  case 3: return R.n>0;
  case 4: return R.n==0 && L.n>0 && a%3==2; }
  return 0; }
static int cand(int m){
  if(!inv0(m)) return 0;
  if(CAND==0) return 1;
  if(CAND==1){ /* AB: every entry below the top of L is = 0 mod 3; in D (R nonempty) the top is not = 2 */
    for(ll j=0;j+1<L.n;j++) if(L.v[j]%3) return 0;
    if(m==3 && L.n && TOP(L)%3==2) return 0; return 1; }
  if(CAND==2){ /* below the top: no entry = 2 mod 3, at most one = 1 mod 3; tops: B not 2, D not 2 */
    int ones=0; for(ll j=0;j+1<L.n;j++){ if(L.v[j]%3==2) return 0; if(L.v[j]%3==1) ones++; } if(ones>1) return 0;
    if((m==1||m==3) && L.n && TOP(L)%3==2) return 0;
    if(L.n && TOP(L)%3==1 && ones) return 0;  /* at most one = 1 mod 3 in all of L */
    return 1; }
  return 1; }
static ll Ls[8], Rs[8]; static int nl, nr, NL, VL, NR, VR; static ll tested=0, bad=0, halts=0, shown=0;
static void show(const char*tag,int m0){ printf("%s %c",tag,"ABCDE"[m0]); for(int j=nl-1;j>=0;j--) printf(" %lld",Ls[j]); printf(" |"); for(int j=nr-1;j>=0;j--) printf(" %lld",Rs[j]); }
static void test(void){
  for(int m0=0;m0<5;m0++){
    L.n=0; R.n=0; for(int j=0;j<nl;j++) push(&L,Ls[j]); for(int j=0;j<nr;j++) push(&R,Rs[j]);
    if(!cand(m0)) continue; tested++; M=m0;
    if(stepm()){ halts++; if(shown++<SHOWMAX){ show("HALTS:",m0); printf("\n"); } continue; }
    if(!cand(M)){ bad++; if(shown++<SHOWMAX){ show("NOT CLOSED:",m0); printf("  ->  %c",'A'+M); for(ll j=L.n-1;j>=0;j--) printf(" %lld",L.v[j]); printf(" |"); for(ll j=R.n-1;j>=0;j--) printf(" %lld",R.v[j]); printf("\n"); } }
  } }
static void genR(int k){ nr=k; test(); if(k==NR) return; for(int v=0;v<=VR;v++){ Rs[k]=v; genR(k+1); } }
static void genL(int k){ nl=k; genR(0); if(k==NL) return; for(int v=0;v<=VL;v++){ Ls[k]=v; genL(k+1); } }
int main(int c,char**v){ CAND=atoi(v[1]); NL=atoi(v[2]); VL=atoi(v[3]); NR=atoi(v[4]); VR=atoi(v[5]); MACH=6; if(getenv("SHOWMAX")) SHOWMAX=atoi(getenv("SHOWMAX"));
  /* note: genR fills Rs[0..k-1] bottom-first because push order is bottom first */
  genL(0); printf("CAND %d: tested %lld states satisfying it; one step halts in %lld, leaves the set in %lld\n",CAND,tested,halts,bad); return 0; }
