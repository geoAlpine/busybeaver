/* agAF_chain.c (agent AF, 2026-12-19): checks the CHAIN LEMMA of AGAF_2026-12-19.md 3 on the exact T1 orbit (rules copied from
 * agAB_seg1.c; stepm identical).  At every round start DL(L,[r]) whose L has the chain shape
 *    L = 0 1^a1 X1 1^b1 0 1^a2 X2 1^b2 0 ... 0 1^ak Xk W      X1..X(k-1) = 2, Xk = 4, b1..b(k-1) >= 1, a2..ak >= 0, a1 >= 0,
 *    (W arbitrary; b_k = the run of 1s at the start of W)
 * the lemma predicts the next round start (r' = 1):
 *    k = 1:  0 1^(r+a1) 2 1 W
 *    k >= 2: built from the bottom: B = (ak >= 1 ? 0 1^(ak-1) 2 1 W : 1 1 W);  V = 3 1^b(k-1) B;
 *            for i = k-1 .. 2: V = 3 1^b(i-1) (ai >= 1 ? 0 1^(ai-1) 4 V' : V)   where V = 3 V';  finally  0 1^(r+a1) 4 V'  (V = 3 V').
 * Prints the number of rounds, the number with the chain shape, matches and mismatches, and the other rounds by first-stop type.
 *   cc -O2 -o _build/agAF_chain agAF_chain.c && nice -n 19 ./_build/agAF_chain 2000000000 1 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static St L,R,P,Wk; static int M;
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
/* parse; L.v[L.n-1] is the top. returns k>0 for a chain, 0 otherwise; fills a[],b[] and pos = index (from top) where W starts */
static ll *A_,*B_; static ll cap_;
static ll parse(ll *posW){
  ll n=L.n, p=0; /* p = position from top */
  #define D(q) (L.v[n-1-(q)])
  if(n<1 || D(0)!=0) return 0; p=1; ll k=0;
  for(;;){ ll a=0; while(p<n && D(p)==1){ a++; p++; } if(p>=n) return 0; ll X=D(p); p++;
    if(k+1>=cap_){ cap_=cap_?2*cap_:1024; A_=realloc(A_,cap_*sizeof(ll)); B_=realloc(B_,cap_*sizeof(ll)); }
    A_[k]=a;
    if(X==4){ k++; *posW=p; return k; }
    if(X!=2) return 0;
    ll b=0; while(p<n && D(p)==1){ b++; p++; } if(b<1) return 0; if(p>=n || D(p)!=0) return 0; p++; B_[k]=b; k++; }
}
int main(int c,char**v){ ll N=atoll(v[1]); int seed=atoi(v[2]);
  M=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
  ll rounds=0, chains=0, match=0, mism=0, kmax=0, other[16]={0};
  int pend=0; int rr=1;
  for(ll i=0;i<N;i++){
    if(stepm()){ printf("HALT\n"); return 0; }
    if(ev==1||ev==2){
      if(pend){ /* compare */ int ok = (ev==2) && L.n==P.n && !memcmp(L.v,P.v,P.n*sizeof(ll)); if(ok) match++; else { mism++; if(mism<5) printf("mismatch at round %lld\n",rounds); } pend=0; }
      rounds++; rr=ev-1;
      ll posW; ll k=parse(&posW);
      if(k){ chains++; if(k>kmax) kmax=k;
        /* build prediction in P (bottom first, like L.v) */
        ll n=L.n; P.n=0; for(ll q=0;q<n-posW;q++) push(&P,L.v[q]); /* W (bottom part) */
        if(k==1){ /* 0 1^(r+a1) 2 1 W */ push(&P,1); push(&P,2); for(ll t=0;t<rr+A_[0];t++) push(&P,1); push(&P,0); }
        else {
          ll ak=A_[k-1];
          if(ak>=1){ push(&P,1); push(&P,2); for(ll t=0;t<ak-1;t++) push(&P,1); push(&P,0); } else { push(&P,1); push(&P,1); }
          for(ll t=0;t<B_[k-2];t++) push(&P,1); push(&P,3);
          for(ll ii=k-2; ii>=1; ii--){ ll ai=A_[ii]; /* P top is 3 */
            if(ai>=1){ P.n--; push(&P,4); for(ll t=0;t<ai-1;t++) push(&P,1); push(&P,0); for(ll t=0;t<B_[ii-1];t++) push(&P,1); push(&P,3); }
            else { for(ll t=0;t<B_[ii-1];t++) push(&P,1); push(&P,3); } }
          P.n--; push(&P,4); for(ll t=0;t<rr+A_[0];t++) push(&P,1); push(&P,0);
        }
        pend=1;
      } else { /* classify first stop: run the pass on a copy? just classify by shape of the first non-chain group */
        other[0]++; }
    }
  }
  printf("seed %d, %lld macro steps: rounds %lld, chain-shaped %lld (max k %lld): prediction matches %lld, mismatches %lld; other rounds %lld\n",seed,N,rounds,chains,kmax,match,mism,other[0]);
}
