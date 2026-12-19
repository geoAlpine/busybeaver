/* agAO_era.c (agent AO, 2026-12-19): era logger; stepper copied verbatim from agAL_b4.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static void bump(St*s){ if(s->n==0) push(s,0); else s->v[s->n-1]++; }
static void ones(St*s, ll k){ for(ll i=0;i<k;i++) push(s,1); }
static ll pop(St*s){ return s->v[--s->n]; }
static ll zh7[16], dh7[16], nsw7=0;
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

static void prR(void){ ll run=0; for(ll j=R.n-1;j>=0;j--){ if(R.v[j]==1){run++;continue;} printf(" %lld.%lld",run,R.v[j]); run=0;} if(run) printf(" %lld.$",run); }
static void prL(void){ for(ll j=L.n-1;j>=0;j--) printf(" %lld",L.v[j]); }
int main(int c,char**v){
  /* agAO_era MACH N MODE [T0 T1]
     MODE 1: at every A with R=[] (era boundary) print: t sweeps L(top..bottom)
     MODE 2: also at every sweep start (D, L=[], R nonempty) with T0<=t<T1 print R as run.sep (top..bottom) */
  MACH=atoi(v[1]); ll N=atoll(v[2]); int mode=atoi(v[3]); ll T0=c>4?atoll(v[4]):0, T1=c>5?atoll(v[5]):0;
  push(&L,0); M=(MACH==6)?1:0; ll sw=0;
  for(ll i=0;i<N;i++){
    if(M==0 && R.n==0){ printf("E t=%lld sw=%lld L:",i,sw); prL(); printf("\n"); }
    if(M==3 && L.n==0 && R.n){ sw++; if(mode==2 && i>=T0 && i<T1){ printf("S t=%lld:",i); prR(); printf("\n"); } }
    if(stepm()){ printf("HALT at %lld\n",i); return 0; }
  }
  return 0;
}
