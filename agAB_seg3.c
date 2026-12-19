/* agAB_seg3.c (agent AB, 2026-12-19): the 3-mode segmented system (modes CL, AR, A0) that DeepMind's files
 *   BusyBeaver/BB6/Accelerations/SegmentedReduction/M_1RB0RE_1LC1RA_1LD0LC_0RE0LA_1RA1RF_0RAHHH.lean
 *   .../M_1RB0RA_0LC0RE_1LE1LD_0LEHHH_1LF0LC_1RA1LE.lean, .../M_1RB1RF_1RC0RA_1LD1RB_1LE0LD_0RA0LB_0RBHHH.lean
 * (cryptids b4d84c3) state with the same rule statements (step_mCL_*, step_mAR_*, step_mA0_*), from different
 * seeds. Re-typed from the statements; their code is not run.
 * L items (d,b): b=0 -> 1^(d+1) 0, b=1 -> 1^(2d+1) 0 0 (head outward); R digits z -> 0^z 1.
 * Halt: CL with L=[] and R=0::_, or AR/A0 with R=0::0::0::_.
 *   ./_build/agAB_seg3 SEED N 1 QCL QA MIRROR : print the first N configurations as raw tapes (state letters QCL
 *        for CL, QA for AR/A0; MIRROR=1 reverses the tape) for agAB_rawchk2
 *   ./_build/agAB_seg3 SEED N 0               : run; statistics (candidate invariants)
 * SEED: 6 = CL [(0,f)] [0];  2 = CL [(0,f),(0,f)] [0];  9 = AR [(0,f)] [] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static St L,R; static int M; static ll ACC=0; /* 0 CL, 1 AR, 2 A0 ; L entry = 2*d + b */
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
    /* accelerated: d single steps of step_mCL_succ_false / step_mCL_succ_true at once */
    if(b==0){ TOP(L,0)=0; if(R.n) TOP(R,0)+=d; ACC+=d-1; return 0; }
    TOP(L,0)=1; if(R.n) TOP(R,0)+=2*d; ACC+=d-1; return 0;
  }
  /* AR (M=1) or A0 (M=2) */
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
static char *buf;
static void outcfg(char qcl, char qa, int mir){
  ll bl=0; /* left half far->near */
  for(ll i=0;i<L.n;i++){ ll e=L.v[i], d=e>>1; if(e&1){ buf[bl++]='0'; buf[bl++]='0'; for(ll k=0;k<2*d+1;k++) buf[bl++]='1'; } else { buf[bl++]='0'; for(ll k=0;k<d+1;k++) buf[bl++]='1'; } }
  if(M==2) buf[bl++]='0';
  ll hpos;
  if(M==0){ if(bl==0) buf[bl++]='0'; hpos=bl-1; } else hpos=bl;
  for(ll i=R.n-1;i>=0;i--){ ll z=R.v[i]; for(ll k=0;k<z;k++) buf[bl++]='0'; buf[bl++]='1'; }
  if(hpos>=bl) buf[bl++]='0';
  ll a=0,b=bl-1; while(a<hpos&&buf[a]=='0')a++; while(b>hpos&&buf[b]=='0')b--;
  char q= M==0?qcl:qa;
  if(!mir) printf("%c %.*s %lld\n",q,(int)(b-a+1),buf+a,hpos-a);
  else { printf("%c ",q); for(ll k=b;k>=a;k--) putchar(buf[k]); printf(" %lld\n",b-hpos); }
}
int main(int c,char**v){ int seed=atoi(v[1]); ll N=atoll(v[2]); int mode=atoi(v[3]); buf=malloc(1<<24);
  if(seed==6){ M=0; PL(0,0); push(&R,0); } else if(seed==2){ M=0; PL(0,0); PL(0,0); push(&R,0); } else { M=1; PL(0,0); }
  if(mode==1){ char qcl=v[4][0], qa=v[5][0]; int mir=atoi(v[6]); for(ll i=0;i<N;i++){ outcfg(qcl,qa,mir); if(stepm()){ printf("HALT\n"); return 0; } } return 0; }
  ll gmax=0,gchk=0; ll vis=0, hist[5]={0}, clempty=0, minL=1LL<<62;
  for(ll i=0;i<N;i++){
    if(M==0 && L.n==0){ printf("CL with L=[] at macro %lld (+%lld accelerated): R top %lld, |R| %lld\n",i,ACC,R.n?TOP(R,0):-1,R.n); fflush(stdout); }
    if((i&((1<<20)-1))==0){ ll run=0,best=0; for(ll k=0;k<R.n;k++){ if(R.v[k]==0){ run++; if(run>best) best=run; } else run=0; } if(best>gmax) gmax=best; gchk++; }
    if(M>0){ vis++; ll r=0; while(r<R.n && r<4 && TOP(R,r)==0) r++; hist[r]++; }
    else { if(L.n==0) clempty++; if(L.n<minL && i>100) minL=L.n; }
    if(stepm()){ printf("HALT at macro %lld\n",i); return 0; } }
  printf("RUN %lld macro; AR/A0 visits %lld, run of 0-digits atop R: hist0..4 %lld %lld %lld %lld %lld; CL with L=[]: %lld; min |L| at CL after 100: %lld; |L|=%lld |R|=%lld\n",
    N,vis,hist[0],hist[1],hist[2],hist[3],hist[4],clempty,minL,L.n,R.n);
  printf("longest run of 0-digits anywhere in R over %lld samples: %lld\n",gchk,gmax); }
