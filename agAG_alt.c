/* agAG_alt.c (agent AG, 2026-12-19): T1 orbit; at non-chain rounds, their neighbours and every 256th round start
 * splits L (top first) at the 0 digits into segments and checks the ALTERNATION of the marks: writing L (top first) as
 * m0 1^n1 m1 1^n2 m2 ..., marks m in {0,2,3,4}; standard form: m_even in {0,3}, m_odd in {2,4}. Prints counts of rounds by
 * (r, standard or not), and the distinct local contexts (marks and whether the runs are 0) of the first violation. Counts the segment SHAPES (runs of 1 written u, digits as is),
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


static ll mk[1<<20], rn[1<<20]; static ll nm;
static void marks(void){ ll n=L.n; ll p=n-1; nm=0; ll run=0; rn[0]=0;
  /* rn[i] = run of 1s right after mark i */
  while(p>=0){ if(L.v[p]==1){ run++; p--; continue; } if(nm>0) rn[nm-1]=run; else if(run) { /* leading run before first mark */ } mk[nm++]=L.v[p]; run=0; p--; if(nm>=(1<<20)) break; }
  if(nm>0) rn[nm-1]=run; }
#define MAXC 2000
static char ctx[MAXC][128]; static ll cc[MAXC], cf[MAXC]; static int ncx;
static ll tot[2][2];
int main(int c,char**v){ ll N=atoll(v[1]); int seed=atoi(v[2]);
  M=0; if(seed==5) push(&L,1); else { push(&L,0); push(&L,0); }
  ll rounds=0; int prevnc=0;
  for(ll i=0;i<N;i++){
    if(stepm()){ printf("HALT\n"); return 0; }
    if(ev==1||ev==2){ rounds++; ll pw; ll k=parse(&pw); int nc=(k==0); int rr=ev-1;
      if(nc||prevnc||(rounds%64)==0){
        /* leading 1-run: L top is 1 -> nonstandard (transient) */
        int lead1 = L.n && L.v[L.n-1]==1;
        marks(); ll bad=-1;
        if(!lead1) for(ll q=0;q<nm;q++){ int m=mk[q]; int ok = (q%2==0)? (m==0||m==3) : (m==2||m==4); if(!ok){ bad=q; break; } }
        int st = (!lead1 && bad<0);
        tot[rr][st]++;
        if(!st){ char b[128]; int bl=0; bl+=sprintf(b,"r%d %s pos%s:",rr,lead1?"lead1":"",(bad>=0&&bad%2)?"odd":"even");
          if(!lead1){ for(ll q=(bad>=3?bad-3:0); q<nm && q<=bad+3 && bl<110; q++) bl+=sprintf(b+bl," %s%lld%s",q==bad?"[":"",mk[q],q==bad?"]":""), bl+=sprintf(b+bl,"%s",rn[q]?" u":""); }
          int f=0; for(int t=0;t<ncx;t++) if(!strcmp(ctx[t],b)){ cc[t]++; f=1; break; }
          if(!f && ncx<MAXC){ strcpy(ctx[ncx],b); cc[ncx]=1; cf[ncx]=rounds; ncx++; } }
      }
      prevnc=nc; }
  }
  printf("seed %d N %lld rounds %lld: r0 std %lld nonstd %lld; r1 std %lld nonstd %lld\n",seed,N,rounds,tot[0][1],tot[0][0],tot[1][1],tot[1][0]);
  for(int t=0;t<ncx;t++) printf("%6lld %8lld  %s\n",cc[t],cf[t],ctx[t]);
  return 0;
}
