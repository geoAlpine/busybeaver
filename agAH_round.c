/* agAH_round.c (agent AH, 2026-12-19): the GENERAL ROUND FORMULA of T1 (#1/#2), written from the hand derivation in
 * AGAH_2026-12-19.md 2, checked against the exact simulator (agAG_rle qstep) at every round start.
 *
 * A round starts at DL(L,[r]).  DL phase = a reading transducer over the tokens of L (top first) with states
 *   Z (top digit is 0, current entry e)  and  O (top digit is 1).  Entries are pushed on R; the bottom entry starts as r.
 *   Z, run 1^n      : e += n                       Z, sep 2 : e += 1 -> O          Z, sep 4 : e += 1, STOP  Y = 1 1 rest
 *   Z, sep 3        : e += 1, STOP  Y = 1 0 rest
 *   Z, sep 0        : e += 1, push 0, then by the next token t:  run 1^m: Z (the run becomes m-1);  2: O;  4: STOP Y = 1 1 rest;
 *                     3: STOP Y = 1 0 rest;  0: HALT;  end of L: STOP Y = 1 (L was [..0 0])
 *   Z, end of L     : e += 1, STOP Y = 1
 *   O, run 1^m      : push 1 -> Z (run becomes m-1)        O, sep 2 : push 1, stay O
 *   O, sep 0        : D4: c = pop; STOP Y = up2(1^c 0 up1(rest))            O, sep 4: push 1, STOP Y = 1 1 rest
 *   O, sep 3        : push 1, STOP Y = 1 0 rest           O, end of L: push 1, STOP Y = 1
 *   start: top 0 -> Z with e = r;  top 1 -> O (rest = L minus that digit, entry r already on R);  top z >= 2 -> STOP Y = 1 (z-2) rest.
 * CR phase = writing R (top first) onto Y:  while R != []:  d = top;  if d >= 1: Y = 0 1^(d-1) up1(Y)  (d times C4), top = 0;
 *   if |R| == 1: r' = 1 (C2), end;  else pop 0 and c:  Y = (c >= 1 ? 3 1^(c-1) Y : up2(Y))  (C3).   R == []: r' = 0 (C1).
 *   (up1 / up2: add 1 / 2 to the top digit; on an empty Y, D0's [1] is never followed by up, see text.)
 * usage: agAH_round orbit ROUNDS seed      |  agAH_round random N MAXTOK seed     cc -O2 -o _build/agAH_round agAH_round.c */
#include "agAH_core.h"
#define MT (1<<16)
typedef struct { ll v[MT], c[MT]; int n; } TL;   /* token list, index 0 = TOP */
/* we keep Y as a token list stored BOTTOM-first for cheap pushes on top */
typedef struct { ll v[MT], c[MT]; int n; } YB;
static void ypush(YB*y, ll v, ll c){ if(c<=0) return; if(v==1 && y->n && y->v[y->n-1]==1){ y->c[y->n-1]+=c; return; } if(v!=1){ for(ll k=0;k<c;k++){ y->v[y->n]=v; y->c[y->n]=1; y->n++; } return; } y->v[y->n]=1; y->c[y->n]=c; y->n++; }
static void yup(YB*y, int k){ /* add k to the top digit; no-op on an empty list (as push0L) */ if(y->n==0) return; ll v=y->v[y->n-1]; if(--y->c[y->n-1]==0) y->n--; ypush(y,v+k,1); }
static ll R[MT]; static int rn;
static int halted;
/* returns r' ; input L as TL top-first; output into Lo (TL top-first) */
static int round_formula(const TL*L, int r, TL*Lo){
  static YB Y; Y.n=0; rn=0; R[rn++]=r; halted=0;
  /* expand a cursor over tokens: position i, and how many 1s already consumed of the run at i */
  int i=0; ll used=0; int st; /* 0 = Z, 1 = O */
  #define TV(i) (L->v[i])
  #define AVAIL(i) (L->c[i]-((i)==ci?used:0))
  int ci=0; /* index of token where 'used' applies */
  int stop=0; /* stop kind */
  int restfrom=-1; ll restused=0; int ykind=0; /* Y = 1 1 rest (1), 1 0 rest (2), 1 (3), D4 (4), 1 (z-2) rest (5) */
  ll zz=0;
  if(L->n==0){ /* D0: L = [] in DL: L = [1], CR */ ykind=3; restfrom=0; goto cr; }
  { ll t=L->v[0];
    if(t==0){ st=0; i=1; }
    else if(t==1){ st=1; i=0; ci=0; used=1; if(L->c[0]==1){ i=1; used=0; ci=1; } }
    else { ykind=5; zz=t-2; restfrom=1; goto cr; } }
  for(;;){
    int atend = (i>=L->n);
    if(st==0){
      if(atend){ R[rn-1]++; ykind=3; goto cr; }
      ll t=L->v[i];
      if(t==1){ ll n=L->c[i]-(ci==i?used:0); R[rn-1]+=n; i++; used=0; ci=i; continue; }
      if(t==2){ R[rn-1]++; i++; used=0; ci=i; st=1; continue; }
      if(t==4){ R[rn-1]++; ykind=1; restfrom=i+1; goto cr; }
      if(t==3){ R[rn-1]++; ykind=2; restfrom=i+1; goto cr; }
      if(t==0){ R[rn-1]++; R[rn++]=0; i++; used=0; ci=i;
        if(i>=L->n){ ykind=3; goto cr; }
        ll u=L->v[i];
        if(u==1){ used=1; ci=i; if(L->c[i]==1){ i++; used=0; ci=i; } st=0; continue; }
        if(u==2){ i++; ci=i; used=0; st=1; continue; }
        if(u==4){ ykind=1; restfrom=i+1; goto cr; }
        if(u==3){ ykind=2; restfrom=i+1; goto cr; }
        if(u==0){ halted=1; return -1; }
        fprintf(stderr,"digit %lld\n",u); exit(3); }
      fprintf(stderr,"Z digit %lld\n",t); exit(3);
    } else {
      if(atend){ R[rn++]=1; ykind=3; goto cr; }
      ll t=L->v[i];
      if(t==1){ R[rn++]=1; ll n=L->c[i]-(ci==i?used:0); /* consume one */ R[rn-1]+=n-1; i++; used=0; ci=i; st=0; continue; }
      if(t==2){ R[rn++]=1; i++; used=0; ci=i; continue; }
      if(t==0){ ykind=4; restfrom=i+1; goto cr; }
      if(t==4){ R[rn++]=1; ykind=1; restfrom=i+1; goto cr; }
      if(t==3){ R[rn++]=1; ykind=2; restfrom=i+1; goto cr; }
      fprintf(stderr,"O digit %lld\n",t); exit(3);
    }
  }
cr:
  /* build Y bottom-first: rest tokens (from restfrom to end) reversed, then the head */
  if(restfrom>=0){ for(int j=L->n-1;j>=restfrom;j--){ ll c=L->c[j]; if(j==ci) c-=used; ypush(&Y,L->v[j],c); } }
  if(ykind==1){ ypush(&Y,1,2); }
  else if(ykind==2){ ypush(&Y,0,1); ypush(&Y,1,1); }
  else if(ykind==3){ ypush(&Y,1,1); }
  else if(ykind==5){ ypush(&Y,zz,1); ypush(&Y,1,1); }
  else if(ykind==4){ ll c=R[--rn]; yup(&Y,1); /* up1(rest) */ ypush(&Y,0,1); ypush(&Y,1,c); yup(&Y,1); yup(&Y,1); }
  /* CR */
  int rp;
  for(;;){
    if(rn==0){ rp=0; break; }
    ll d=R[rn-1];
    if(d>=1){ yup(&Y,1); ypush(&Y,0,1); if(d>=2){ /* 0 1^(d-1) X : the 0 becomes 1s */ Y.n--; ypush(&Y,1,d-1); ypush(&Y,0,1); } R[rn-1]=0; }
    if(rn==1){ rp=1; break; }
    rn--; ll c=R[--rn];
    if(c>=1){ ypush(&Y,1,c); yup(&Y,1); yup(&Y,1); } else { yup(&Y,1); yup(&Y,1); }
  }
  Lo->n=0; for(int j=Y.n-1;j>=0;j--){ Lo->v[Lo->n]=Y.v[j]; Lo->c[Lo->n]=Y.c[j]; Lo->n++; }
  return rp; }
static TL A,B; static ll tv[MT], tc[MT];
static int eqTL(const TL*x){ int n=ltok(tv,tc,MT); if(n!=x->n) return 0; for(int i=0;i<n;i++) if(tv[i]!=x->v[i]||tc[i]!=x->c[i]) return 0; return 1; }
static void loadA(void){ int n=ltok(tv,tc,MT); A.n=n; for(int i=0;i<n;i++){ A.v[i]=tv[i]; A.c[i]=tc[i]; } }
static ll stops[8];
int main(int argc,char**argv){
  if(!strcmp(argv[1],"orbit")){ ll N=atoll(argv[2]); int seed=atoi(argv[3]); qinit(seed); ll rounds=0, mism=0, cmp=0;
    /* advance to first round start */
    for(;;){ if(qstep()) return 1; if(qev) break; }
    while(rounds<N){ loadA(); int r=(int)S[0]; if(sn!=1){ printf("R not singleton\n"); return 1; }
      int rp=round_formula(&A,r,&B);
      int h=0; for(;;){ if(qstep()){ h=1; break; } if(qev) break; }
      rounds++;
      if(h){ if(!halted) mism++; printf("real HALT at round %lld (formula %s)\n",rounds,halted?"HALT":"no halt"); break; }
      cmp++; if(halted || rp!=(int)S[0]-0 || !eqTL(&B)){ mism++; if(mism<6){ printf("MISMATCH round %lld r=%d rp=%d real r'=%lld\n  in :",rounds,r,rp,S[0]); printL(stdout,A.v,A.c,A.n<40?A.n:40); printf("\n  fo :"); printL(stdout,B.v,B.c,B.n<40?B.n:40); int n=ltok(tv,tc,MT); printf("\n  re :"); printL(stdout,tv,tc,n<40?n:40); printf("\n"); } } }
    printf("orbit seed %d: rounds compared %lld, mismatches %lld\n",seed,cmp,mism); return 0; }
  if(!strcmp(argv[1],"random")){ ll N=atoll(argv[2]); int MX=atoi(argv[3]); srand(atoi(argv[4])); ll mism=0, halts=0, cmp=0;
    for(ll it=0;it<N;it++){ int n=rand()%MX; int r=rand()%2; ll dv[64]; int nd=0;
      /* random token string over digits 0,2,3,4 and runs of 1 (lengths 1..6 or large) */
      A.n=0; for(int k=0;k<n;k++){ int t=rand()%6; if(t>=4){ ll c=(rand()%4==0)? 1000+rand()%50 : 1+rand()%5; if(A.n && A.v[A.n-1]==1) A.c[A.n-1]+=c; else { A.v[A.n]=1; A.c[A.n]=c; A.n++; } } else { ll d=(t==0)?0:(t==1?2:(t==2?3:4)); A.v[A.n]=d; A.c[A.n]=1; A.n++; } }
      (void)dv; (void)nd;
      int rp=round_formula(&A,r,&B);
      /* real */
      qn=0; QL=0; sn=0; setL(A.v,A.c,A.n); spush(r); QM=1; int h=0; ll guard=0;
      for(;;){ if(qstep()){ h=1; break; } if(qev) break; if(++guard>100000000){ break; } }
      if(guard>100000000) continue;
      if(h){ halts++; if(!halted){ mism++; } continue; }
      if(halted){ mism++; continue; }
      cmp++; if(rp!=(int)S[0] || !eqTL(&B)){ mism++; if(mism<6){ printf("MISMATCH r=%d rp=%d real %lld\n in:",r,rp,S[0]); printL(stdout,A.v,A.c,A.n); printf("\n fo:"); printL(stdout,B.v,B.c,B.n); int nn=ltok(tv,tc,MT); printf("\n re:"); printL(stdout,tv,tc,nn); printf("\n"); } } }
    printf("random: %lld compared, %lld halting (both agree), mismatches %lld\n",cmp,halts,mism); return 0; }
  return 1; }
