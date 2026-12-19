/* agBD_t3epoch.c (agent BD, 2026-12-19): epoch-level observations on the T3 segmented map (REDUCED_TARGETS §2.2).
 * The step function stepm() is copied verbatim from agAB_seg3.c (checked against the machine by AB, 3000 configs/seed).
 *   ./_build/agBD_t3epoch vis SEED N          : every right-edge visit (AR/A0 with R empty): gap, |L|, a = length of the
 *                                               (0,t) run above the bottom (0,f), T = top item, range of L that changed
 *   ./_build/agBD_t3epoch dump SEED N T0      : L at every right-edge visit after macro step T0 (. = 0f, t = 0t, d = (d,f))
 *   ./_build/agBD_t3epoch pert SEED T0 K N TH : run to T0, replace the bottom (0,t)-run by K copies, run N more;
 *                                               print low-L events (|L| <= TH+K) and any halt
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static St L,R; static int M; static ll ACC=0;
#define TOP(s,k) ((s).v[(s).n-1-(k)])
#define PL(d,b) push(&L,2*(ll)(d)+(b))
static void push0R(void){ if(R.n) TOP(R,0)++; }
static void bump2L(void){ if(!L.n){ PL(1,0); return; } ll e=TOP(L,0); if(e&1) TOP(L,0)=e+2; else TOP(L,0)=e+4; }
static int stepm(void){
  if(M==0){
    if(L.n==0){ if(R.n==0){ PL(0,0); M=2; return 0; } if(TOP(R,0)==0) return 1; TOP(R,0)--; PL(0,0); M=2; return 0; }
    ll e=TOP(L,0), d=e>>1, b=e&1;
    if(e==0){ if(L.n==1){ M=2; return 0; }
      ll e2=TOP(L,1), d2=e2>>1, b2=e2&1;
      if(e2==0){ L.n-=2; push0R(); push(&R,0); push(&R,1); return 0; }
      if(e2==1){ L.n-=2; PL(0,0); push0R(); push(&R,0); push(&R,0); return 0; }
      if(b2==0 && d2==1){ L.n-=2; PL(0,1); PL(0,0); M=1; return 0; }
      if(b2==0){ L.n-=2; PL(d2-2,0); PL(0,0); PL(0,0); M=1; return 0; }
      L.n-=2; PL(d2-1,1); PL(0,0); PL(0,0); M=1; return 0; }
    if(e==1){ L.n--; PL(0,0); M=2; return 0; }
    if(b==0){ TOP(L,0)=0; if(R.n) TOP(R,0)+=d; ACC+=d-1; return 0; }
    TOP(L,0)=1; if(R.n) TOP(R,0)+=2*d; ACC+=d-1; return 0;
  }
  int t= (M==2);
  if(R.n==0){ if(!t){ push(&R,1); M=0; return 0; } PL(0,0); push(&R,0); M=0; return 0; }
  ll z=TOP(R,0);
  if(z==0){
    if(R.n==1){ R.n--; if(!t){ PL(0,0); M=1; } else { PL(0,1); M=1; } return 0; }
    ll z2=TOP(R,1);
    if(z2==0){
      if(R.n==2){ R.n-=2; PL(0,t); M=2; return 0; }
      ll z3=TOP(R,2); if(z3==0) return 1;
      R.n-=2; TOP(R,0)=z3-1; PL(0,t); M=2; return 0; }
    R.n--; TOP(R,0)=z2-1; PL(0,t); M=1; return 0; }
  if(z==1){ R.n--; if(!t) bump2L(); else PL(1,0); M=1; return 0; }
  TOP(R,0)=z-2; if(!t) push(&R,1); else { PL(0,0); push(&R,0); }
  M=0; return 0;
}

static void dumpL(int lim){ for(ll k=0;k<L.n&&k<lim;k++){ ll e=L.v[k]; printf(" %lld%c",e>>1,(e&1)?'t':'f'); } }
static void seedit(int seed){ L.n=R.n=0; if(seed==6){ M=0; PL(0,0); push(&R,0); } else if(seed==2){ M=0; PL(0,0); PL(0,0); push(&R,0); } else { M=1; PL(0,0); } }
int main(int c,char**v){
  if(c<4){ fprintf(stderr,"usage: see header\n"); return 2; }
  int seed=atoi(v[2]); seedit(seed);
  if(!strcmp(v[1],"vis")){ ll N=atoll(v[3]); ll *prev=malloc(8*1000000); ll pn=0, pt=0, cnt=0;
    for(ll i=0;i<N;i++){ if(M>0 && R.n==0){ cnt++; ll lo=-1,hi=-1; ll mn=L.n<pn?L.n:pn; for(ll k=0;k<mn-1;k++) if(L.v[k]!=prev[k]){ if(lo<0) lo=k; hi=k; }
        ll a=0; while(1+a<L.n && L.v[1+a]==1) a++;
        printf("%lld #%lld M%d gap %lld |L|=%lld a=%lld T=%lld%c diff[%lld..%lld]\n",i,cnt,M,i-pt,L.n,a,TOP(L,0)>>1,(TOP(L,0)&1)?'t':'f',lo,hi);
        if(L.n<1000000) memcpy(prev,L.v,8*L.n); pn=L.n; pt=i; }
      if(stepm()){ printf("HALT %lld\n",i); return 0; } } return 0; }
  if(!strcmp(v[1],"dump")){ ll N=atoll(v[3]), t0=atoll(v[4]);
    for(ll i=0;i<N;i++){ if(i>=t0 && M>0 && R.n==0){ printf("%11lld:",i); for(ll k=0;k<L.n;k++){ ll e=L.v[k]; if(e==0) printf(" ."); else if(e==1) printf(" t"); else if(e&1) printf(" %lldt",e>>1); else printf(" %lld",e>>1); } printf("\n"); }
      if(stepm()){ printf("HALT %lld\n",i); return 0; } } return 0; }
  if(!strcmp(v[1],"pert")){ ll T0=atoll(v[3]); int k=atoi(v[4]); ll N=atoll(v[5]); ll th=atoll(v[6]);
    for(ll i=0;i<T0;i++) if(stepm()){ printf("HALT early\n"); return 0; }
    ll a=1; while(a<L.n && L.v[a]==1) a++; a--;
    ll rest=L.n-1-a; ll *tmp=malloc(sizeof(ll)*(rest+1)); memcpy(tmp,L.v+1+a,sizeof(ll)*rest);
    L.n=1; for(int j=0;j<k;j++) PL(0,1); for(ll j=0;j<rest;j++) push(&L,tmp[j]);
    printf("T0=%lld M%d a=%lld -> K=%d |L|=%lld |R|=%lld L:",T0,M,a,k,L.n,R.n); dumpL(30); printf("\n");
    ll last=-1000;
    for(ll i=0;i<N;i++){ if(L.n<=th+k && i-last>1000){ printf("  low at +%lld M%d |L|=%lld |R|=%lld L:",i,M,L.n,R.n); dumpL(30); printf("\n"); } if(L.n<=th+k) last=i;
      if(stepm()){ printf("  HALT at +%lld\n",i); return 0; } }
    printf("  no halt in %lld\n",N); return 0; }
  return 2; }
