/* agAL_randR.c (agent AL, 2026-12-19): random sweep-start test of the B4 stack system (core from agAL_b4.c) */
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


/* agAL_randR: random sweep-start configurations D([],R): R = blocks from a set (given as a string like "0,2,02,3")
 * separated by runs 1^n, n uniform in [0,NMAX] (n=0 allowed); bottom from the orbit's ends.  Run S macro steps.
 *   ./_build/agAL_randR MACH BLOCKS NBLK NMAX S TRIALS SEED */
static unsigned long long rs=88172645463325252ULL; static unsigned long long rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return rs; }
int main(int c,char**v){
  MACH=atoi(v[1]); const char*blk=v[2]; int NB=atoi(v[3]); ll NMAX=atoll(v[4]); ll S=atoll(v[5]); ll TR=atoll(v[6]); rs+=atoll(v[7])*0x9E3779B97F4A7C15ULL;
  char bl[16][8]; int nb=0; { char tmp[256]; strcpy(tmp,blk); char*t=strtok(tmp,","); while(t){ strcpy(bl[nb++],t); t=strtok(NULL,","); } }
  const char *ends[]={"00","0","2","00"}; ll halted=0; ll seq[8192]; 
  for(ll tr=0;tr<TR;tr++){
    int n=0; /* top first */
    for(int b=0;b<NB;b++){ ll r=rnd()%(NMAX+1); for(ll t=0;t<r;t++) seq[n++]=1; const char*s=bl[rnd()%nb]; for(const char*x=s;*x;x++) seq[n++]=*x-'0'; }
    { ll r=rnd()%(NMAX+1); for(ll t=0;t<r;t++) seq[n++]=1; const char*e=ends[rnd()%4]; for(const char*x=e;*x;x++) seq[n++]=*x-'0'; }
    L.n=0; R.n=0; M=3; for(int j=n-1;j>=0;j--) push(&R,seq[j]);
    ll t; for(t=0;t<S;t++) if(stepm()) break;
    if(t<S){ halted++; if(halted<=5){ printf("HALT t=%lld R=",t); for(int j=0;j<n;j++) printf("%lld ",seq[j]); printf("\n"); } }
  }
  printf("blocks %s NB %d NMAX %lld: %lld / %lld halted within %lld\n",blk,NB,NMAX,halted,TR,S);
  return 0; }
