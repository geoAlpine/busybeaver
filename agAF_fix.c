/* agAF_fix.c (agent AF, 2026-12-19): least fixpoint of a FACTOR LANGUAGE for the round map of T1 (REDUCED_TARGETS_2026-12-19.md 2.1).
 * A round starts at DL with R = [r] (r in {0,1}; every DL phase is entered by C1 or C2, so this is every DL entry) and ends at the
 * next C1/C2.  A round-start word is  ^ r L $  (L top first).  Alphabet: digits 0,2,3,...,7 as themselves; a run of 1s of length 1
 * as '1', of length >= 2 as 'U' (compression).  S = a set of K-factors of compressed round-start words.  Lang(S) = words all of
 * whose K-factors are in S.  Iteration: enumerate every word of Lang(S) with at most NMAX compressed symbols, instantiate every U
 * with every length in 2..UMAX, run one exact T1 round (rules copied from agAB_seg1.c), and
 *   - if it halts or meets an exception shape (K-a, K-b, K-c of AGAC) or a digit > 7: report it (the factor language is too weak);
 *   - else add the K-factors of the compressed result to S.
 * Repeat until S does not grow.  Seed S = K-factors of the orbit's round starts (first SEEDR rounds).
 * This is a TEST of closure on short words, not a proof (see AGAF_2026-12-19.md).
 *   cc -O2 -o _build/agAF_fix agAF_fix.c && nice -n 19 ./_build/agAF_fix K NMAX UMAX SEEDR SEED */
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
/* exception shapes (AGAC): K-a CR top (3,0) and R = 0::c::_, c>=1; K-b DL top (1,0,2,0); K-c DL top (5,0) */
static int exc(void){ ll n=L.n;
  #define T(k) (n>(k)?TOP(L,k):-1)
  if(M==0 && T(0)==3 && T(1)==0 && R.n>=2 && TOP(R,0)==0 && TOP(R,1)>=1) return 1;
  if(M==1 && T(0)==1 && T(1)==0 && T(2)==2 && T(3)==0) return 2;
  if(M==1 && T(0)==5 && T(1)==0) return 3;
  return 0; }
/* run one round from DL(L,[r]); return 0 ok, 1 halt, 2..4 exception, 5 digit too big, 6 too long */
static int round1(int r){ R.n=0; push(&R,r); M=1;
  for(ll s=0;s<100000000;s++){ int e=exc(); if(e) return 1+e; if(stepm()) return 1; if(ev==1||ev==2) return 0; }
  return 6; }
static int comp(char*buf,int r){ int b=0; buf[b++]='^'; buf[b++]='a'+r; ll k=L.n-1;
  while(k>=0){ if(L.v[k]==1){ ll j=k; while(j>=0&&L.v[j]==1) j--; buf[b++]=(k-j==1)?'1':'U'; k=j; } else { if(L.v[k]>7) return -1; buf[b++]='0'+L.v[k]; k--; } }
  buf[b++]='$'; buf[b]=0; return b; }
/* factor set: hash */
#define HS (1<<20)
static char keys[HS][12]; static int used[HS]; static int K; static ll nS;
static unsigned long hsh(const char*s){ unsigned long h=1469598103934665603UL; for(int i=0;i<K;i++){ h^=(unsigned char)s[i]; h*=1099511628211UL;} return h; }
static int has(const char*s){ unsigned long h=hsh(s)%HS; while(used[h]){ if(!memcmp(keys[h],s,K)) return 1; h=(h+1)%HS; } return 0; }
static int add(const char*s){ unsigned long h=hsh(s)%HS; while(used[h]){ if(!memcmp(keys[h],s,K)) return 0; h=(h+1)%HS; } used[h]=1; memcpy(keys[h],s,K); nS++; return 1; }
static int addall(const char*buf,int b){ int g=0; for(int s=0;s+K<=b;s++) g+=add(buf+s); return g; }
static const char ALPH[]="01U234567"; static int NMAX, UMAX; static ll grew, tested, bad[8]; static int shown;
static char w[64]; static int wl;
static int lens[64];
static void inst(int pos,int r){ /* instantiate U's from pos */
  for(int i=pos;i<wl;i++) if(w[i]=='U'){ for(int u=2;u<=UMAX;u++){ lens[i]=u; inst(i+1,r);} return; }
  /* build L: word symbols w[2..wl-2] top first */
  L.n=0; for(int i=wl-2;i>=2;i--){ char c=w[i]; if(c=='1') push(&L,1); else if(c=='U'){ for(int k=0;k<lens[i];k++) push(&L,1);} else push(&L,c-'0'); }
  tested++;
  int res=round1(r); static char out[1<<16];
  if(res){ bad[res]++; if(shown<12){ shown++; printf("  BAD(%d) from %.*s :",res,wl,w); for(int i=2;i<wl-1;i++) if(w[i]=='U') printf(" U=%d",lens[i]); printf("\n"); } return; }
  int b=comp(out,ev==2); if(b<0){ bad[5]++; return; }
  grew+=addall(out,b);
}
static void dfs(void){ /* w[0..wl) built, all K-factors fully inside are in S */
  if(wl>=K){ /* try closing with $ */ }
  /* close */
  if(wl>=2){ w[wl]='$'; int ok=1; if(wl+1>=K && !has(w+wl+1-K)) ok=0; if(wl+1<K) ok=0; /* short words: require prefix in S as factor? skip */
    if(ok){ wl++; inst(2,w[1]-'a'); wl--; } }
  if(wl-2>=NMAX) return;
  for(const char*a=ALPH;*a;a++){ if(*a=='1'&&wl>0&&(w[wl-1]=='1'||w[wl-1]=='U')) continue; if(*a=='U'&&wl>0&&(w[wl-1]=='1'||w[wl-1]=='U')) continue;
    w[wl]=*a; if(wl+1>=K && !has(w+wl+1-K)) continue; wl++; dfs(); wl--; }
}
int main(int c,char**v){ K=atoi(v[1]); NMAX=atoi(v[2]); UMAX=atoi(v[3]); ll SEEDR=atoll(v[4]); int seed=c>5?atoi(v[5]):1;
  /* seed from orbit */
  L.n=0; R.n=0; M=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
  static char out[1<<22]; ll rounds=0;
  while(rounds<SEEDR){ if(stepm()){ printf("orbit halts?\n"); return 1; } if(ev==1||ev==2){ rounds++; int b=comp(out,ev-1); if(b>0) addall(out,b); } }
  printf("seed %d: %lld rounds, |S| = %lld %d-factors\n",seed,rounds,nS,K);
  for(int it=1;it<=50;it++){ grew=0; tested=0; memset(bad,0,sizeof bad); shown=0;
    w[0]='^'; for(int r=0;r<2;r++){ w[1]='a'+r; wl=2; dfs(); }
    printf("iter %d: tested %lld instances; halt %lld, K-a %lld, K-b %lld, K-c %lld, digit>7 %lld, long %lld; new factors %lld, |S| = %lld\n",it,tested,bad[1],bad[2],bad[3],bad[4],bad[5],bad[6],grew,nS);
    fflush(stdout);
    if(grew==0) break; }
}
