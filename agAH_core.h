/* agAH_core.h (agent AH, 2026-12-19): the exact run-length T1 simulator of agAG_rle.c (qstep and helpers copied verbatim,
 * no change), plus helpers to read L as a token list.  Used by agAH_*.c.  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
/* ---------- run-length simulator ---------- */
typedef struct { ll v, c; } Run;           /* c copies of digit v; only v == 1 has c > 1 */
static Run *Q; static ll qn, qcap;         /* Q[qn-1] is the top */
static ll *S; static ll sn, scap;           /* R (top = S[sn-1]) */
static int QM;                              /* 0 = CR, 1 = DL */
static ll QL;                               /* number of digits in L */
static void qgrow(void){ if(qn>=qcap){ qcap=qcap?2*qcap:1024; Q=realloc(Q,qcap*sizeof(Run)); if(!Q){fprintf(stderr,"oom\n");exit(2);} } }
static void spush(ll x){ if(sn>=scap){ scap=scap?2*scap:1024; S=realloc(S,scap*sizeof(ll)); if(!S){fprintf(stderr,"oom\n");exit(2);} } S[sn++]=x; }
static void qpush(ll v, ll c){ if(c<=0) return; QL+=c; if(v==1 && qn && Q[qn-1].v==1){ Q[qn-1].c+=c; return; }
  if(v!=1){ for(ll k=0;k<c;k++){ qgrow(); Q[qn].v=v; Q[qn].c=1; qn++; } return; } qgrow(); Q[qn].v=1; Q[qn].c=c; qn++; }
static ll qpop(void){ ll v=Q[qn-1].v; if(--Q[qn-1].c==0) qn--; QL--; return v; }
static ll qget(int k){ /* k-th digit from the top, -1 if none */ ll i=qn-1; while(i>=0){ if(k<Q[i].c) return Q[i].v; k-=Q[i].c; i--; } return -1; }
static void qinc(void){ if(QL==0) return; ll v=qpop(); qpush(v+1,1); }
static void sinc(void){ if(sn) S[sn-1]++; else spush(0); }
static ll steps; static int qev; static ll Ka,Kb,Kc;
static int qstep(void){ qev=0;
  if(QM==0){
    if(sn==0){ spush(0); QM=1; qev=1; steps++; return 0; }
    ll d=S[sn-1];
    if(d==0){ if(sn==1){ S[0]=1; QM=1; qev=2; steps++; return 0; }
      ll c=S[sn-2];
      if(c>=1 && QL>=2 && qget(0)==3 && qget(1)==0) Ka++;
      sn-=2; qpush(1,c); qinc(); qinc(); steps++; return 0; }
    /* one C4 */
    S[sn-1]=d-1; qinc(); qpush(0,1); steps++;
    ll e=S[sn-1]; if(e>=1){ /* e more C4 on L = 0 X: L = 0 1^e X */ qpop(); qpush(1,e); qpush(0,1); S[sn-1]=0; steps+=e; }
    return 0;
  }
  if(QL==0){ qpush(1,1); QM=0; steps++; return 0; }
  ll a=qget(0);
  if(a==0){
    if(QL==1){ qpop(); sinc(); steps++; return 0; }
    ll b=qget(1);
    if(b==0){ if(QL==2){ qpop(); qpop(); sinc(); spush(0); steps++; return 0; }
      ll z=qget(2); if(z==0) return 1;
      qpop(); qpop(); qpop(); qpush(z-1,1); sinc(); spush(0); steps++; return 0; }
    if(b==1 && sn>0){ /* accelerate: eat the run of 1s below the 0 */
      qpop(); ll n=Q[qn-1].c; qn--; QL-=n; qpush(0,1); S[sn-1]+=n; steps+=n; return 0; }
    qpop(); qpop(); qpush(b-1,1); sinc(); steps++; return 0;   /* D2d */
  }
  if(a==1){
    if(QL==1){ qpop(); spush(1); steps++; return 0; }
    ll b=qget(1);
    if(b==0){
      if(QL>=4 && qget(2)==2 && qget(3)==0) Kb++;
      qpop(); qpop(); qinc(); qpush(0,1);
      if(sn==0){ spush(1); steps++; return 0; }
      ll c=S[sn-1]; sn--; qpush(1,c); qinc(); qinc(); QM=0; steps++; return 0; }
    qpop(); qpop(); qpush(b-1,1); spush(1); steps++; return 0;
  }
  if(a==5 && QL>=2 && qget(1)==0) Kc++;
  qpop(); qpush(a-2,1); qpush(1,1); QM=0; steps++; return 0;
}
static void qinit(int seed){ qn=0; sn=0; QL=0; QM=0; steps=0; if(seed==5) qpush(1,1); else { qpush(0,1); qpush(0,1); } }

/* L as tokens top first: tv[i] digit, tc[i] count (count>1 only for digit 1). returns number of tokens */
static int ltok(ll *tv, ll *tc, int max){ int n=0; for(ll i=qn-1;i>=0 && n<max;i--){ tv[n]=Q[i].v; tc[n]=Q[i].c; n++; } return n; }
static void setL(const ll *tv, const ll *tc, int n){ qn=0; QL=0; for(int i=n-1;i>=0;i--) qpush(tv[i],tc[i]); }
static void printL(FILE*f, const ll*tv,const ll*tc,int n){ for(int i=0;i<n;i++){ if(tv[i]==1) fprintf(f," 1^%lld",tc[i]); else fprintf(f," %lld",tv[i]); } }
/* INIT="tokens top first": each token a digit or 1^n.  Sets DL(L,[1]). returns 1 if INIT was given */
static int init_from_env(void){ const char *p=getenv("INIT"); if(!p) return 0; static ll v[1<<20], c[1<<20]; int n=0;
  while(*p){ while(*p==' ') p++; if(!*p) break; ll d=*p-'0'; p++; ll cnt=1; if(d==1 && *p=='^'){ p++; cnt=atoll(p); while(*p>='0'&&*p<='9') p++; }
    else if(d==1){ /* plain 1 */ } if(d==1 && n && v[n-1]==1){ c[n-1]+=cnt; } else { v[n]=d; c[n]=cnt; n++; } while(*p && *p!=' ') p++; }
  qn=0; QL=0; sn=0; setL(v,c,n); spush(1); QM=1; return 1; }
