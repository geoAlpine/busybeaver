/* agAL_perturb.c (agent AL, 2026-12-19): run-length perturbation test of the B4 stack system (core copied from agAL_b4.c) */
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

/* agAL_perturb: run #MACH from the start for T macro steps until the next sweep start D([],R); then for every
 * run of 1s in R (index i) and every value v in a small set, replace that run by 1^v and run S macro steps.
 *   ./_build/agAL_perturb MACH T S */
static ll *saveR; static ll saven;
int main(int c,char**v){
  MACH=atoi(v[1]); ll T=atoll(v[2]); ll S=atoll(v[3]);
  push(&L,0); M=(MACH==6)?1:0;
  ll i=0; for(;i<T || !(M==3 && L.n==0 && R.n>0 && TOP(R)==1);i++){ if(stepm()){ printf("orbit halted?\n"); return 1; } }
  saven=R.n; saveR=malloc(saven*sizeof(ll)); memcpy(saveR,R.v,saven*sizeof(ll));
  /* runs: list of (start index from top, length) */
  ll nruns=0; ll rs[4096], rl[4096]; { ll j=saven-1; while(j>=0){ if(saveR[j]==1){ ll st=j,len=0; while(j>=0&&saveR[j]==1){len++;j--;} rs[nruns]=st; rl[nruns]=len; nruns++; } else j--; } }
  printf("snapshot at macro %lld: |R|=%lld runs=%lld :",i,saven,nruns); for(ll r=0;r<nruns;r++) printf(" %lld",rl[r]); printf("\n");
  ll tried=0,halted=0;
  for(ll r=0;r<nruns;r++){
    ll vals[8]={0,1,2,3,rl[r]-1,rl[r]+1,rl[r]/2,rl[r]*2}; 
    for(int q=0;q<8;q++){ ll val=vals[q]; if(val<0||val==rl[r]) continue; if(q>=4){ int dup=0; for(int qq=0;qq<q;qq++) if(vals[qq]==val) dup=1; if(dup) continue; }
      /* build R: top part (indices > rs[r]) , then 1^val, then rest (indices <= rs[r]-rl[r]) */
      R.n=0; L.n=0; M=3;
      for(ll j=0;j<=rs[r]-rl[r];j++) push(&R,saveR[j]);
      for(ll t=0;t<val;t++) push(&R,1);
      for(ll j=rs[r]+1;j<saven;j++) push(&R,saveR[j]);
      tried++; ll t;
      for(t=0;t<S;t++) if(stepm()) break;
      if(t<S){ halted++; printf("  run %lld: %lld -> %lld : HALT after %lld macro steps\n",r,rl[r],val,t); }
    } }
  printf("tried %lld perturbations, halted %lld (budget %lld macro steps each)\n",tried,halted,S);
  return 0; }
