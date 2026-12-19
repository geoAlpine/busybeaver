/* agAH_inv.c (agent AH, 2026-12-19): checker of the level invariant along T1 orbits (AGAH_2026-12-19.md 1, 3).
 * At every round start: raw L = r_0 s_0 r_1 s_1 ... ; junctions = separator 3, or an empty run between (2,0) [J=20] or (0,2) [J=02].
 * Pure-run level = one run h between consecutive junctions u (above), d (below), nothing else between.  "Inner" = d is not the
 * last junction (the level is not bottom-adjacent).
 * Clauses checked:
 *   (IK)  AGAC's I and K at the round start (no (0,0) and no (3,0) at positions >= 1), and max digit <= 4.
 *   (T)   transition table of inner pure levels between consecutive round starts with the same junction count, matched by index
 *         from the bottom:  (u,d,h) -> unchanged | (3,d,h)->(20,d,h) | (20,d,h)->(02,d,h-1) | (02,d,h)->(3,next(d),h),
 *         next: 3->20->02->3.
 *   (C)   c = (h + phi(d) + [u = 02]) mod 3 (phi(3)=1, phi(20)=2, phi(02)=0) is the same before/after (implied by T).
 *   (C01) c in {0,1} for inner pure levels;  counts levels with c = 0 / 1 / 2 and the smallest h seen per class.
 * Modes: orbit ROUNDS seed  |  synth N LEVELS ROUNDS rngseed  (random level descriptions, see synth())
 *   cc -O2 -o _build/agAH_inv agAH_inv.c */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static ll S_[1<<20], Rn[1<<20]; static int ns;
static void build(int n){ ns=0; Rn[0]=0; for(int i=0;i<n;i++){ if(tv[i]==1) Rn[ns]+=tc[i]; else { S_[ns]=tv[i]; ns++; Rn[ns]=0; } } }
typedef struct { int u,d; ll h; int inner; } PL;
typedef struct { int nj; int np; PL p[4096]; int pos[4096]; } ST;   /* pos = index from bottom of the upper junction */
static int jp[1<<16], jq[1<<16], jt[1<<16]; static int nj;
static void analyse(ST*st){ nj=0; for(int i=0;i<ns;i++){ if(S_[i]==3){ jp[nj]=jq[nj]=i; jt[nj]=1; nj++; }
      else if(i+1<ns && Rn[i+1]==0 && ((S_[i]==2&&S_[i+1]==0)||(S_[i]==0&&S_[i+1]==2))){ jp[nj]=i; jq[nj]=i+1; jt[nj]=(S_[i]==2)?2:3; nj++; i++; } }
  st->nj=nj; st->np=0;
  for(int t=0;t+1<nj && st->np<4096;t++) if(jp[t+1]==jq[t]+1){ PL*p=&st->p[st->np]; p->u=jt[t]; p->d=jt[t+1]; p->h=Rn[jq[t]+1]; p->inner=(t+1<nj-1); st->pos[st->np]=nj-1-t; st->np++; } }
static int phi(int d){ return d==1?1:(d==2?2:0); }
static int nxt(int d){ return d==1?2:(d==2?3:1); }
static ll cIK, badIK, cT, badT, cC01[3], minh[3], skipped; static int verbose=3;
static void checkIK(ll round){ /* scan digits: positions >= 1 */
  ll pos=0; ll prev=-1; int bad=0;
  for(int i=0;i<ns+1 && !bad;i++){ /* digits: Rn[i] ones then S_[i] */
    if(Rn[i]>0){ if(prev==0 && pos>=1){} prev=1; pos+=Rn[i]; }
    if(i<ns){ ll d=S_[i]; if(d>4) bad=1; if(pos>=2 && prev==0 && d==0 && Rn[i]==0) bad=1; if(pos>=2 && prev==3 && d==0 && Rn[i]==0) bad=1; prev=d; pos++; } }
  /* position convention: pair (L_i, L_{i+1}) with i >= 1; the pair at i=0 (top) is allowed */
  cIK++; if(bad){ badIK++; if(badIK<=verbose) printf("IK violation at round %lld\n",round); } }
static void compare(const ST*a, const ST*b, ll round){
  if(a->nj!=b->nj){ skipped++; return; }
  /* match inner pure levels by pos */
  for(int i=0;i<b->np;i++){ if(!b->p[i].inner) continue; const PL*q=&b->p[i]; int c=(int)((q->h+phi(q->d)+(q->u==3))%3); cC01[c]++; if(minh[c]<0||q->h<minh[c]) minh[c]=q->h;
    for(int j=0;j<a->np;j++) if(a->pos[j]==b->pos[i] && a->p[j].inner){ const PL*p=&a->p[j]; cT++;
        int ok = (p->u==q->u && p->d==q->d && p->h==q->h) || (p->u==1 && q->u==2 && p->d==q->d && p->h==q->h) ||
                 (p->u==2 && q->u==3 && p->d==q->d && q->h==p->h-1) || (p->u==3 && q->u==1 && q->d==nxt(p->d) && q->h==p->h);
        if(!ok){ badT++; if(badT<=verbose) printf("T violation at round %lld: (%d,%d,%lld) -> (%d,%d,%lld)\n",round,p->u,p->d,p->h,q->u,q->d,q->h); }
        break; } } }
static ST A_,B_;
static void report(const char*tag){ printf("%s: IK checked %lld violations %lld; inner pure-level transitions checked %lld violations %lld (pairs with a changed junction count skipped %lld); inner pure levels seen by c: c=0 %lld (min h %lld), c=1 %lld (min h %lld), c=2 %lld (min h %lld)\n",
  tag,cIK,badIK,cT,badT,skipped,cC01[0],minh[0],cC01[1],minh[1],cC01[2],minh[2]); }
int main(int argc,char**argv){ minh[0]=minh[1]=minh[2]=-1;
  if(!strcmp(argv[1],"orbit")){ ll N=atoll(argv[2]); int seed=atoi(argv[3]); qinit(seed); ll rounds=0; int have=0;
    while(rounds<N){ if(qstep()){ printf("HALT %lld\n",rounds); break; }
      if(!qev) continue; rounds++; int n=ltok(tv,tc,1<<20); build(n); checkIK(rounds); analyse(&B_); if(have) compare(&A_,&B_,rounds); A_=B_; have=1; }
    char tag[64]; sprintf(tag,"orbit seed %d rounds %lld",seed,rounds); report(tag); return 0; }
  if(!strcmp(argv[1],"synth")){ /* random level descriptions: level-1 counter K groups (a,b in 1e5.. random, X random), J1, then LEVELS pure
       levels with random h in [Hmin,Hmax] and random junctions, then a bottom phase; run ROUNDS rounds; check T/C/IK only while no
       inner pure level has h = 0 (stop at the first death) */
    ll N=atoll(argv[2]); int LV=atoi(argv[3]); ll RD=atoll(argv[4]); srand(atoi(argv[5])); ll deaths=0, halts=0, exc=0;
    static const char *betas[]={"32","202","03","0","","2","02"};
    for(ll it=0;it<N;it++){ static ll v[1<<16], c[1<<16]; int n=0;
      #define PP(d,k) do{ ll _k=(k); if(_k>0){ if((d)==1 && n && v[n-1]==1) c[n-1]+=_k; else { v[n]=(d); c[n]=_k; n++; } } }while(0)
      int K=1+rand()%6; PP(0,1); for(int i=0;i<K;i++){ if(i) PP(0,1); PP(1,100000+rand()%1000); PP(rand()%2?4:2,1); PP(1,100000+rand()%1000); }
      int j=rand()%3; ll h1=100000+rand()%1000; if(j==0){ PP(0,1); PP(1,h1); PP(3,1); } else if(j==1){ PP(0,1); PP(1,h1); PP(2,1); PP(0,1); } else { PP(1,h1); PP(0,1); PP(2,1); }
      for(int l=0;l<LV;l++){ ll h = (rand()%3==0)? 1+rand()%5 : 20+rand()%5000; PP(1,h); int jj=rand()%3; if(l==LV-1) break; if(jj==0) PP(3,1); else if(jj==1){ PP(2,1); PP(0,1); } else { PP(0,1); PP(2,1); } }
      for(const char*p=betas[rand()%7];*p;p++) PP(*p-'0',1);
      qn=0; QL=0; sn=0; setL(v,c,n); spush(1); QM=1; ll ka=Ka,kb=Kb,kc=Kc;
      int have=0; ll rd=0;
      while(rd<RD){ if(qstep()){ halts++; break; } if(!qev) continue; rd++; int nn=ltok(tv,tc,1<<20); build(nn); analyse(&B_);
        int dead=0; for(int i=0;i<B_.np;i++) if(B_.p[i].inner && B_.p[i].h==0) dead=1;
        if(have) compare(&A_,&B_,rd); A_=B_; have=1; if(dead){ deaths++; break; } }
      if(Ka!=ka||Kb!=kb||Kc!=kc) exc++; }
    char tag[512]; sprintf(tag,"synth N %lld LEVELS %d ROUNDS %lld (stopped at first inner death: %lld; halts %lld; runs with a K exception %lld)",N,LV,RD,deaths,halts,exc); report(tag); return 0; }
  return 1; }
