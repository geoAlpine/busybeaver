/* agAB_odo.c (agent AB, 2026-12-19): the odometer-word system that DeepMind's files
 *   BusyBeaver/BB6/Accelerations/OdometerReduction/M_1RB0RA_1RC0RC_1LD0LE_1RA1LC_1LC0LF_0LCHHH/Proof.lean,
 *   .../M_1RB0RB_1LC0LE_1RD1LB_1RA0RD_1LB0LF_0LBHHH/Proof.lean, .../M_1RB0RE_1LC1RA_1LD0LC_1LA0LA_1RA0RF_0RAHHH/Proof.lean,
 *   .../M_1RB0RF_1RC0RA_1LD1RB_1LE0LD_1LB0LB_0RBHHH/Proof.lean   (cryptids b4d84c3)
 * state with identical rule statements (step_R_0, step_R_10, step_R_1100, step_L_L0, step_L_L1, step_L_L2,
 * step_L_nil), from different seeds (step_init_nontrivial). Re-typed from the statements; their code is not run.
 * Tokens L0 = 1011, L1 = 1010, L2 = 11 (odomWord), stack followed by a 0 (encOdom); word w read from its front.
 *   R(l, 0w) -> L(l, 1w);  R(l, 10w) -> R(L2 l, w);  R(l, 1100w) -> R(L0 l, w);  other R(l, 11..) : not covered
 *   L(L0 l, w) -> R(L1 l, w);  L(L1 l, w) -> L(l, 1100w);  L(L2 l, w) -> L(l, 00w);  L([], w) -> R([], 110w)
 *   ./_build/agAB_odo SEED N 1 : first N configurations as raw tapes for agAB_rawchk2
 *   ./_build/agAB_odo SEED N 0 : run N steps; report the first "not covered" R-configuration (the halting
 *        candidate) and counts of the factors 111 and 1101 in w (candidate invariant: both stay 0)
 * SEED 3: 1RB0RA_1RC0RC_... R=[L1,L0,L0] w=empty, states R=D L=A, odometer on the right
 *      4: 1RB0RB_1LC0LE_... R=[L0,L0] w=11010001, R=C L=D, right
 *      7: 1RB0RE_1LC1RA_... R=[L0,L1,L2,L0] w=11010001, R=B L=C, odometer on the left (mirror)
 *      8: 1RB0RF_1RC0RA_... R=[L0,L0] w=0001, R=C L=D, left (mirror) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { unsigned char *v; ll n, cap; } St;
static void push(St*s, int x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:4096; s->v=realloc(s->v,s->cap); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static St l, w; /* tops at the end; w top = front letter */
static int M; /* 0 = R, 1 = L */
static ll c111=0, c1101=0;
static int wat(ll k){ return k<w.n ? w.v[w.n-1-k] : 0; }
static void cnt(int sgn){ /* windows starting at the front */
  if(wat(0)==1&&wat(1)==1&&wat(2)==1) c111+=sgn;
  if(wat(0)==1&&wat(1)==1&&wat(2)==0&&wat(3)==1) c1101+=sgn; }
static void wpush(int b){ push(&w,b); cnt(+1); }
static int wpop(void){ cnt(-1); if(w.n==0) return 0; return w.v[--w.n]; }
/* note: popping beyond the end returns blanks; trailing zeros in w are harmless */
static int stepm(void){
  if(M==0){
    int a=wat(0);
    if(a==0){ wpop(); wpush(1); M=1; return 0; }
    int b=wat(1);
    if(b==0){ wpop(); wpop(); push(&l,2); return 0; }
    if(wat(2)==0 && wat(3)==0){ wpop(); wpop(); wpop(); wpop(); push(&l,0); return 0; }
    return 1;
  }
  if(l.n==0){ wpush(0); wpush(1); wpush(1); M=0; return 0; }
  int t=l.v[l.n-1];
  if(t==0){ l.v[l.n-1]=1; M=0; return 0; }
  if(t==1){ l.n--; wpush(0); wpush(0); wpush(1); wpush(1); return 0; }
  l.n--; wpush(0); wpush(0); return 0;
}
static char *buf; static const char *TOK[3]={"1011","1010","11"};
static void outcfg(char qR, char qL, int mir){
  ll bl=0, hpos;
  /* left part far->near: w letters from the back to w[1] (R mode) or w[0] (L mode, then the 0 prefix) */
  if(M==0){ for(ll i=0;i<w.n-1;i++) buf[bl++]='0'+w.v[i]; hpos=bl; buf[bl++]='0'+wat(0); buf[bl++]='1'; }
  else { for(ll i=0;i<w.n;i++) buf[bl++]='0'+w.v[i]; buf[bl++]='0'; hpos=bl; }
  for(ll i=l.n-1;i>=0;i--){ const char*s=TOK[l.v[i]]; while(*s) buf[bl++]=*s++; }
  buf[bl++]='0';
  ll a=0,b=bl-1; while(a<hpos&&buf[a]=='0')a++; while(b>hpos&&buf[b]=='0')b--;
  char q= M==0?qR:qL;
  if(!mir) printf("%c %.*s %lld\n",q,(int)(b-a+1),buf+a,hpos-a);
  else { printf("%c ",q); for(ll k=b;k>=a;k--) putchar(buf[k]); printf(" %lld\n",b-hpos); }
}
int main(int c,char**v){ int seed=atoi(v[1]); ll N=atoll(v[2]); int mode=atoi(v[3]); buf=malloc(1<<24);
  char qR='D',qL='A'; int mir=0; const char*w0="";
  M=0;
  if(seed==3){ push(&l,0); push(&l,0); push(&l,1); }
  else if(seed==4){ push(&l,0); push(&l,0); w0="11010001"; qR='C'; qL='D'; }
  else if(seed==7){ push(&l,0); push(&l,2); push(&l,1); push(&l,0); w0="11010001"; qR='B'; qL='C'; mir=1; }
  else { push(&l,0); push(&l,0); w0="0001"; qR='C'; qL='D'; mir=1; }
  for(ll k=strlen(w0)-1;k>=0;k--) wpush(w0[k]-'0');
  if(mode==1){ for(ll i=0;i<N;i++){ outcfg(qR,qL,mir); if(stepm()){ printf("HALT\n"); return 0; } } return 0; }
  ll mx111=0,mx1101=0, rvis=0, maxl=0, maxw=0;
  for(ll i=0;i<N;i++){
    if(M==0) rvis++;
    if(c111>mx111) mx111=c111; if(c1101>mx1101) mx1101=c1101; if(l.n>maxl) maxl=l.n; if(w.n>maxw) maxw=w.n;
    if(stepm()){ printf("seed %d: R-configuration not covered (w starts 11, not 1100) at step %lld: w prefix %d%d%d%d |l|=%lld\n",seed,i,wat(0),wat(1),wat(2),wat(3),l.n); return 0; } }
  printf("seed %d: RUN %lld steps; R visits %lld; max count in w: 111 %lld, 1101 %lld; max |l| %lld, max |w| %lld\n",seed,N,rvis,mx111,mx1101,maxl,maxw); }
