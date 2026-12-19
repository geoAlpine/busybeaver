/* agAG_seq.c (agent AG, 2026-12-19): T1 orbit; at non-chain rounds, their neighbours and every 256th round start
 * splits L (top first) at the 0 digits into segments and prints the distinct SEQUENCES of segment shapes, where maximal blocks of
 * standard groups (u2u, u4u, 2u, 4u) are written G, with counts. (Derived from agAG_seg.c.) Counts the segment SHAPES (runs of 1 written u, digits as is),
 * separately for the top segment, inner segments and the bottom segment. T1 orbit (stepm copied from agAF_chain.c / agAB_seg1.c). At every round start prints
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


#define MAXQ 20000
static char seqs[MAXQ][256]; static ll qc[MAXQ], qf[MAXQ]; static int nq;
static void scan(ll rd,int rr){ ll n=L.n; ll p=n-1; int segi=0; char buf[64]; int bl=0; char out[256]; int ol=0; int lastG=0;
  ol+=sprintf(out,"r%d:",rr);
  while(p>=-1){
    if(p==-1 || (L.v[p]==0 && !(p==n-1))){ buf[bl]=0; const char *z = bl?buf:"e";
      int isG = segi>0 && (!strcmp(z,"u2u")||!strcmp(z,"u4u")||!strcmp(z,"2u")||!strcmp(z,"4u"));
      if(isG){ if(!lastG && ol<240) ol+=sprintf(out+ol," G"); lastG=1; }
      else { if(ol<240) ol+=sprintf(out+ol," %s",z); lastG=0; }
      segi++; bl=0; if(p==-1) break; p--; continue; }
    if(L.v[p]==1){ while(p>=0&&L.v[p]==1) p--; if(bl<60) buf[bl++]='u'; continue; }
    if(bl<60) buf[bl++]='0'+L.v[p]; p--; }
  out[ol]=0;
  for(int i=0;i<nq;i++) if(!strcmp(seqs[i],out)){ qc[i]++; return; }
  if(nq<MAXQ){ strcpy(seqs[nq],out); qc[nq]=1; qf[nq]=rd; nq++; }
}
int main(int c,char**v){ ll N=atoll(v[1]); int seed=atoi(v[2]);
  M=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
  ll rounds=0; int prevnc=0;
  for(ll i=0;i<N;i++){
    if(stepm()){ printf("HALT\n"); return 0; }
    if(ev==1||ev==2){ rounds++; ll pw; ll k=parse(&pw); int nc=(k==0);
      if(nc||prevnc||(rounds%256)==0) scan(rounds,ev-1);
      prevnc=nc; }
  }
  printf("seed %d N %lld rounds %lld distinct %d\n",seed,N,rounds,nq);
  for(int i=0;i<nq;i++) printf("%6lld %8lld  %s\n",qc[i],qf[i],seqs[i]);
  return 0;
}
