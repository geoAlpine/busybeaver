/* agAF_round1.c (agent AF, 2026-12-19): ONE ROUND from every small round start. Every round start DL(L,[r]) with L over digits 0..4,
 * |L| <= NMAX, satisfying I (no (0,0) at positions >= 1), K (no (3,0) at positions >= 1) and Lemma B at the top (top two digits not (0,0),
 * not (2,0)), r in {0,1}: run one exact T1 round (rules copied from agAB_seg1.c) and count halts and violations of I and K in the result;
 * print the first 40 starts that break I or K.   cc -O2 -o _build/agAF_round1 agAF_round1.c && nice -n 19 ./_build/agAF_round1 10 */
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
  for(ll s=0;s<100000000;s++){ if(stepm()) return 1; if(ev==1||ev==2) return 0; }
  return 6; }

/* enumerate all round-start words L (digits 0..4, top first, |L| <= NMAX) satisfying I and K (no (0,0) and no (3,0) at positions >= 1)
   with r in {0,1}; run one round; print the shortest words for each outcome (halt, K-a, K-b, K-c) */
static int I_(ll*l,int n){ for(int i=1;i+1<n;i++) if(l[i]==0&&l[i+1]==0) return 0; return 1; }
static int K_(ll*l,int n){ for(int i=1;i+1<n;i++) if(l[i]==3&&l[i+1]==0) return 0; return 1; }
int main(int c,char**v){ int NM=atoi(v[1]); ll cnt[8]={0}; int shown[8]={0}; ll tot=0;
  for(int n=0;n<=NM;n++){ ll lim=1; for(int i=0;i<n;i++) lim*=5;
    for(ll x=0;x<lim;x++){ ll l[32]; ll y=x; for(int i=0;i<n;i++){ l[i]=y%5; y/=5; }
      if(!I_(l,n)||!K_(l,n)) continue; if(n>=2 && (l[0]==0||l[0]==2) && l[1]==0) continue;
      for(int r=0;r<2;r++){ L.n=0; for(int i=n-1;i>=0;i--) push(&L,l[i]); tot++;
        int res=round1(r); if(res==0){ ll t[4096]; int m=L.n; for(int i=0;i<m;i++) t[i]=L.v[m-1-i]; if(!I_(t,m)) res=5; else if(!K_(t,m)) res=7; } cnt[res]++;
        if((res==1||res==5||res==7)&&shown[res]<40){ shown[res]++; printf("%s: r=%d L=",res==1?"HALT":res==5?"notI":"notK",r); for(int i=0;i<n;i++) printf("%lld ",l[i]); printf("\n"); } } } }
  printf("round starts tested %lld: ok %lld, halt %lld, notI %lld notK %lld\n",tot,cnt[0],cnt[1],cnt[5],cnt[7]); }
