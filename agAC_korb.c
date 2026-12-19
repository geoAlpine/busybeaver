/* agAC_korb.c (agent AC, 2026-12-19): on the exact T1 orbit (rules copied from agAB_seg1.c, identical stepm), count the exception
 * contexts K-a, K-b, K-c, DL top (2,0), CR top (0,0)/(2,0), DL with R empty, and violations of I and K (AGAC_2026-12-19.md).
 *   cc -O2 -o _build/agAC_korb agAC_korb.c && nice -n 19 ./_build/agAC_korb 2000000000 1   (SEED 5 for machine #2) */
/* fac N K SEED: T1 orbit (copied rules from agAB_seg1.c); collect length-K binary factors of the left word l
   (near-first) anywhere (sampled every 1024 steps, full scan) and K-prefixes per mode every step. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); } s->v[s->n++]=x; }
static St L,R; static int M;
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
/* korb N SEED: count on the exact T1 orbit the preconditions K-a, K-b, K-c and the invariants I, K (full scans every 2^16 steps,
   top-region check every step: I and K violations can only be created near the top) */
int main(int c,char**v){ ll N=atoll(v[1]); int seed=atoi(v[2]);
  M=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
  ll ka=0,kb=0,kc=0, Ibad=0, Kbad=0, scans=0, maxd=0, dl20=0, crb=0, dlRempty=0;
  for(ll i=0;i<N;i++){
    ll n=L.n;
    #define T(k) (n>(k)?TOP(L,k):-1)
    if(M==0 && T(0)==3 && T(1)==0 && R.n>=2 && TOP(R,0)==0 && TOP(R,1)>=1) ka++;
    if(M==1 && T(0)==1 && T(1)==0 && T(2)==2 && T(3)==0) kb++;
    if(M==1 && T(0)==5 && T(1)==0) kc++;
    if(M==1 && T(0)==2 && T(1)==0) dl20++;
    if(M==1 && R.n==0) dlRempty++;
    if(i>0 && M==0 && ((T(0)==0&&T(1)==0)||(T(0)==2&&T(1)==0))) crb++;
    /* near-top check of I and K (positions 1..12) */
    for(ll q=1;q+1<n && q<12;q++){ ll a=TOP(L,q), b=TOP(L,q+1); if(a==0&&b==0) Ibad++; if(a==3&&b==0) Kbad++; }
    if((i&65535)==0){ scans++; for(ll q=1;q+1<n;q++){ ll a=TOP(L,q), b=TOP(L,q+1); if(a==0&&b==0) Ibad++; if(a==3&&b==0) Kbad++; } for(ll q=0;q<n;q++) if(L.v[q]>maxd) maxd=L.v[q]; }
    if(stepm()){ printf("HALT %lld\n",i); return 0; } }
  printf("seed %d, %lld macro steps: K-a %lld, K-b %lld, K-c %lld; DL top (2,0) %lld; CR top (0,0)/(2,0) after start %lld; DL with R empty %lld; I violations %lld, K violations %lld (near-top every step + %lld full scans); max digit in scans %lld\n",seed,N,ka,kb,kc,dl20,crb,dlRempty,Ibad,Kbad,scans,maxd);
}
