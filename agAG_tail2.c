/* agAG_tail2.c (agent AG, 2026-12-19): T1 orbit; at each round start splits L (top first) into 0-separated segments and prints,
 * whenever it changes, the TAIL = L from the first segment (after the top one) that is not 1^a X 1^b with X in {2,4} and b >= 1,
 * together with the number of standard segments above it.
 * T1 orbit (stepm copied from agAF_chain.c / agAB_seg1.c). At every round start prints
 * round index, r, |L| and L run-length compressed (top first, 1^n written as 1^n) for non-chain rounds and their neighbours.
 *   cc -O2 -o _build/agAG_log agAG_log.c && nice -n 19 ./_build/agAG_log N seed mode */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static St L,R,P,Wk; static int M;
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

static ll *A_,*B_; static ll cap_;
static ll parse(ll *posW){
  ll n=L.n, p=0;
  #define D(q) (L.v[n-1-(q)])
  if(n<1 || D(0)!=0) return 0; p=1; ll k=0;
  for(;;){ ll a=0; while(p<n && D(p)==1){ a++; p++; } if(p>=n) return 0; ll X=D(p); p++;
    if(k+1>=cap_){ cap_=cap_?2*cap_:1024; A_=realloc(A_,cap_*sizeof(ll)); B_=realloc(B_,cap_*sizeof(ll)); }
    A_[k]=a;
    if(X==4){ k++; *posW=p; return k; }
    if(X!=2) return 0;
    ll b=0; while(p<n && D(p)==1){ b++; p++; } if(b<1) return 0; if(p>=n || D(p)!=0) return 0; p++; B_[k]=b; k++; }
}
static void dumpL(void){ ll n=L.n; for(ll q=n-1;q>=0;){ if(L.v[q]==1){ ll c=0; while(q>=0&&L.v[q]==1){c++;q--;} if(c==1) printf(" 1"); else printf(" 1^%lld",c);} else { printf(" %lld",L.v[q]); q--; } } printf("\n"); }


static char cur[1<<16], prev[1<<16];
/* L.v[0] bottom, L.v[n-1] top */
static ll nstd;
static void tailstr(char *out){ ll n=L.n; ll p=n-1; /* skip top symbol (cursor or 3/1) and the first segment up to first 0 */
  /* first segment: from top up to first 0 at position>=1 */
  ll q=p-1; while(q>=0 && L.v[q]!=0) q--; /* q at first 0 below top */
  nstd=0;
  while(q>=0){ /* segment starts at q-1 */ ll s=q-1; ll t=s; ll a=0; while(t>=0&&L.v[t]==1){a++;t--;} if(t<0) break; ll X=L.v[t]; if(X!=2&&X!=4) break; t--; ll b=0; while(t>=0&&L.v[t]==1){b++;t--;} if(b<1) break; if(t<0) break; if(L.v[t]!=0) break; nstd++; q=t; }
  char *o=out; *o=0; ll start=q; 
  for(ll p2=start;p2>=0;){ if(L.v[p2]==1){ ll c=0; while(p2>=0&&L.v[p2]==1){c++;p2--;} o+=sprintf(o," 1^%lld",c);} else { o+=sprintf(o," %lld",L.v[p2]); p2--; } if(o-out>60000) break; } }
int main(int c,char**v){ ll N=atoll(v[1]); int seed=atoi(v[2]);
  M=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
  ll rounds=0; prev[0]=0;
  for(ll i=0;i<N;i++){
    if(stepm()){ printf("HALT\n"); return 0; }
    if(ev==1||ev==2){ rounds++; int rr=ev-1; tailstr(cur); if(strcmp(cur,prev)){ printf("%lld t=%lld r=%d n=%lld std=%lld :%s\n",rounds,i,rr,L.n,nstd,cur); strcpy(prev,cur);} }
  }
  return 0;
}
