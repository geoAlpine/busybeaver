/* agAO_jump.c (agent AO, 2026-12-19): agAO_rle.c plus a sweep-skipping ("odometer jump") acceleration.
 * At a sweep start D([],R) the top of R is read as 1^r0 D1 1^a1 D2 1^a2 ... where Di = maximal block of non-1 entries.
 * Standard digits: [0]=0, [2]=1, [0,2]=2, [3]=3. If D1..Dk are standard (and a run follows Dk), N sweeps act as
 *   r0 += N; digit value vector (base 4, D1 least significant) += N without carry out of Dk;
 *   with base_i = a_i + c(v_i) (c = 0,1,2,2 for v = 0,1,2,3): base_i -= (number of wraps of Di).
 * N is chosen so that no carry leaves Dk and every base_i stays >= 4 (so every run stays >= 2 throughout).
 * This rule is derived from the agAL_b4 rules (see AGAO_2026-12-19.md) and is checked against agAO_rle.c
 * (equal era vectors and sweep counts) rather than trusted. Macro-step counts t are NOT maintained (printed as -1 after a jump).
 * Original header: run-length-encoded version of the agAL_b4.c stack system (#6 / #7 rules,
 * #6 labels), for logging eras far beyond direct simulation.
 *   Each stack is a list of (value, count) blocks; the only accelerated rule is
 *   A on a block of c digits 1 with something below it:  A(L, 1^c::d::R) -> A(bump^{3c} L, d::R)
 *   (c applications of A(L,1::d::R)->A(bump^3 L,d::R); exact because every intermediate R has >=2 entries).
 *   ones(k) pushes one block (1,k). Everything else is the agAL_b4 rule applied to the top entry.
 * Era boundary = mode A with R = [] (then the whole configuration is L).
 * usage: agAO_rle MACH MAXERAS [MAXMACRO]   prints "E i t sw L: top..bottom" at every era boundary
 *   t = macro steps of the agAL_b4 system (counting each accelerated A step), sw = sweeps (D with L=[] and R!=[]).
 *   env BATCH=1: read L vectors from stdin, print the image of each after one era (MAXMACRO bounds the loop iterations of each).
 *   env TRACE=1 also prints sweep starts. env START="x_top .. x_bottom" starts at the era boundary A(L,[]).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef __int128 ll;   /* 128-bit values and counts (agAO_jump only) */
static char *S(ll x){ static char buf[16][48]; static int w=0; char *b=buf[w++&15]; char t[48]; int n=0, neg=x<0; unsigned __int128 u=neg?-(unsigned __int128)x:(unsigned __int128)x;
  do{ t[n++]='0'+(int)(u%10); u/=10; }while(u); int p=0; if(neg) b[p++]='-'; while(n) b[p++]=t[--n]; b[p]=0; return b; }
static ll A2I(const char*s){ ll x=0; int neg=0; while(*s==' ') s++; if(*s=='-'){neg=1;s++;} while(*s>='0'&&*s<='9'){ x=x*10+(*s-'0'); s++; } return neg?-x:x; }
typedef struct { ll *v, *c; ll n, cap, tot; } St;   /* blocks v[i] x c[i]; top = n-1; tot = total entries */
static void grow(St*s){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); s->c=realloc(s->c,s->cap*sizeof(ll)); if(!s->v||!s->c){fprintf(stderr,"oom\n");exit(2);} }
static void pushn(St*s, ll x, ll k){ if(k<=0) return; if(s->n && s->v[s->n-1]==x){ s->c[s->n-1]+=k; s->tot+=k; return; } if(s->n==s->cap) grow(s); s->v[s->n]=x; s->c[s->n]=k; s->n++; s->tot+=k; }
static void push(St*s, ll x){ pushn(s,x,1); }
static ll top(St*s){ return s->v[s->n-1]; }
static ll pop(St*s){ ll x=s->v[s->n-1]; if(--s->c[s->n-1]==0) s->n--; s->tot--; return x; }
static void settop(St*s, ll x){ pop(s); push(s,x); }
static void bump(St*s){ if(s->tot==0) push(s,0); else settop(s, top(s)+1); }
typedef __int128 i128;
static St L,R; static int M, MACH; static ll T=0; static int jumped=0;
#define KMAX 60
static ll jumps=0;
/* try a jump at a sweep start; returns number of sweeps skipped (0 = none) */
static ll tryjump(void){
  if(R.n<2 || R.v[R.n-1]!=1) return 0;
  ll r0=R.c[R.n-1]; ll bi=R.n-2;              /* block index below r0 */
  int k=0; int val[KMAX]; ll run[KMAX]; ll endblk=-1;
  while(k<KMAX && bi>=0){
    /* read digit: blocks of non-1 values */
    int tok[4]; int nt=0; ll b=bi; int ok=1;
    while(b>=0 && R.v[b]!=1){ for(ll q=0;q<R.c[b];q++){ if(nt<3) tok[nt]=(int)R.v[b]; nt++; } b--; }
    if(b<0) break;                               /* no run below: bottom region */
    int v=-1;
    if(nt==1 && tok[0]==0) v=0; else if(nt==1 && tok[0]==2) v=1; else if(nt==2 && tok[0]==0 && tok[1]==2) v=2; else if(nt==1 && tok[0]==3) v=3;
    if(v<0) ok=0;
    if(!ok) break;
    val[k]=v; run[k]=R.c[b]; k++; endblk=b; bi=b-1;
  }
  if(k==0) return 0;
  static const int cc[4]={0,1,2,2};
  /* best prefix: for k' digits, N <= 4^k' - V_k' - 1 and N <= (base_i-3)*4^(i+1) - V_(i+1) - 1 for i<k' */
  i128 Nmax=-1, runmin=(i128)1<<100, Vi=0, p=1; int kbest=0;
  for(int i=0;i<k;i++){ Vi+=(i128)val[i]*p; p*=4; ll base=run[i]+cc[val[i]];
    i128 lim; if((i128)(base-3) > (((i128)1<<124)/p)) lim=(i128)1<<124; else lim=(i128)(base-3)*p - Vi - 1;
    if(lim<runmin) runmin=lim;
    i128 cand=p-Vi-1; if(runmin<cand) cand=runmin;
    if(cand>Nmax){ Nmax=cand; kbest=i+1; } }
  if(kbest<k){ k=kbest; /* recompute endblk for the shorter prefix */
    ll b2=R.n-2; for(int i=0;i<k;i++){ while(R.v[b2]!=1) b2--; endblk=b2; b2--; } }
  i128 V=0; p=1; for(int i=0;i<k;i++){ V+=(i128)val[i]*p; p*=4; }
  if(Nmax<8) return 0;
  ll N=Nmax; if(N>((ll)1<<120)) N=(ll)1<<120;
  /* new state */
  int nv[KMAX]; ll nrun[KMAX]; i128 W=V+N; p=1; Vi=0;
  for(int i=0;i<k;i++){ i128 Vi_new; Vi+=(i128)val[i]*p; p*=4;
    ll wraps=(ll)((Vi+N)/p); nv[i]=(int)((W/(p/4))%4); ll base=run[i]+cc[val[i]]-wraps; nrun[i]=base-cc[nv[i]]; (void)Vi_new;
    if(nrun[i]<2){ fprintf(stderr,"jump bug\n"); exit(4);} }
  /* pop blocks endblk..top, rebuild */
  for(ll b=R.n-1;b>=endblk;b--){ R.tot-=R.c[b]; } R.n=endblk;
  for(int i=k-1;i>=0;i--){ pushn(&R,1,nrun[i]); if(nv[i]==0) push(&R,0); else if(nv[i]==1) push(&R,2); else if(nv[i]==2){ push(&R,2); push(&R,0);} else push(&R,3); }
  pushn(&R,1,r0+N);
  jumps++; jumped=1;
  return N;
}
#define OVF(x) do{ if((x)>((ll)1<<125)){ fprintf(stderr,"overflow\n"); exit(3);} }while(0)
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
static void prL(void){ for(ll i=L.n-1;i>=0;i--) for(ll j=0;j<L.c[i];j++) printf(" %s",S(L.v[i])); }
static void prR(void){ ll run=0; for(ll i=R.n-1;i>=0;i--){ if(R.v[i]==1){ run+=R.c[i]; continue; } for(ll j=0;j<R.c[i];j++){ printf(" %s.%s",S(run),S(R.v[i])); run=0; } } if(run) printf(" %s.$",S(run)); }
static int nojump=0; static ll maxsep=-1;
static int batch(ll maxT){ /* stdin: one L vector (top..bottom) per line; prints its image after one era, or HALT/TIMEOUT */
  static char buf[1<<16];
  while(fgets(buf,sizeof buf,stdin)){
    ll tmp[4096]; int nt=0; char *t=strtok(buf," \n"); while(t){ tmp[nt++]=A2I(t); t=strtok(NULL," \n"); }
    if(getenv("MAXSEP") && maxsep>=0) fprintf(stderr,"maxsep %s\n",S(maxsep)); maxsep=0;
    L.n=L.tot=0; R.n=R.tot=0; for(int j=nt-1;j>=0;j--) push(&L,tmp[j]); M=0; T=0; ll sw=0; int first=1, done=0;
    ll it=0;
    while(it++<maxT){
      if(M==0 && R.tot==0 && !first){ printf("sw=%s L:",S(sw)); prL(); printf("\n"); done=1; break; }
      first=0;
      if(M==3 && L.tot==0 && R.tot){ sw++; if(!nojump) sw+=tryjump(); }
      if(stepm()){ printf("HALT t=%s\n",S(T)); done=1; break; }
      if(R.n && top(&R)>maxsep) maxsep=top(&R);
    }
    if(!done) printf("TIMEOUT\n");
  }
  if(getenv("MAXSEP")) fprintf(stderr,"maxsep %s\n",S(maxsep));
  return 0;
}
int main(int argc,char**argv){
  MACH=atoi(argv[1]); ll maxe=A2I(argv[2]); ll maxT=argc>3?A2I(argv[3]):((ll)1<<126); int tr=getenv("TRACE")!=NULL;
  ll sw=0, e=0;
  nojump=getenv("NOJUMP")!=NULL;
  if(getenv("BATCH")) return batch(maxT);
  if(getenv("START")){ /* L top..bottom, mode A, R=[] (an era boundary) */
    ll tmp[4096]; int nt=0; char *q=strdup(getenv("START")), *t=strtok(q," "); while(t){ tmp[nt++]=A2I(t); t=strtok(NULL," "); }
    for(int j=nt-1;j>=0;j--) push(&L,tmp[j]); M=0; }
  else { push(&L,0); M=(MACH==6)?1:0; }
  while(T<maxT){
    if(M==0 && R.tot==0){ printf("E %s t=%s sw=%s L:",S(e),S(jumped?(ll)-1:T),S(sw)); prL(); printf("\n"); fflush(stdout); if(++e>=maxe) return 0; }
    if(M==3 && L.tot==0 && R.tot){ sw++; if(tr){ printf("S t=%s:",S(T)); prR(); printf("\n"); } if(!nojump){ ll N=tryjump(); sw+=N; } }
    if(stepm()){ printf("HALT t=%s\n",S(T)); return 0; }
  }
  return 0;
}
