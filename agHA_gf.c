/* agHA_gf.c (agent HA): agFI_fast.c + exact checks (K scaled by 2^W) of the AGGF closing-time maps at every event; the engine itself is unchanged.
 * agFI_fast.c (agent FI): the "life system" of machine #13 -- the accelerated gap counter G on D_FA
 * (AGFA FA-6 jumps, AGFD charge/life bookkeeping) with LAZY lives, so that an R (all lives -1) costs O(1).
 *
 * State: m, counter x, k0, the epoch count E, a phase ph in {0,1}, and for every gap i (1..m) a record
 *   (L, e, D) with  kappa_i = L - 2^(D+1) (E - e),   D = m - ph - i  (the depth, = m - i, or m-1-i between an R and its T).
 *   gaps are kept in an array by index (bottom = small index); a min-heap on the time-invariant key
 *   K = e + L/2^(D+1) (approximate long double; exact comparisons are done on the candidates) holds gaps 1..m-1.
 * Events (the next non-V visit, FA-6):
 *   R   (x = 0, no kappa_i = 0):  closed form AGFD 1.1 (lazy: E++, new bottom gap, new top gap)
 *   T   (x = 2^(m-1), d_m = 1, kappa_m = 0, no other candidate there): closed form AGFD 1.2
 *   heap event at gap i (x = 2^i (-kappa_i), kappa_i <= 0) with bounce j = v2(x)+1 <= m-1:
 *        the EXACT G visit (gvisit = agFA_acc128/agFD_big) on the prefix d_1..d_{j+1} plus a sentinel;
 *        gaps >= j+1 are carried with the index shift (proof in AGFI §1, Lemma FI-1).
 *   anything else (RZZ, C0T, j = m, R during ph = 1): the exact G visit on the whole state, then rebuild.
 * D_FA is checked exactly at every event state, on all gaps with k_i <= 1 (these have kappa_i <= 1, found in the heap).
 * usage: agFI_fast LOG2_MAXVISITS CHECK [MARGINBITS] [WINDOW]
 *   CHECK 1: also run the reference algorithm (agFD_big main loop, explicit gaps) and compare the full state at every event.
 * GMP through hand-written prototypes (libgmp.so.10 without gmp.h), as agFD_big.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef struct { int a; int s; void* d; } mz; typedef mz Z[1];
void __gmpz_init(Z); void __gmpz_set(Z,const Z); void __gmpz_set_si(Z,long); void __gmpz_set_ui(Z,unsigned long);
void __gmpz_add(Z,const Z,const Z); void __gmpz_sub(Z,const Z,const Z);
void __gmpz_mul_2exp(Z,const Z,unsigned long); void __gmpz_fdiv_q_2exp(Z,const Z,unsigned long);
int __gmpz_cmp(const Z,const Z); int __gmpz_cmp_si(const Z,long); int __gmpz_tstbit(const Z,unsigned long);
void __gmpz_add_ui(Z,const Z,unsigned long); void __gmpz_sub_ui(Z,const Z,unsigned long);
void __gmpz_mul_si(Z,const Z,long); void __gmpz_neg(Z,const Z); char* __gmpz_get_str(char*,int,const Z);
unsigned long __gmpz_scan1(const Z,unsigned long); size_t __gmpz_sizeinbase(const Z,int); double __gmpz_get_d(const Z);
double __gmpz_get_d_2exp(long*,const Z); void __gmpz_realloc2(Z,unsigned long); void __gmpz_setbit(Z,unsigned long); void __gmpz_swap(Z,Z);
#define ZI __gmpz_init
#define SET __gmpz_set
#define SETI __gmpz_set_si
#define ADD __gmpz_add
#define SUB __gmpz_sub
#define SHL __gmpz_mul_2exp
#define SHR __gmpz_fdiv_q_2exp
#define CMP __gmpz_cmp
#define CMPI __gmpz_cmp_si
#define BIT __gmpz_tstbit
#define ADDI __gmpz_add_ui
#define SUBI __gmpz_sub_ui
#define MULI __gmpz_mul_si
#define SGN(x) ((x)->s<0?-1:((x)->s>0))
#define MX 50000      /* max m */
#define MAXG 150000   /* gap records */
static const char*why;
static Z T1,T2,T3;
static void pz(const Z x){ char*s=__gmpz_get_str(NULL,10,x); fputs(s,stdout); free(s); }
static long nbits(const Z x){ if(SGN(x)==0) return 0; return (long)__gmpz_sizeinbase(x,2); }
static void Fz(Z r,const Z c,int i){ SETI(T1,1); SHL(T1,T1,i); ADD(T1,T1,c); SHR(r,T1,i+1); }

/* ---------- exact G visit (agFD_big.c gvisit verbatim, on given arrays) ---------- */
static Z pos[MX], q[MX], P, E_, Eold;
static int gvisit(Z*k,int*d,int*mp){
  int m=*mp;
  static int del[MX], rm[MX], st[MX], sk[MX], bit[MX], qb[MX];
  for(int i=1;i<m;i++) if(SGN(k[i])==0&&d[i]==1&&d[i+1]==1){ why="11"; return 1; }
  int j=1; while(j<=m&&d[j]==0) j++;
  int ns=0,a=1;
  while(a<j){ if(SGN(k[a])==0){ if(a+1>m||d[a+1]!=0){why="nf";return 1;} if(a+1<m && SGN(k[a+1])==0){why="000";return 1;} if(a+1==m&&SGN(k[a+1])==0){why="nftop";return 1;} st[ns]=a;sk[ns]=2;ns++;a+=2;} else {st[ns]=a;sk[ns]=1;ns++;a++;} }
  for(int s=0;s+1<ns;s++) if(sk[s]==1&&CMPI(k[st[s]],1)==0&&sk[s+1]==2){why="Z1ZZ";return 1;}
  int R=(j>m);
  if(R && ns>=2 && sk[ns-1]==1&&CMPI(k[st[ns-1]],1)==0&&sk[ns-2]==1&&CMPI(k[st[ns-2]],1)==0){why="RZ1Z1";return 1;}
  int md=R?1:0;
  for(int i=1;i<=m;i++){ del[i]=0; rm[i]=0; }
  for(int s=ns-1;s>=0;s--){ int b=st[s];
    if(sk[s]==1){ del[b]=md?2:4; d[b]=1; }
    else { if(!md){ del[b]=0; d[b]=1; del[b+1]=2; d[b+1]=0; md=1; } else { rm[b]=rm[b+1]=1; md=0; } } }
  if(!R) d[j]=0;
  long shift=md?3:2; int n=0;
  if(md){ SETI(pos[n],2); bit[n]=0; n++; }
  SHL(P,k[0],1);
  for(int i=1;i<=m;i++){ if(!rm[i]){ ADDI(pos[n],P,del[i]+shift); bit[n]=d[i]; n++; } SHL(T1,k[i],1); ADD(P,P,T1); ADDI(P,P,1); }
  SUBI(Eold,P,1); ADDI(E_,Eold,shift);
  if(R){ ADDI(pos[n],Eold,3+shift); bit[n]=1; n++; SET(E_,pos[n-1]); }
  for(int t=1;t<n;t++) if(CMP(pos[t],pos[t-1])<0){ SUBI(T1,pos[t-1],1); if(CMP(pos[t],T1)==0&&bit[t]==0&&bit[t-1]==1){ SET(T2,pos[t]); SET(pos[t],pos[t-1]); SET(pos[t-1],T2); bit[t]=1; bit[t-1]=0; } else { why="order"; return 1; } }
  int n2=0;
  for(int t=0;t<n;t++){ if(t+1<n&&bit[t]==0&&bit[t+1]==1){ ADDI(T1,pos[t],1); if(CMP(pos[t+1],T1)==0){ t++; continue; } } SET(q[n2],pos[t]); qb[n2]=bit[t]; n2++; }
  while(n2>0&&qb[n2-1]==0&&CMP(q[n2-1],E_)>=0){ if(CMP(q[n2-1],E_)==0) SUBI(E_,E_,1); n2--; }
  m=n2; if(m==0){ ADDI(T1,E_,1); if(BIT(T1,0)){why="parity0";return 1;} SHR(k[0],T1,1); }
  else { if(BIT(q[0],0)){why="parity";return 1;} SHR(k[0],q[0],1);
    for(int i=1;i<m;i++){ SUB(T1,q[i],q[i-1]); SUBI(T1,T1,1); if(SGN(T1)<0||BIT(T1,0)){why="parity";return 1;} SHR(k[i],T1,1); }
    SUB(T1,E_,q[m-1]); if(SGN(T1)<0||BIT(T1,0)){why="end parity";return 1;} SHR(k[m],T1,1); }
  for(int i=1;i<=m;i++) d[i]=qb[i-1];
  *mp=m; return 0;
}

/* ---------- lazy life store ---------- */
typedef struct { Z L; long e; int D; long double key; int hidx; int pos; } Gap;
static Gap g[MAXG]; static int freel[MAXG], nfree;
#define CAP (4*MX)
static int arr[CAP]; static int base;
static int heap[MAXG], hn;
static int m, ph; static long E; static Z x, k0, v;
static int newgap(void){ if(nfree==0){ printf("out of gap records\n"); exit(1); } return freel[--nfree]; }
static void freegap(int id){ freel[nfree++]=id; }
static int g_s, g_ic;
static int gid(int i){ return arr[base+i-1]; }            /* gap at index i (1..m) */
static int gindex(int id){ return g[id].pos-base+1; }
static void kappa(Z r,int id){ SETI(r,E-g[id].e); SHL(r,r,g[id].D+1); SUB(r,g[id].L,r); }
static void setkey(int id){ long ex; double mt=__gmpz_get_d_2exp(&ex,g[id].L); g[id].key=(long double)g[id].e+ldexpl((long double)mt,(int)(ex-g[id].D-1)); }
static void hswap(int a,int b){ int t=heap[a]; heap[a]=heap[b]; heap[b]=t; g[heap[a]].hidx=a; g[heap[b]].hidx=b; }
static void hup(int a){ while(a>0){ int p=(a-1)/2; if(g[heap[p]].key<=g[heap[a]].key) break; hswap(a,p); a=p; } }
static void hdown(int a){ for(;;){ int l=2*a+1,r=l+1,s=a; if(l<hn&&g[heap[l]].key<g[heap[s]].key) s=l; if(r<hn&&g[heap[r]].key<g[heap[s]].key) s=r; if(s==a) break; hswap(a,s); a=s; } }
static void hins(int id){ setkey(id); heap[hn]=id; g[id].hidx=hn; hn++; hup(hn-1); }
static void hdel(int id){ int a=g[id].hidx; if(a<0) return; hn--; if(a!=hn){ heap[a]=heap[hn]; g[heap[a]].hidx=a; hdown(a); hup(a); } g[id].hidx=-1; }
static void heapify(void){ hn=0; for(int i=1;i<m;i++){ int id=gid(i); setkey(id); heap[hn]=id; g[id].hidx=hn; hn++; } if(m>=1) g[gid(m)].hidx=-1; for(int a=hn/2;a>=0;a--) hdown(a); }
/* explicit arrays */
static Z k[MX+8]; static int d[MX+8];
static void materialize_all(void){ SET(k[0],k0); for(int i=1;i<=m;i++){ int id=gid(i); kappa(T3,id); Fz(T2,x,i); SHL(T2,T2,1); ADD(k[i],T3,T2); d[i]=BIT(x,i-1); } }
static void rebuild_from_explicit(void){ /* k[], d[], m given; set x, k0, all gaps fresh with ph=0 */
  SETI(x,0); for(int i=m;i>=1;i--){ SHL(x,x,1); if(d[i]) ADDI(x,x,1); }
  SET(k0,k[0]);
  for(int i=1;i<=m;i++){ int id=arr[base+i-1]; (void)id; }
  /* free all current records */
  nfree=0; for(int t=MAXG-1;t>=0;t--){ freel[nfree++]=t; g[t].hidx=-1; }
  base=CAP/2-m/2; ph=0;
  for(int i=1;i<=m;i++){ int id=newgap(); Fz(T2,x,i); SHL(T2,T2,1); SUB(g[id].L,k[i],T2); g[id].e=E; g[id].D=m-i; g[id].pos=base+i-1; arr[base+i-1]=id; }
  heapify();
}
static void recenter(void){ int nb=CAP/2-m/2; if(nb==base) return; static int tmp[CAP]; for(int i=1;i<=m;i++) tmp[i]=gid(i); base=nb; for(int i=1;i<=m;i++){ arr[base+i-1]=tmp[i]; g[tmp[i]].pos=base+i-1; } }

/* ---------- reference (agFD_big main loop on explicit gaps) ---------- */
static Z rk[MX+8]; static int rd[MX+8], rm_; static Z rv, rc, rxs, rx1, rtt, rodd, RKA[MX+8];
static int ref_to(const Z target){ /* advance reference to the event state with visit count == target; 0 ok */
  for(;;){
    SETI(rc,0); for(int i=rm_;i>=1;i--){ SHL(rc,rc,1); if(rd[i]) ADDI(rc,rc,1); }
    for(int i=1;i<=rm_;i++){ Fz(T2,rc,i); SHL(T2,T2,1); SUB(RKA[i],rk[i],T2); }
    SETI(rxs,0);
    for(int i=1;i<=rm_-1;i++){ if(SGN(RKA[i])>0) continue; __gmpz_neg(T3,RKA[i]);
      if(BIT(T3,0)){ SHL(rx1,T3,i); if(CMP(rx1,rc)<=0&&CMP(rx1,rxs)>0) SET(rxs,rx1); }
      else { ADDI(T1,T3,1); SHL(rx1,T1,i); if(CMP(rx1,rc)<=0&&CMP(rx1,rxs)>0) SET(rxs,rx1); SHL(rx1,T3,i); if(CMP(rx1,rc)<=0&&CMP(rx1,rxs)>0) SET(rxs,rx1); } }
    if(rm_>=1 && rd[rm_]==1 && SGN(rk[rm_])==0){ SETI(rx1,1); SHL(rx1,rx1,rm_-1); if(CMP(rx1,rc)<=0&&CMP(rx1,rxs)>0) SET(rxs,rx1); }
    SUB(rtt,rc,rxs);
    if(SGN(rtt)>0){ ADDI(T1,rc,1); SHR(T1,T1,1); ADDI(T2,rxs,1); SHR(T2,T2,1); SUB(rodd,T1,T2);
      MULI(T1,rtt,3); ADD(rk[0],rk[0],T1); MULI(T1,rodd,2); SUB(rk[0],rk[0],T1);
      for(int i=1;i<=rm_;i++){ Fz(T2,rxs,i); SHL(T2,T2,1); ADD(rk[i],RKA[i],T2); rd[i]=BIT(rxs,i-1); }
      ADD(rv,rv,rtt); }
    int c=CMP(rv,target); if(c==0) return 0; if(c>0) return 1;
    if(gvisit(rk,rd,&rm_)){ printf("REF ERR %s\n",why); exit(1); }
    ADDI(rv,rv,1);
  }
}
static int ref_cmp(void){ materialize_all(); if(rm_!=m) return 1; for(int i=0;i<=m;i++){ if(CMP(rk[i],k[i])!=0) return 1; if(i>=1&&rd[i]!=d[i]) return 1; } return 0; }

/* ===== agHA: exact closing-time checks of AGGF §1-§2 (all quantities scaled by 2^W, W fixed) ===== */
static int W; static Z Es, HT1, HT2, HT3, HT4;
static Z KA[MX+8], KB[MX+8], KC[MX+8];     /* pre-event, post-event, pre-C0 snapshot */
static Z BA, BB, BC, tA, tB, tC, ecA, ecC;  /* B and t pre/post/preC0 */
static int ha_prev_ok=0, ha_prevm=0, ha_c0pend=0, ha_c0p=0, ha_c0m=0; static Z eps0C;
static long ha_tdec=0, ha_tdec_A3=0, ha_tev=0; static int ha_tprev_ok=0, ha_lastA_c=0; static Z ha_tprev;
static long ha_mis=0, ha_chk[32], ha_fi4min_hit=0; static const char* ha_nm[32]={"C2 k0*eps0","V-invariance K","V-invariance B","event time t=K_c",
 "R","T ph1","lone T","A c>=2","A c=1","C0 p>=2","C0 p=1","C0A p>=2 (GF row + new gap1)","C0A p=1","margin below","margin above","clock t' (R,T,A,C0)","s=0 / other heap","whole visit (skipped)","C0 not followed by its A","top unchanged above c+1 (item 7)","FI-4 bound K-E>=-2^(ph-1) at post-event states"};
static void epsz(Z r,int mm,int pp,int i){ int ex=W-(mm-pp-i+1); if(ex<0){ printf("W too small\n"); exit(3);} SETI(r,1); SHL(r,r,ex); }
static void snap(Z*K,Z B,Z tt){
  SETI(Es,E); SHL(Es,Es,W);
  for(int i=1;i<=m;i++){ kappa(HT1,gid(i)); { int ex=W-(m-ph-i+1); SHL(HT1,HT1,ex); } ADD(K[i],Es,HT1); }
  /* kappa0 = k0 + x + 2 floor(x/2) */
  SHR(HT1,x,1); SHL(HT1,HT1,1); ADD(HT1,HT1,x); ADD(HT1,HT1,k0); SHL(HT1,HT1,W-(m-ph+1)); ADD(HT1,HT1,Es); /* K0 */
  MULI(HT2,Es,3); SUB(HT2,HT2,HT1); if(BIT(HT2,0)){ printf("B odd\n"); exit(3);} SHR(B,HT2,1);
  SHL(HT1,x,W-(m-ph+1)); SUB(tt,Es,HT1);
}
static void ha_cmp(int cat,const Z a,const Z b,const char*what,int idx){ ha_chk[cat]++; if(CMP(a,b)!=0){ ha_mis++; if(ha_mis<=30){ printf("HA MISMATCH [%s] %s idx=%d at v=",ha_nm[cat],what,idx); pz(v); printf(" m=%d\n",m);} } }

/* ---------- main ---------- */
static int small[MAXG], nsmall; static Z smk[4096];
static void collect(int a,long double thr){ if(a>=hn) return; if(g[heap[a]].key>thr) return; if(nsmall<4000) small[nsmall++]=heap[a]; else { printf("small set overflow\n"); exit(1); } collect(2*a+1,thr); collect(2*a+2,thr); }
static void gapval(Z r,int i){ /* k_i at the current x (i = 0 gives k0) */ if(i==0){ SET(r,k0); return; } kappa(r,gid(i)); Fz(T2,x,i); SHL(T2,T2,1); ADD(r,r,T2); }
int main(int argc,char**argv){
  int LV=atoi(argv[1]); int check=atoi(argv[2]); int mb=argc>3?atoi(argv[3]):24; int WIN=argc>4?atoi(argv[4]):100;
  for(int i=0;i<MX;i++){ ZI(pos[i]); ZI(q[i]); }
  for(int i=0;i<MX+8;i++){ ZI(k[i]); }
  if(check) for(int i=0;i<MX+8;i++){ ZI(rk[i]); ZI(RKA[i]); }
  for(int t=0;t<MAXG;t++){ ZI(g[t].L); g[t].hidx=-1; }
  for(int t=0;t<4096;t++) ZI(smk[t]);
  ZI(T1);ZI(T2);ZI(T3);ZI(P);ZI(E_);ZI(Eold);ZI(x);ZI(k0);ZI(v);ZI(rv);ZI(rc);ZI(rxs);ZI(rx1);ZI(rtt);ZI(rodd);
  Z V,c,xs,xi,xT,t,odd,ka,kb,kc,minmarg,nx; ZI(V);ZI(c);ZI(xs);ZI(xi);ZI(xT);ZI(t);ZI(odd);ZI(ka);ZI(kb);ZI(kc);ZI(minmarg);ZI(nx);
  SETI(V,1); SHL(V,V,LV);
  W=LV+64; ZI(ha_tprev); ZI(Es);ZI(HT1);ZI(HT2);ZI(HT3);ZI(HT4);ZI(BA);ZI(BB);ZI(BC);ZI(tA);ZI(tB);ZI(tC);ZI(ecA);ZI(ecC);ZI(eps0C);
  for(int i=0;i<LV+200&&i<MX+8;i++){ ZI(KA[i]);ZI(KB[i]);ZI(KC[i]); }
  /* initial state: m = 0, k0 = 2, v = 1 (INIT) */
  m=0; SETI(k[0],2); E=0; rebuild_from_explicit(); SETI(v,1);
  if(check){ rm_=0; SETI(rk[0],2); SETI(rv,1); }
  long nev=0,nviol=0,nR=0,nT=0,nTl=0,nC0=0,nA=0,nV=0,nX=0,nfull=0,nskip=0,nchk=0,maxsmall=0; long nextlb=WIN; long wmin=1L<<60; int wmind=0; SETI(minmarg,-1);
  long tlog=0;
  while(CMP(v,V)<0){
    if(m>MX-20){ printf("m too large\n"); return 1; }
    SET(c,x);
    /* candidate set: heap gaps with kappa <= 1 (key <= E+1) */
    nsmall=0; collect(0,(long double)E+1.0L+1e-6L); if(nsmall>maxsmall) maxsmall=nsmall;
    SETI(xs,0); int ev=-1, tie=0;
    for(int s=0;s<nsmall;s++){ int id=small[s]; kappa(smk[s],id); if(SGN(smk[s])>0) continue; int i=gindex(id);
      __gmpz_neg(xi,smk[s]); SHL(xi,xi,i); if(CMP(xi,c)>0){ nskip++; continue; }
      int cc=CMP(xi,xs); if(ev<0||cc>0){ SET(xs,xi); ev=id; tie=0; } else if(cc==0) tie=1; }
    int isT=0;
    if(m>=1 && BIT(c,m-1)){ int tid=gid(m); kappa(T3,tid); if(SGN(T3)==0){ SETI(xT,1); SHL(xT,xT,m-1); if(CMP(xT,c)<=0){ int cc=(ev<0)?1:CMP(xT,xs); if(cc>0){ SET(xs,xT); isT=1; ev=-1; tie=0; } else if(cc==0){ tie=1; isT=1; } } } }
    /* jump */
    SUB(t,c,xs);
    if(SGN(t)>0){ ADDI(T1,c,1); SHR(T1,T1,1); ADDI(T2,xs,1); SHR(T2,T2,1); SUB(odd,T1,T2);
      MULI(T1,t,3); ADD(k0,k0,T1); MULI(T1,odd,2); SUB(k0,k0,T1); SET(x,xs); ADD(v,v,t); }
    /* D_FA at the event state: every gap with k_i <= 1 has kappa_i <= 1, i.e. is in the small set, or is the top */
    { int ok=(m==0||SGN(k0)>0); int exempt=(m>=1 && BIT(x,m-1) && 0==0); if(m>=1){ kappa(T3,gid(m)); exempt = exempt && SGN(T3)==0; }
      int cand[4100], nc=0; for(int s=0;s<nsmall;s++) if(CMPI(smk[s],1)<=0) cand[nc++]=gindex(small[s]); if(m>=1) cand[nc++]=m;
      for(int s=0;s<nc;s++){ int i=cand[s]; gapval(ka,i); if(CMPI(ka,1)>0) continue;
        if(i>=2){ gapval(kb,i-1); if(CMPI(kb,2)<0 && !(i==m&&exempt)) ok=0; }
        if(i+1<=m){ gapval(kc,i+1); if(CMPI(kc,2)<0 && !(i+1==m&&exempt)) ok=0; }
        if(SGN(ka)==0 && i<m){ int di=BIT(x,i-1), dn=BIT(x,i); if(di==0&&dn==1) ok=0; if(di==1&&dn==1) ok=0; } }
      if(!ok){ nviol++; printf("DFA VIOLATION at v="); pz(v); printf("\n"); fflush(stdout); return 2; } }
    if(check){ if(ref_to(v)){ printf("REF overshoot\n"); return 1; } nchk++; if(ref_cmp()){ printf("STATE MISMATCH at event %ld v=",nev); pz(v); printf(" m=%d rm=%d\n",m,rm_); return 1; } }
    int full=0; int type=0; /* 1 R 2 T 3 heap */
    if(SGN(x)==0){ if(ev>=0 || ph==1 || m==0) full=1; else type=1; }
    else if(isT){ if(tie) full=1; else type=2; }
    else { int j=(int)__gmpz_scan1(x,0)+1; if(j>=m || tie) full=1; else type=3; }

    /* ===== agHA pre-hook ===== */
    int ha_m0=m, ha_ph0=ph, ha_ic=-1; static Z ha_Es0, eps0A; static int hz=0; if(!hz){ ZI(ha_Es0); ZI(eps0A); hz=1; }
    if(m>=1){ snap(KA,BA,tA); SET(ha_Es0,Es); epsz(eps0A,m,ph,0);
      /* C2: k0*eps0 = 2(t-B) (+eps0 if x odd) */
      SHL(HT1,k0,W-(m-ph+1)); SUB(HT2,tA,BA); SHL(HT2,HT2,1); if(BIT(x,0)) ADD(HT2,HT2,eps0A); ha_cmp(0,HT1,HT2,"k0",0);
      if(ha_tprev_ok){ ha_tev++; if(CMP(tA,ha_tprev)<0){ ha_tdec++; printf("HA CLOCKBACK at v=2^%ld after A at c=%d (m=%d, type now %d, closing gap %d)\n",nbits(v)-1,ha_lastA_c,m,full?0:type,(!full&&type==3)?gindex(ev):-1); if(ha_lastA_c>=3) ha_tdec_A3++; } } SET(ha_tprev,tA); ha_tprev_ok=1;
      if(ha_prev_ok){ if(ha_prevm!=m){ printf("HA prevm\n"); } else { for(int i=1;i<=m;i++) ha_cmp(1,KA[i],KB[i],"K",i); ha_cmp(2,BA,BB,"B",0); } }
    }
    if(!full && type==3 && m>=1){ ha_ic=gindex(ev); int c=ha_ic; ha_cmp(3,tA,KA[c],"t",c);
      kappa(HT3,ev); int odd=BIT(HT3,0); epsz(ecA,m,ph,c); int ex=W-(m-ph-c+1);
      SHR(HT4,x,c+1); int par=BIT(HT4,0);
      if(c>=2){ gapval(HT1,c-1); SHL(HT1,HT1,ex); SUB(HT2,KA[c-1],KA[c]); SHL(HT2,HT2,1); ha_cmp(13,HT1,HT2,odd?"A below":"C0 below",c); }
      if(c+1<=m){ gapval(HT1,c+1); SHL(HT1,HT1,ex+1); SUB(HT2,KA[c+1],KA[c]);
        if(!odd){ if(par){ ADD(HT2,HT2,ecA); ADD(HT2,HT2,ecA);} } else { SUB(HT2,HT2,ecA); if(par){ ADD(HT2,HT2,ecA); ADD(HT2,HT2,ecA);} }
        ha_cmp(14,HT1,HT2,odd?"A above":"C0 above",c); }
    }
    if(SGN(v)<0) return 1;
    if(full){
      int wasR=(SGN(x)==0); materialize_all(); int m0=m; if(gvisit(k,d,&m)){ printf("ERR %s at v=",why); pz(v); printf("\n"); return 1; }
      rebuild_from_explicit(); nfull++; (void)m0; nX++;
      if(CMPI(v,65536)>0){ printf("FULL exact visit at v=2^%ld m=%d->%d (x=0:%d isT:%d tie:%d ph:%d)\n",nbits(v)-1,m0,m,wasR,isT,tie,ph); }
      for(int i=0;i<=m0+4&&i<MX;i++){ __gmpz_realloc2(pos[i],64); __gmpz_realloc2(q[i],64); __gmpz_realloc2(k[i],64); }
    } else if(type==1){ /* R */
      int M=m+2; int otop=gid(m); E++; ph=1;
      if(base<2) recenter();
      int nb=newgap(); SETI(T1,1); SHL(T1,T1,M-1); ADDI(g[nb].L,k0,1); SUB(g[nb].L,g[nb].L,T1); g[nb].e=E; g[nb].D=M-2; base--; arr[base]=nb; g[nb].pos=base;
      int nt=newgap(); SETI(g[nt].L,0); g[nt].e=E; g[nt].D=-1; arr[base+M-1]=nt; g[nt].pos=base+M-1; g[nt].hidx=-1;
      m=M; hins(otop); hins(nb);
      SETI(x,1); SHL(x,x,M); SUBI(x,x,2); SETI(k0,1); nR++;
    } else if(type==2){ /* T */
      int top=gid(m); freegap(top); m--; if(m>=1) hdel(gid(m));
      ADDI(k0,k0,BIT(x,0)?1:3); SUBI(x,x,1); nT++;
      if(ph==1) ph=0; else { for(int i=1;i<=m;i++){ int id=gid(i); kappa(T3,id); SET(g[id].L,T3); g[id].e=E; g[id].D=m-i; } heapify(); nTl++; }
    } else { /* heap event: exact visit on the prefix */
      int j=(int)__gmpz_scan1(x,0)+1; int ic=gindex(ev); int mbefore=m;
      /* margins of the closing gap ic */
      long bb,ba; gapval(ka,ic-1); bb=nbits(ka); if(ic+1<=m){ gapval(kb,ic+1); ba=nbits(kb);} else ba=999;
      static Z lk[MX+8]; static int linit=0; static int ld[MX+8]; if(!linit){ for(int i=0;i<MX+8;i++) ZI(lk[i]); linit=1; }
      SET(lk[0],k0); for(int i=1;i<=j;i++){ gapval(lk[i],i); ld[i]=BIT(x,i-1); }
      ld[j+1]=BIT(x,j); SETI(lk[j+1],5); ld[j+2]=1; SETI(lk[j+2],5);
      int lm=j+2; int dj1=ld[j+1];
      if(gvisit(lk,ld,&lm)){ printf("ERR(local) %s at v=",why); pz(v); printf("\n"); return 1; }
      int Jp=lm-1; if(ld[lm]!=1||ld[Jp]!=dj1||CMPI(lk[Jp],5)!=0||CMPI(lk[lm],5)!=0){ printf("sentinel disturbed at v="); pz(v); printf("\n"); return 1; }
      int s=Jp-(j+1); g_s=s; g_ic=ic;
      /* new counter */
      SHR(nx,x,j); SHL(nx,nx,Jp-1); for(int i=1;i<Jp;i++) if(ld[i]) __gmpz_setbit(nx,i-1);
      int mn=m+s;
      /* remove old gaps 1..j */
      for(int i=1;i<=j;i++){ int id=gid(i); hdel(id); freegap(id); }
      int nbase=base+j-(Jp-1); if(nbase<1){ /* recenter: carried gaps j+1..m */ int tmpb=base; (void)tmpb;
        static int tmp[CAP]; int nc=m-j; for(int i=0;i<nc;i++) tmp[i]=arr[base+j+i]; int b2=CAP/2-mn/2; for(int i=0;i<nc;i++){ arr[b2+Jp-1+i]=tmp[i]; g[tmp[i]].pos=b2+Jp-1+i; } nbase=b2; }
      base=nbase; m=mn; SET(x,nx); SET(k0,lk[0]);
      for(int i=1;i<Jp;i++){ int id=newgap(); Fz(T2,x,i); SHL(T2,T2,1); SUB(g[id].L,lk[i],T2); g[id].e=E; g[id].D=m-ph-i; arr[base+i-1]=id; g[id].pos=base+i-1; g[id].hidx=-1; hins(id); }
      if(s==1) nC0++; else if(s==-2) nA++; else if(s==0) nV++; else nX++;
      if(CMPI(v,65536)>0){ long mbits=bb<ba?bb:ba; if(mbits<wmin){ wmin=mbits; wmind=mbefore-ic; }
        gapval(T3,0); /* dummy */
        if(mbits<mb){ printf("CL type=%s v=2^%ld i=%d m=%d depth=%d margin_bits(below,above)=(%ld,%ld)\n",s==1?"C0":s==-2?"A":"other",nbits(v)-1,ic,mbefore,mbefore-ic,bb,ba); } }
    }

    /* ===== agHA post-hook ===== */
    if(ha_m0>=1 && m>=1){ snap(KB,BB,tB);
      { static Z lb; static int li=0; if(!li){ ZI(lb); li=1; } SETI(lb,1); SHL(lb,lb,W+ph-1); SUB(lb,Es,lb); for(int i=1;i<=m-1;i++){ ha_chk[20]++; int cc=CMP(KB[i],lb); if(cc<0){ ha_mis++; printf("HA FI-4 bound violated i=%d\n",i);} else if(cc==0) ha_fi4min_hit++; } }
      static Z e0p, P; static int pz0=0; if(!pz0){ ZI(e0p); ZI(P); pz0=1; }
      int wasA=0;
      if(full){ ha_chk[17]++; }
      else if(type==1){ /* R */
        MULI(P,ha_Es0,3); SUB(P,P,BA); SUB(P,P,BA); ADD(P,P,eps0A); ha_cmp(4,KB[1],P,"K'1",1);
        for(int i=1;i<=ha_m0;i++) ha_cmp(4,KB[i+1],KA[i],"carried",i+1);
        SETI(P,1); SHL(P,P,W); ADD(P,P,ha_Es0); ha_cmp(4,KB[m],P,"top",m);
        epsz(e0p,m,ph,0); MULI(P,e0p,3); SHR(P,P,1); ADD(P,P,ha_Es0); ha_cmp(4,BB,P,"B'",0);
        SHL(P,e0p,1); ADD(P,P,ha_Es0); ha_cmp(15,tB,P,"t' R",0);
      } else if(type==2){
        if(ha_ph0==1){ for(int i=1;i<=m;i++) ha_cmp(5,KB[i],KA[i],"K",i); ha_cmp(5,BB,BA,"B",0); ADD(P,tA,eps0A); ha_cmp(15,tB,P,"t' T",0); }
        else { for(int i=1;i<=m;i++){ SUB(P,KA[i],Es); SHL(P,P,1); ADD(P,P,Es); ha_cmp(6,KB[i],P,"K",i);} SUB(P,BA,Es); SHL(P,P,1); ADD(P,P,Es); ha_cmp(6,BB,P,"B",0);
          epsz(e0p,m,ph,0); SUB(P,tA,Es); SHL(P,P,1); ADD(P,P,Es); ADD(P,P,e0p); ha_cmp(15,tB,P,"t' loneT",0); }
      } else {
        int s=g_s, c=ha_ic;
        if(s==-2){ wasA=1;
          if(c>=2){ SUB(P,KA[c-1],tA); SHL(P,P,2); ADD(P,P,KA[c+1]); ha_cmp(7,KB[c-1],P,"merged",c-1);
            for(int l=1;l<=c-2;l++){ SUB(P,KA[l],tA); SHL(P,P,2); ADD(P,P,tA); SUB(P,P,ecA); ha_cmp(7,KB[l],P,"lower",l); }
            for(int l=c;l<=m;l++) ha_cmp(19,KB[l],KA[l+2],"above",l);
            SUB(P,BA,tA); SHL(P,P,2); ADD(P,P,tA); SUB(P,P,ecA); ha_cmp(7,BB,P,"B'",0);
            SUB(P,tA,ecA); SHL(HT1,eps0A,2); ADD(P,P,HT1); ha_cmp(15,tB,P,"t' A",c);
          } else {
            for(int l=1;l<=m;l++) ha_cmp(19,KB[l],KA[l+2],"above",l);
            SUB(P,BA,tA); SHL(P,P,2); ADD(P,P,tA); SUB(HT1,KA[2],tA); if(BIT(HT1,0)) printf("HA odd\n"); SHR(HT1,HT1,1); SUB(P,P,HT1); MULI(HT1,eps0A,3); SUB(P,P,HT1); ha_cmp(8,BB,P,"B' c=1",0);
            SHL(HT1,eps0A,1); ADD(P,tA,HT1); ha_cmp(15,tB,P,"t' A1",1);
          }
          if(ha_c0pend){ if(c==ha_c0p+1){ int p=ha_c0p; int cat=p>=2?11:12;
              if(p>=2){ SUB(P,KC[p-1],tC); SHL(P,P,2); ADD(P,P,KC[p+1]); SHL(HT1,ecC,3); SUB(P,P,HT1); ha_cmp(cat,KB[p],P,"merged",p);
                for(int l=1;l<=p-2;l++){ SUB(P,KC[l],tC); SHL(P,P,2); ADD(P,P,tC); MULI(HT1,ecC,6); SUB(P,P,HT1); ha_cmp(cat,KB[l+1],P,"lower",l+1); }
                SUB(P,tC,BC); SHL(P,P,3); ADD(P,P,tC); SHL(HT1,eps0C,2); ADD(P,P,HT1); MULI(HT1,ecC,6); SUB(P,P,HT1); ha_cmp(cat,KB[1],P,"new gap1",1);
              } else { SUB(P,tC,BC); SHL(P,P,3); ADD(P,P,KC[2]); MULI(HT1,ecC,6); SUB(P,P,HT1); ha_cmp(cat,KB[1],P,"merged p=1",1); }
              for(int l=p+2;l<=ha_c0m;l++) ha_cmp(cat,KB[l-1],KC[l],"above",l-1);
              SHL(P,eps0C,0); MULI(P,eps0C,3); ADD(P,P,tC); MULI(HT1,ecC,6); SUB(P,P,HT1); ha_cmp(cat,BB,P,"B''",0);
            } else ha_chk[18]++; ha_c0pend=0; }
        } else if(s==1){ int p=c; int cat=p>=2?9:10;
          SUB(P,tA,BA); SHL(P,P,1); ADD(P,P,tA); if(p>=2){ ADD(P,P,eps0A); ADD(P,P,ecA);} else { SHL(HT1,eps0A,1); ADD(P,P,HT1);} ha_cmp(cat,KB[1],P,"K'1",1);
          for(int l=1;l<=p-2;l++){ ADD(P,KA[l],ecA); ha_cmp(cat,KB[l+1],P,"low",l+1); }
          if(p>=2){ SHR(HT1,ecA,1); ADD(P,KA[p-1],HT1); ha_cmp(cat,KB[p],P,"p-1",p); }
          MULI(HT1,ecA,3); ADD(P,tA,HT1); ha_cmp(cat,KB[p+1],P,"new p+1",p+1);
          if(p+1<=ha_m0){ SHL(HT1,ecA,1); ADD(P,KA[p+1],HT1); ha_cmp(cat,KB[p+2],P,"p+2",p+2); }
          for(int l=p+2;l<=ha_m0;l++) ha_cmp(19,KB[l+1],KA[l],"above",l+1);
          MULI(HT1,eps0A,3); SHR(HT1,HT1,2); ADD(P,tA,ecA); ADD(P,P,HT1); ha_cmp(cat,BB,P,"B'",0);
          ADD(P,tA,ecA); ADD(P,P,eps0A); ha_cmp(15,tB,P,"t' C0",p);
          if(ha_c0pend) ha_chk[18]++;
          ha_c0pend=1; ha_c0p=p; ha_c0m=ha_m0; for(int i=1;i<=ha_m0;i++) SET(KC[i],KA[i]); SET(BC,BA); SET(tC,tA); SET(ecC,ecA); SET(eps0C,eps0A);
        } else ha_chk[16]++;
      }
      if(!wasA && !(type==3 && !full && g_s==1) && ha_c0pend){ ha_chk[18]++; ha_c0pend=0; }
      ha_prev_ok=1; ha_prevm=m;
    } else ha_prev_ok=0;
    if(full) ha_c0pend=0;
    if(full || (type==2 && ha_ph0==0)) ha_tprev_ok=0;
    ha_lastA_c = (!full && type==3 && g_s==-2) ? ha_ic : 0;
    ADDI(v,v,1); nev++;
    long lb=nbits(v)-1;
    if(lb>=nextlb||CMP(v,V)>=0){
      printf("W v~2^%ld events=%ld [R %ld T %ld (lone %ld) C0 %ld A %ld V %ld other/full %ld/%ld] m=%d DFAviol=%ld | window min margin bits %ld (depth %d) | checked-vs-ref %ld | skipped cand %ld maxsmall %ld\n",lb,nev,nR,nT,nTl,nC0,nA,nV,nX,nfull,m,nviol,wmin,wmind,nchk,nskip,maxsmall); fflush(stdout);
      wmin=1L<<60; nextlb=lb+WIN; }
    (void)tlog;
  }
  { int NT=argc>5?atoi(argv[5]):0; if(NT>m) NT=m;
    printf("FINAL v~2^%ld m=%d ph=%d E=%ld k0_bits=%ld x_bits=%ld\n",nbits(v)-1,m,ph,E,nbits(k0),nbits(x));
    for(int dd=0; dd<NT; dd++){ int i=m-dd; kappa(ka,gid(i)); printf("TOP depth=%d kappa=",dd); if(nbits(ka)<200) pz(ka); else printf("~2^%ld",nbits(ka));
      if(i>=2){ kappa(kb,gid(i-1)); SHL(T1,ka,1); SUB(T1,kb,T1); printf(" Delta_i="); if(nbits(T1)<200) pz(T1); else printf("~2^%ld",nbits(T1)); }
      printf(" life=%.6Lf\n",(long double)__gmpz_get_d(ka)/ldexpl(1.0L,dd+1-ph)); } }
  printf("HA clock: event-to-event comparisons %ld, event time below the previous event time %ld (of which right after an A with c>=3: %ld)\n",ha_tev,ha_tdec,ha_tdec_A3);
  printf("HA summary: mismatches %ld\n",ha_mis); printf("HA FI-4 bound attained with equality %ld times\n",ha_fi4min_hit); for(int c=0;c<21;c++) printf("HA %-40s checks %ld\n",ha_nm[c],ha_chk[c]);
  return 0;
}
