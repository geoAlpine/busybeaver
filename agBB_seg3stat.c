/* agBB_seg3stat.c (agent BB, 2026-12-19): statistics on the T3 segmented map (REDUCED_TARGETS_2026-12-19.md §2.2).
 * The step function is copied verbatim from agAB_seg3.c (agent AB), which agreed with the machine on 3000
 * configurations per seed.  Adds: histograms of (mode, top R digits) and of adjacent digit pairs in R.
 *   ./_build/agBB_seg3stat SEED N        (digits capped at 5 = ">=5") */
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
#define CAP 6
static int cp(ll x){ return x>=CAP-1?CAP-1:(int)x; }
static ll hA[3][CAP+1][CAP+1][CAP+1]; /* mode, R0,R1,R2 (CAP = absent) */
static ll pairR[CAP][CAP], pairL[4][4];
int main(int c,char**v){ int seed=atoi(v[1]); ll N=atoll(v[2]);
  if(seed==6){ M=0; PL(0,0); push(&R,0); } else if(seed==2){ M=0; PL(0,0); PL(0,0); push(&R,0); } else { M=1; PL(0,0); }
  ll maxL=0,maxR=0,maxd=0;
  for(ll i=0;i<N;i++){
    int a0= R.n>0?cp(TOP(R,0)):CAP, a1=R.n>1?cp(TOP(R,1)):CAP, a2=R.n>2?cp(TOP(R,2)):CAP;
    hA[M][a0][a1][a2]++;
    if((i&((1<<18)-1))==0){ for(ll k=0;k+1<R.n;k++) pairR[cp(R.v[k+1])][cp(R.v[k])]++;
      for(ll k=0;k+1<L.n;k++){ ll e=L.v[k+1],f=L.v[k]; int x=(e&1)*2+((e>>1)>0), y=(f&1)*2+((f>>1)>0); pairL[x][y]++; } }
    if(L.n>maxL)maxL=L.n; if(R.n>maxR)maxR=R.n;
    if(stepm()){ printf("HALT at macro %lld\n",i); return 0; } }
  printf("seed %d N %lld maxL %lld maxR %lld\n",seed,N,maxL,maxR);
  const char*mn[3]={"CL","AR","A0"};
  for(int m=0;m<3;m++) for(int a=0;a<=CAP;a++)for(int b=0;b<=CAP;b++)for(int d=0;d<=CAP;d++) if(hA[m][a][b][d])
    printf("H %s %c %c %c %lld\n",mn[m],a==CAP?'-':'0'+a,b==CAP?'-':'0'+b,d==CAP?'-':'0'+d,hA[m][a][b][d]);
  for(int a=0;a<CAP;a++)for(int b=0;b<CAP;b++) if(pairR[a][b]) printf("PR %d above %d : %lld\n",a,b,pairR[a][b]);
  const char*ln[4]={"f0","f+","t0","t+"};
  for(int a=0;a<4;a++)for(int b=0;b<4;b++) if(pairL[a][b]) printf("PL %s above %s : %lld\n",ln[a],ln[b],pairL[a][b]);
}
