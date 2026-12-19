/* agAO_rle.c (agent AO, 2026-12-19): run-length-encoded version of the agAL_b4.c stack system (#6 / #7 rules,
 * #6 labels), for logging eras far beyond direct simulation.
 *   Each stack is a list of (value, count) blocks; the only accelerated rule is
 *   A on a block of c digits 1 with something below it:  A(L, 1^c::d::R) -> A(bump^{3c} L, d::R)
 *   (c applications of A(L,1::d::R)->A(bump^3 L,d::R); exact because every intermediate R has >=2 entries).
 *   ones(k) pushes one block (1,k). Everything else is the agAL_b4 rule applied to the top entry.
 * Era boundary = mode A with R = [] (then the whole configuration is L).
 * usage: agAO_rle MACH MAXERAS [MAXMACRO]   prints "E i t sw L: top..bottom" at every era boundary
 *   t = macro steps of the agAL_b4 system (counting each accelerated A step), sw = sweeps (D with L=[] and R!=[]).
 *   env BATCH=1: read L vectors from stdin, print the image of each after one era (MAXMACRO bounds each).
 *   env TRACE=1 also prints sweep starts. env START="x_top .. x_bottom" starts at the era boundary A(L,[]).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v, *c; ll n, cap, tot; } St;   /* blocks v[i] x c[i]; top = n-1; tot = total entries */
static void grow(St*s){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); s->c=realloc(s->c,s->cap*sizeof(ll)); if(!s->v||!s->c){fprintf(stderr,"oom\n");exit(2);} }
static void pushn(St*s, ll x, ll k){ if(k<=0) return; if(s->n && s->v[s->n-1]==x){ s->c[s->n-1]+=k; s->tot+=k; return; } if(s->n==s->cap) grow(s); s->v[s->n]=x; s->c[s->n]=k; s->n++; s->tot+=k; }
static void push(St*s, ll x){ pushn(s,x,1); }
static ll top(St*s){ return s->v[s->n-1]; }
static ll pop(St*s){ ll x=s->v[s->n-1]; if(--s->c[s->n-1]==0) s->n--; s->tot--; return x; }
static void settop(St*s, ll x){ pop(s); push(s,x); }
static void bump(St*s){ if(s->tot==0) push(s,0); else settop(s, top(s)+1); }
static St L,R; static int M, MACH; static ll T=0;
#define OVF(x) do{ if((x)>(1LL<<61)){ fprintf(stderr,"overflow\n"); exit(3);} }while(0)
static int stepm(void){
  ll a,d,k;
  switch(M){
  case 0: /* A */
    if(R.tot==0){ bump(&L); M=1; T++; return 0; }
    d=top(&R);
    if(d==1 && R.tot>1 && L.tot>0){ ll c=R.c[R.n-1]; if(c==R.tot) c--; /* keep the last 1 if nothing is below */
      if(c>=1){ R.c[R.n-1]-=c; R.tot-=c; if(R.c[R.n-1]==0) R.n--; a=top(&L)+3*c; OVF(a); settop(&L,a); T+=c; return 0; } }
    T++;
    if(d==0){ pop(&R); bump(&L); bump(&L); M=2; return 0; }
    if(d==1 && R.tot==1){ pop(&R); bump(&L); bump(&L); M=4; return 0; }
    if(d==1){ pop(&R); bump(&L); bump(&L); bump(&L); return 0; }
    if(d==2 && R.tot==1){ pop(&R); bump(&L); bump(&L); return 0; }
    if(d==2){ pop(&R); bump(&R); bump(&L); bump(&L); bump(&L); M=3; return 0; }
    settop(&R,d-3); bump(&L); bump(&L); bump(&L); M=1; return 0;
  case 1: /* B */
    T++;
    if(R.tot==0 && L.tot==0){ M=2; return 0; }
    if(R.tot==0){ push(&R,0); M=3; return 0; }
    d=top(&R);
    if(d==0 && L.tot==0){ pop(&R); M=3; return 0; }
    if(d==0){ pop(&R); push(&L,0); M=0; return 0; }
    if(d==1 && R.tot==1 && L.tot==0){ pop(&R); M=0; return 0; }
    if(d==1 && R.tot==1){ pop(&R); push(&L,0); return 0; }
    if(d==1){ pop(&R); bump(&R); push(&L,0); M=3; return 0; }
    settop(&R,d-2); push(&L,0); return 0;
  case 2: /* C */
    T++;
    if(L.tot==0){ bump(&R); M=3; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ bump(&L); bump(&R); pushn(&R,1,k); M=1; return 0; }
    if(a%3==1){ push(&L,a); return 1; }
    bump(&R); pushn(&R,1,k+1); M=3; return 0;
  case 3: /* D */
    T++;
    if(R.tot==0 && L.tot==0){ M=4; return 0; }
    if(R.tot==0){
      if(MACH==6){ a=pop(&L); if(a==0){ M=1; return 0; } push(&L,a-1); M=2; return 0; }
      a=pop(&L); k=a/3;
      if(a%3==0){ push(&R,0); pushn(&R,1,k); return 0; }
      if(a%3==1){ bump(&L); push(&R,0); pushn(&R,1,k); M=1; return 0; }
      push(&L,a); return 1;
    }
    if(L.tot==0){ push(&L,0); M=0; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ push(&R,0); pushn(&R,1,k); return 0; }
    if(a%3==1){ bump(&L); push(&R,0); pushn(&R,1,k); M=1; return 0; }
    push(&L,a); return 1;
  case 4: /* E */
    T++;
    if(R.tot==0){ bump(&L); M=0; return 0; }
    if(L.tot==0){ bump(&R); M=3; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ bump(&L); bump(&R); pushn(&R,1,k); M=1; return 0; }
    if(a%3==1){ push(&L,a); return 1; }
    bump(&R); pushn(&R,1,k+1); M=3; return 0;
  }
  return 1;
}
static void prL(void){ for(ll i=L.n-1;i>=0;i--) for(ll j=0;j<L.c[i];j++) printf(" %lld",L.v[i]); }
static void prR(void){ ll run=0; for(ll i=R.n-1;i>=0;i--){ if(R.v[i]==1){ run+=R.c[i]; continue; } for(ll j=0;j<R.c[i];j++){ printf(" %lld.%lld",run,R.v[i]); run=0; } } if(run) printf(" %lld.$",run); }
static int batch(ll maxT){ /* stdin: one L vector (top..bottom) per line; prints its image after one era, or HALT/TIMEOUT */
  static char buf[1<<16];
  while(fgets(buf,sizeof buf,stdin)){
    ll tmp[4096]; int nt=0; char *t=strtok(buf," \n"); while(t){ tmp[nt++]=atoll(t); t=strtok(NULL," \n"); }
    L.n=L.tot=0; R.n=R.tot=0; for(int j=nt-1;j>=0;j--) push(&L,tmp[j]); M=0; T=0; ll sw=0; int first=1, done=0;
    while(T<maxT){
      if(M==0 && R.tot==0 && !first){ printf("sw=%lld L:",sw); prL(); printf("\n"); done=1; break; }
      first=0;
      if(M==3 && L.tot==0 && R.tot) sw++;
      if(stepm()){ printf("HALT t=%lld\n",T); done=1; break; }
    }
    if(!done) printf("TIMEOUT\n");
  }
  return 0;
}
int main(int argc,char**argv){
  MACH=atoi(argv[1]); ll maxe=atoll(argv[2]); ll maxT=argc>3?atoll(argv[3]):(ll)4e18; int tr=getenv("TRACE")!=NULL;
  ll sw=0, e=0;
  if(getenv("BATCH")) return batch(maxT);
  if(getenv("START")){ /* L top..bottom, mode A, R=[] (an era boundary) */
    ll tmp[4096]; int nt=0; char *q=strdup(getenv("START")), *t=strtok(q," "); while(t){ tmp[nt++]=atoll(t); t=strtok(NULL," "); }
    for(int j=nt-1;j>=0;j--) push(&L,tmp[j]); M=0; }
  else { push(&L,0); M=(MACH==6)?1:0; }
  while(T<maxT){
    if(M==0 && R.tot==0){ printf("E %lld t=%lld sw=%lld L:",e,T,sw); prL(); printf("\n"); fflush(stdout); if(++e>=maxe) return 0; }
    if(M==3 && L.tot==0 && R.tot){ sw++; if(tr){ printf("S t=%lld:",T); prR(); printf("\n"); } }
    if(stepm()){ printf("HALT t=%lld\n",T); return 0; }
  }
  return 0;
}
