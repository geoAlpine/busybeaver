/* agAL_gfp.c (agent AL, 2026-12-19): greatest-fixpoint invariant probe over small stack states (core from agAL_b4.c) */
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

/* agAL_gfp: greatest fixpoint of "CAND and the one-step successor stays in the set" over all small stack states
 * (|L|<=3 entries 0..VL, |R|<=NR entries 0..VR).  Successors outside the bounds count as inside (optimistic).
 * Prints the states removed after the first round, as patterns (mode, L classes, R).   ./_build/agAL_gfp CAND VL NR VR */
static int VL_, NR_, VR_; static ll nLc, nRc; static unsigned char *in;
static ll encL(void){ /* L.n<=3, entries<=VL */ if(L.n>3) return -1; ll code=0, base=1, off=0; for(int k=0;k<(int)L.n;k++){ off+=base; base*=(VL_+1); } base=1; for(ll j=0;j<L.n;j++){ if(L.v[j]>VL_) return -1; code+=L.v[j]*base; base*=(VL_+1); } return off+code; }
static ll encR(void){ if(R.n>NR_) return -1; ll code=0, base=1, off=0; for(int k=0;k<(int)R.n;k++){ off+=base; base*=(VR_+1); } base=1; for(ll j=0;j<R.n;j++){ if(R.v[j]>VR_) return -1; code+=R.v[j]*base; base*=(VR_+1); } return off+code; }
static void decL(ll c){ L.n=0; ll base=1; int len=0; while(c>=base){ c-=base; base*=(VL_+1); len++; } for(int k=0;k<len;k++){ push(&L,c%(VL_+1)); c/=(VL_+1);} }
static void decR(ll c){ R.n=0; ll base=1; int len=0; while(c>=base){ c-=base; base*=(VR_+1); len++; } for(int k=0;k<len;k++){ push(&R,c%(VR_+1)); c/=(VR_+1);} }
static char cls(ll x){ return x==0?'z':x%3==0?'P':x%3==1?'1':'2'; }
int main(int c,char**v){ CAND=atoi(v[1]); VL_=atoi(v[2]); NR_=atoi(v[3]); VR_=atoi(v[4]); MACH=6;
  nLc=0; { ll b=1; for(int k=0;k<=3;k++){ nLc+=b; b*=(VL_+1);} } nRc=0; { ll b=1; for(int k=0;k<=NR_;k++){ nRc+=b; b*=(VR_+1);} }
  ll N=5*nLc*nRc; in=calloc(N,1); unsigned char *round=calloc(N,1); ll cnt=0;
  for(ll s=0;s<N;s++){ int m=s%5; ll r=(s/5)%nRc, l=s/5/nRc; decL(l); decR(r); if(cand(m)){ in[s]=1; cnt++; } }
  printf("states %lld, in CAND %lld\n",N,cnt);
  for(int it=1;;it++){ ll removed=0;
    for(ll s=0;s<N;s++){ if(!in[s]) continue; int m=s%5; ll r=(s/5)%nRc, l=s/5/nRc; decL(l); decR(r); M=m;
      if(stepm()){ in[s]=0; round[s]=it; removed++; continue; }
      ll el=encL(), er=encR(); if(el<0||er<0) continue;
      ll t=(el*nRc+er)*5+M; if(!in[t]){ in[s]=0; round[s]=it; removed++; } }
    printf("round %d removed %lld\n",it,removed); if(!removed) break; }
  /* is the start in? B([0],[]) */
  L.n=0; R.n=0; push(&L,0); { ll t=(encL()*nRc+encR())*5+1; printf("start B([0],[]) in set: %d\n",in[t]); }
  /* patterns of removed states with round>=2 */
  char buf[64]; 
  for(ll s=0;s<N;s++){ if(round[s]<2) continue; int m=s%5; ll r=(s/5)%nRc, l=s/5/nRc; decL(l); decR(r);
    int p=0; buf[p++]="ABCDE"[m]; buf[p++]=' '; for(ll j=L.n-1;j>=0;j--) buf[p++]=cls(L.v[j]); buf[p++]='|'; for(ll j=R.n-1;j>=0;j--) buf[p++]='0'+R.v[j]; buf[p]=0; printf("R%d %s\n",round[s],buf); }
  return 0; }
