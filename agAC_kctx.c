/* agAC_kctx.c (agent AC, 2026-12-19): contexts near the exceptions on the exact T1 orbit (CR top (3,0) with the state of R,
 * DL top (1,0,2,x), top digits >= 4).  env SHOW=1 prints each occurrence.  cc -O2 -o _build/agAC_kctx agAC_kctx.c */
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
int main(int c,char**v){ ll N=atoll(v[1]); int seed=atoi(v[2]);
  M=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
  ll cr30=0, cr30R[4]={0}, dl102x[6]={0}, dl50x=0, top5=0, top4cr=0, top4dl=0;
  for(ll i=0;i<N;i++){ ll n=L.n;
    if(M==0 && n>=2 && TOP(L,0)==3 && TOP(L,1)==0){ cr30++; if(getenv("SHOW")) printf("CR30 at %lld |L|=%lld\n",i,n); int k= R.n==0?0 : (R.n==1&&TOP(R,0)==0)?1 : TOP(R,0)>=1?2 : 3; cr30R[k]++; }
    if(M==1 && n>=3 && TOP(L,0)==1 && TOP(L,1)==0 && TOP(L,2)==2){ ll x= n>=4?TOP(L,3):5; dl102x[x>4?5:x]++; if(getenv("SHOW")) printf("DL102 at %lld |L|=%lld\n",i,n); }
    if(n>=1 && TOP(L,0)>=5) top5++;
    if(n>=1 && TOP(L,0)==4){ if(M) top4dl++; else top4cr++; }
    if(stepm()){ printf("HALT %lld\n",i); return 0; } }
  printf("seed %d N %lld: CR top(3,0) %lld [R empty %lld, R=[0] %lld, R top>=1 %lld, R top 0 & |R|>=2 %lld]; DL top (1,0,2,x) x=0..4,end: %lld %lld %lld %lld %lld %lld; top digit >=5: %lld; top digit 4: CR %lld DL %lld\n",
   seed,N,cr30,cr30R[0],cr30R[1],cr30R[2],cr30R[3],dl102x[0],dl102x[1],dl102x[2],dl102x[3],dl102x[4],dl102x[5],top5,top4cr,top4dl);
}
