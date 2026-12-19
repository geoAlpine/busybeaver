/* agAN_pathchk.c (agent AN, 2026-12-19): independent check of an abstract path produced by agAN_tok / agAN_tokN.
 * For each consecutive pair (w, w') of abstract words, it searches for a CONCRETE configuration c in gamma(w)
 * (random small run lengths and L values inside the classes) whose concrete successor (stack rules copied
 * from agAL_b4.c, not from agAN_tok*.c) lies in gamma(w').  The last word must be one on which a halting rule
 * fires (checked the same way: some concrete c in gamma(last) halts).
 * This confirms each step is a genuine one-step transition of the abstraction (exists-exists), i.e. the path is
 * a path of the abstract system; it does NOT claim the whole path is realisable by one concrete run.
 * usage: agAN_pathchk N VL PATHFILE      (N=0: agAN_tok encoding: L letters zotPOT, R '1' = one 1, '+' = 1^j j>=1)
 *        PATHFILE: one abstract word per line, start first.  MACH is 6.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); } s->v[s->n++]=x; }
static void bump(St*s){ if(s->n==0) push(s,0); else s->v[s->n-1]++; }
static void ones(St*s, ll k){ for(ll i=0;i<k;i++) push(s,1); }
static ll pop(St*s){ return s->v[--s->n]; }
static St L,R; static int M;
#define TOP(s) ((s).v[(s).n-1])
static int stepm(void){ /* copied from agAL_b4.c (MACH 6) */
  ll a,d,k;
  switch(M){
  case 0:
    if(R.n==0){ bump(&L); M=1; return 0; }
    d=TOP(R);
    if(d==0){ pop(&R); bump(&L); bump(&L); M=2; return 0; }
    if(d==1 && R.n==1){ pop(&R); bump(&L); bump(&L); M=4; return 0; }
    if(d==1){ pop(&R); bump(&L); bump(&L); bump(&L); return 0; }
    if(d==2 && R.n==1){ pop(&R); bump(&L); bump(&L); return 0; }
    if(d==2){ pop(&R); TOP(R)++; bump(&L); bump(&L); bump(&L); M=3; return 0; }
    TOP(R)=d-3; bump(&L); bump(&L); bump(&L); M=1; return 0;
  case 1:
    if(R.n==0 && L.n==0){ M=2; return 0; }
    if(R.n==0){ push(&R,0); M=3; return 0; }
    d=TOP(R);
    if(d==0 && L.n==0){ pop(&R); M=3; return 0; }
    if(d==0){ pop(&R); push(&L,0); M=0; return 0; }
    if(d==1 && R.n==1 && L.n==0){ pop(&R); M=0; return 0; }
    if(d==1 && R.n==1){ pop(&R); push(&L,0); return 0; }
    if(d==1){ pop(&R); TOP(R)++; push(&L,0); M=3; return 0; }
    TOP(R)=d-2; push(&L,0); return 0;
  case 2:
    if(L.n==0){ bump(&R); M=3; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ bump(&L); bump(&R); ones(&R,k); M=1; return 0; }
    if(a%3==1){ push(&L,a); return 1; }
    bump(&R); ones(&R,k+1); M=3; return 0;
  case 3:
    if(R.n==0 && L.n==0){ M=4; return 0; }
    if(R.n==0){ a=pop(&L); if(a==0){ M=1; return 0; } push(&L,a-1); M=2; return 0; }
    if(L.n==0){ push(&L,0); M=0; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ push(&R,0); ones(&R,k); return 0; }
    if(a%3==1){ bump(&L); push(&R,0); ones(&R,k); M=1; return 0; }
    push(&L,a); return 1;
  case 4:
    if(R.n==0){ bump(&L); M=0; return 0; }
    if(L.n==0){ TOP(R)++; M=3; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ bump(&L); TOP(R)++; ones(&R,k); M=1; return 0; }
    if(a%3==1){ push(&L,a); return 1; }
    TOP(R)++; ones(&R,k+1); M=3; return 0; }
  return 1; }
static int N, VL;
static unsigned long long rs=88172645463325252ull; static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (unsigned)rs; }
/* L letter -> random value in its class */
static ll lval(char x){
  if(N==0){ switch(x){ case 'z': return 0; case 'o': return 1; case 't': return 2; case 'P': return 3*(1+rnd()%4); case 'O': return 1+3*(1+rnd()%4); case 'T': return 2+3*(1+rnd()%4);} return -1; }
  if(x>='U'&&x<='W'){ int r=x-'U'; return VL+r+3*(rnd()%4); } return x-'a'; }
static int lmatch(char x, ll v){
  if(N==0){ switch(x){ case 'z': return v==0; case 'o': return v==1; case 't': return v==2; case 'P': return v>=3&&v%3==0; case 'O': return v>=4&&v%3==1; case 'T': return v>=5&&v%3==2;} return 0; }
  if(x>='U'&&x<='W') return v>=VL && v%3==x-'U'; return v==x-'a'; }
/* R letters: digit '0'+d (d!=1), run letters */
static int isrun(char x){ return x=='+' || (N==0 ? x=='1' : (x>='a' && x<='z')); }
static int runmin(char x){ if(x=='+') return N==0?1:N; if(N==0) return 1; return x-'a'+1; }
static int runexact(char x){ return x!='+'; }
static int build(const char*w){ /* fills L,R,M with a random concretisation; returns 0 on parse error */
  L.n=R.n=0; const char *m=strpbrk(w,"ABCDE"); if(!m) return 0;
  for(const char*p=w;p<m;p++) push(&L,lval(*p)); M=*m-'A';
  int n=strlen(m+1); for(int i=n-1;i>=0;i--){ char x=m[1+i]; if(isrun(x)){ int len=runmin(x); if(!runexact(x)) len+=rnd()%3; for(int j=0;j<len;j++) push(&R,1); } else push(&R,x-'0'); }
  return 1; }
/* does the concrete (L,M,R) lie in gamma(w)? */
static int memb(const char*w){
  const char *m=strpbrk(w,"ABCDE"); if(M!=*m-'A') return 0; ll nl=m-w; if(nl!=L.n) return 0;
  for(ll i=0;i<nl;i++) if(!lmatch(w[i],L.v[i])) return 0;
  /* R top-first vs letters; runs greedy-exact: a run letter must match a maximal block of 1s (adjacent run letters were merged) */
  const char *x=m+1; ll i=R.n-1;
  while(*x){ if(isrun(*x)){ ll c=0; while(i>=0 && R.v[i]==1){ c++; i--; } if(c<runmin(*x)) return 0; if(runexact(*x) && c!=runmin(*x)) return 0; }
    else { if(i<0 || R.v[i]!=*x-'0' || R.v[i]==1) return 0; i--; } x++; }
  return i<0; }
int main(int c,char**v){
  if(c<4){ fprintf(stderr,"usage: agAN_pathchk N VL PATHFILE\n"); return 2; }
  N=atoi(v[1]); VL=atoi(v[2]); FILE*f=fopen(v[3],"r"); if(!f){ perror(v[3]); return 2; }
  static char a[512], b[512]; if(!fgets(a,512,f)) return 2; a[strcspn(a,"\n")]=0;
  long n=0, bad=0;
  while(fgets(b,512,f)){ b[strcspn(b,"\n")]=0; n++; int ok=0;
    for(int t=0;t<20000 && !ok;t++){ if(!build(a)){ printf("parse %s\n",a); return 2; } if(stepm()) continue; if(memb(b)) ok=1; }
    if(!ok){ bad++; if(bad<10) printf("NO CONCRETE WITNESS for step %ld: %s -> %s\n",n,a,b); }
    strcpy(a,b); }
  int hok=0; for(int t=0;t<20000 && !hok;t++){ build(a); if(stepm()) hok=1; }
  printf("steps %ld, steps without concrete witness %ld, last word %s: %s\n",n,bad,a,hok?"a halting rule fires on a concretisation":"NO HALT");
  return (bad||!hok); }
