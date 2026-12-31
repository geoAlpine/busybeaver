/* agFD_big.c (agent FD): accelerated G (agFA_acc128.c algorithm) in GMP big integers, with
 *  (a) the exact G visit gvisit() at every event (same code as agFA_acc128.c, ported to big integers),
 *  (b) the closed-form charge map pred() of AGFD §1 checked against (a) at every event,
 *  (c) D_FA checked at every event state, and the collision margins logged.
 * usage: agFD_big LOG2_MAXVISITS PRINTB [MARGINBITS]
 *   PRINTB 1: print every event state "B v | k0 d:k ..." (to compare with fd_ev / agFA_acc128).
 *   closings with margin < 2^MARGINBITS are printed in full ("CL ...").
 * GMP is used through hand-written prototypes (libgmp.so.10 is installed, gmp.h is not). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { int a; int s; void* d; } mz; typedef mz Z[1];
void __gmpz_init(Z); void __gmpz_set(Z,const Z); void __gmpz_set_si(Z,long);
void __gmpz_add(Z,const Z,const Z); void __gmpz_sub(Z,const Z,const Z);
void __gmpz_mul_2exp(Z,const Z,unsigned long); void __gmpz_fdiv_q_2exp(Z,const Z,unsigned long);
int __gmpz_cmp(const Z,const Z); int __gmpz_cmp_si(const Z,long); int __gmpz_tstbit(const Z,unsigned long);
void __gmpz_add_ui(Z,const Z,unsigned long); void __gmpz_sub_ui(Z,const Z,unsigned long);
void __gmpz_mul_si(Z,const Z,long); void __gmpz_neg(Z,const Z); char* __gmpz_get_str(char*,int,const Z);
unsigned long __gmpz_scan1(const Z,unsigned long); size_t __gmpz_sizeinbase(const Z,int); void __gmpz_abs(Z,const Z); double __gmpz_get_d(const Z);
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
#define MX 6000
static Z k[MX]; static int d[MX], m; static const char*why;
static Z T1,T2,T3;
static void pz(const Z x){ char*s=__gmpz_get_str(NULL,10,x); fputs(s,stdout); free(s); }
static long nbits(const Z x){ if(SGN(x)==0) return 0; return (long)__gmpz_sizeinbase(x,2); }
static void Fz(Z r,const Z c,int i){ /* floor((c+2^i)/2^(i+1)), c>=0 */ SETI(T1,1); SHL(T1,T1,i); ADD(T1,T1,c); SHR(r,T1,i+1); }
static Z X; /* counter */
static void counter(Z r){ SETI(r,0); for(int i=m;i>=1;i--){ SHL(r,r,1); if(d[i]) ADDI(r,r,1); } }
/* ---------- exact G visit (agFA_acc128.c gvisit, big integers) ---------- */
static Z pos[MX], q[MX], P, E, Eold;
static int gvisit(void){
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
  SUBI(Eold,P,1); ADDI(E,Eold,shift);
  if(R){ ADDI(pos[n],Eold,3+shift); bit[n]=1; n++; SET(E,pos[n-1]); }
  for(int t=1;t<n;t++) if(CMP(pos[t],pos[t-1])<0){ SUBI(T1,pos[t-1],1); if(CMP(pos[t],T1)==0&&bit[t]==0&&bit[t-1]==1){ SET(T2,pos[t]); SET(pos[t],pos[t-1]); SET(pos[t-1],T2); bit[t]=1; bit[t-1]=0; } else { why="order"; return 1; } }
  int n2=0;
  for(int t=0;t<n;t++){ if(t+1<n&&bit[t]==0&&bit[t+1]==1){ ADDI(T1,pos[t],1); if(CMP(pos[t+1],T1)==0){ t++; continue; } } SET(q[n2],pos[t]); qb[n2]=bit[t]; n2++; }
  while(n2>0&&qb[n2-1]==0&&CMP(q[n2-1],E)>=0){ if(CMP(q[n2-1],E)==0) SUBI(E,E,1); n2--; }
  m=n2; if(m==0){ ADDI(T1,E,1); if(BIT(T1,0)){why="parity0";return 1;} SHR(k[0],T1,1); }
  else { if(BIT(q[0],0)){why="parity";return 1;} SHR(k[0],q[0],1);
    for(int i=1;i<m;i++){ SUB(T1,q[i],q[i-1]); SUBI(T1,T1,1); if(SGN(T1)<0||BIT(T1,0)){why="parity";return 1;} SHR(k[i],T1,1); }
    SUB(T1,E,q[m-1]); if(SGN(T1)<0||BIT(T1,0)){why="end parity";return 1;} SHR(k[m],T1,1); }
  for(int i=1;i<=m;i++) d[i]=qb[i-1];
  return 0;
}
/* ---------- closed-form charge map (AGFD §1) ---------- */
static Z KA[MX], PK[MX], px, pk0, Q; static int pm; static const char*ptyp;
static int pr_p, pr_j;
static int pred(void){
  counter(X);
  for(int i=1;i<=m;i++){ Fz(T2,X,i); SHL(T2,T2,1); SUB(KA[i],k[i],T2); }
  int j=1; while(j<=m&&d[j]==0) j++; pr_j=j;
  int np=0,pp=0; for(int i=1;i<j && i<m;i++) if(SGN(k[i])==0 && d[i]==0 && d[i+1]==0){ np++; pp=i; }
  pr_p=pp;
  if(SGN(X)==0){ if(np>1 || (np==1 && pp+1!=m)){ ptyp="RZZgen"; return 1; }
    if(np==1){ int p=pp; pm=m-1; SETI(px,1); SHL(px,px,pm); SUBI(px,px,1); ADDI(pk0,k[0],3);
      for(int i=1;i<=p-2;i++){ SETI(T1,1); SHL(T1,T1,pm-i); SUB(PK[i],KA[i],T1); }
      SETI(T1,1); SHL(T1,T1,pm-p+1); ADD(PK[p-1],KA[p-1],KA[p+1]); SUB(PK[p-1],PK[p-1],T1); SETI(PK[pm],0); ptyp="RZZ"; return 0; }
    int M=m+2; pm=M; SETI(px,1); SHL(px,px,M); SUBI(px,px,2); SETI(pk0,1);
    SETI(T1,1); SHL(T1,T1,M-1); ADDI(PK[1],k[0],1); SUB(PK[1],PK[1],T1);
    for(int i=1;i<=m;i++){ SETI(T1,1); SHL(T1,T1,M-1-i); SUB(PK[i+1],KA[i],T1); } SETI(PK[M],0); ptyp="R"; return 0; }
  if(np>1){ ptyp="C0multi"; return 1; }
  if(np==1){ int p=pp; if(j<p+2){ ptyp="C0j"; return 1; }
    pm=m+1; SHL(px,X,1); SETI(T1,1); SHL(T1,T1,p+1); SUB(px,px,T1); SUBI(px,px,2); SETI(pk0,1);
    if(p>=2){ ADDI(PK[1],k[0],1); SUB(PK[1],PK[1],X); SETI(T1,1); SHL(T1,T1,p); ADD(PK[1],PK[1],T1); }
    else { ADDI(PK[1],k[0],2); SUB(PK[1],PK[1],X); }
    for(int l=1;l<=p-2;l++){ SETI(T1,1); SHL(T1,T1,p-l); ADD(PK[l+1],KA[l],T1); }
    if(p>=2) ADDI(PK[p],KA[p-1],1);
    ADDI(PK[p+1],KA[p],3); ADDI(PK[p+2],KA[p+1],1);
    for(int l=p+2;l<=m;l++) SET(PK[l+1],KA[l]);
    ptyp=(p==1)?"C0b":"C0";
    if(j==m && SGN(k[m])==0 && d[m]==1){ pm=m; ptyp="C0T"; }
    return 0; }
  if(j>=2 && j<=m && CMPI(k[j-1],1)==0){
    __gmpz_neg(T3,KA[j-1]); if(SGN(T3)<=0 || !BIT(T3,0)){ ptyp="Abad"; return 1; } SUBI(Q,T3,1); SHR(Q,Q,1); /* q */
    pm=m-2;
    if(j>=3){ ADDI(px,Q,1); SHL(px,px,j-2); SUBI(px,px,1); ADDI(pk0,k[0],3);
      MULI(T2,Q,3); ADDI(T2,T2,1);
      for(int l=1;l<=j-3;l++){ SHL(T1,T2,j-2-l); ADD(PK[l],KA[l],T1); }
      SHL(T1,KA[j-1],1); SUB(PK[j-2],KA[j-2],T1); ADD(PK[j-2],PK[j-2],KA[j]);
    } else { SET(px,Q); ADDI(pk0,k[0],3); ADD(pk0,pk0,k[2]); }
    for(int l=j-1;l<=m-2;l++) SET(PK[l],KA[l+2]);
    ptyp="A"; return 0; }
  if(j==m && SGN(k[m])==0 && d[m]==1){ pm=m-1; SUBI(px,X,1); ADDI(pk0,k[0],BIT(X,0)?1:3); for(int l=1;l<=m-1;l++) SET(PK[l],KA[l]); ptyp="T"; return 0; }
  pm=m; SUBI(px,X,1); ADDI(pk0,k[0],BIT(X,0)?1:3); for(int l=1;l<=m;l++) SET(PK[l],KA[l]); ptyp="V"; return 0;
}

/* ---------- charge-level (Delta) formulas of AGFD §1, checked against the true post-event state ---------- */
static Z DB[MX], DA[MX], KB[MX], k0b, xb; static int mb_, jb, pb; static long ndchk=0, ndbad=0;
static void save_before(void){ mb_=m; jb=pr_j; pb=pr_p; SET(k0b,k[0]); counter(xb); for(int i=1;i<=m;i++) SET(KB[i],KA[i]);
  for(int i=2;i<=m;i++){ SHL(T1,KB[i],1); SUB(DB[i],KB[i-1],T1); } }
static int dexp(int i,Z r){ /* expected Delta'_i ; return 0 if no prediction for this index */
  int mo=mb_, j=jb, p=pb;
  if(!strcmp(ptyp,"R")){ int M=mo+2; if(i==2){ ADDI(r,k0b,1); SHL(T1,KB[1],1); SUB(r,r,T1); return 1; }
    if(i>=3&&i<=M-1){ SET(r,DB[i-1]); return 1; } if(i==M){ SUBI(r,KB[mo],2); return 1; } return 0; }
  if(!strcmp(ptyp,"T")||!strcmp(ptyp,"V")){ if(i>=2&&i<=pm){ SET(r,DB[i]); return 1; } return 0; }
  if(!strcmp(ptyp,"C0")||!strcmp(ptyp,"C0T")){
    if(i==2){ if(p>=3){ ADDI(r,k0b,1); SUB(r,r,xb); SHL(T1,KB[1],1); SUB(r,r,T1); return 1; }
              if(p==2){ ADDI(r,k0b,3); SUB(r,r,xb); SHL(T1,KB[1],1); SUB(r,r,T1); return 1; } }
    if(i>=3&&i<=p-1){ SET(r,DB[i-1]); return 1; }
    if(i==p&&p>=3){ ADDI(r,DB[p-1],2); return 1; }
    if(i==p+1&&p>=2){ SUBI(r,DB[p],5); return 1; }
    if(i==p+2&&p+1<=mo){ ADDI(r,DB[p+1],1); return 1; }
    if(i==p+3&&p+2<=mo){ ADDI(r,DB[p+2],1); return 1; }
    if(i>=p+4&&i<=pm){ SET(r,DB[i-1]); return 1; } return 0; }
  if(!strcmp(ptyp,"C0b")){
    if(i==2){ ADDI(r,k0b,0); SUBI(r,r,4); SUB(r,r,xb); SHL(T1,KB[1],1); SUB(r,r,T1); return 1; }
    if(i==3){ ADDI(r,DB[2],1); return 1; } if(i==4&&3<=mo){ ADDI(r,DB[3],1); return 1; }
    if(i>=5&&i<=pm){ SET(r,DB[i-1]); return 1; } return 0; }
  if(!strcmp(ptyp,"A")){
    if(i>=2&&i<=j-3){ SET(r,DB[i]); return 1; }
    if(i==j-2&&j>=4){ ADD(r,DB[j-2],DB[j]); SUBI(r,r,1); return 1; }
    if(i==j-1&&j>=3&&j+1<=mo){ ADD(r,DB[j-1],DB[j+1]); return 1; }
    if(i>=j&&i<=pm){ SET(r,DB[i+2]); return 1; } return 0; }
  return 0;
}
static void dcheck(void){
  counter(X); for(int i=1;i<=m;i++){ Fz(T2,X,i); SHL(T2,T2,1); SUB(KA[i],k[i],T2); }
  for(int i=2;i<=m;i++){ SHL(T1,KA[i],1); SUB(DA[i],KA[i-1],T1); }
  for(int i=2;i<=m;i++){ if(dexp(i,T3)){ ndchk++; if(CMP(T3,DA[i])!=0){ ndbad++; if(ndbad<20){ printf("DELTA MISMATCH %s i=%d j=%d p=%d m=%d->%d\n",ptyp,i,jb,pb,mb_,m); } } } }
}
static long nchk=0,nbad=0,nun=0; static double Hall=0,Hshal=0,Hdeep=0,H120=0;
static int cmpst(void){
  counter(X); int bad=0;
  if(m!=pm||CMP(X,px)!=0||CMP(k[0],pk0)!=0) bad=1;
  else for(int i=1;i<=m;i++){ Fz(T2,X,i); SHL(T2,T2,1); SUB(T1,k[i],T2); if(CMP(T1,PK[i])!=0){ bad=1; break; } }
  nchk++; if(bad) nbad++; return bad;
}
static void pst(const char*tag,const Z v){ printf("%s ",tag); pz(v); printf(" | "); pz(k[0]); for(int i=1;i<=m;i++){ printf(" %d:",d[i]); pz(k[i]); } printf("\n"); }
int main(int argc,char**argv){
  int LV=atoi(argv[1]); int printb=atoi(argv[2]); int mb=argc>3?atoi(argv[3]):40;
  for(int i=0;i<MX;i++){ ZI(k[i]); ZI(pos[i]); ZI(q[i]); ZI(KA[i]); ZI(PK[i]); }
  for(int i=0;i<MX;i++){ ZI(DB[i]); ZI(DA[i]); ZI(KB[i]); } ZI(k0b); ZI(xb); ZI(T1);ZI(T2);ZI(T3);ZI(P);ZI(E);ZI(Eold);ZI(X);ZI(px);ZI(pk0);ZI(Q);
  Z V,v,c,xs,x1,tt,odd,lim,minmarg; ZI(V);ZI(v);ZI(c);ZI(xs);ZI(x1);ZI(tt);ZI(odd);ZI(lim);ZI(minmarg);
  SETI(V,1); SHL(V,V,LV); m=0; SETI(k[0],2); SETI(v,1);
  long nev=0,nviol=0,nR=0,nA=0,nC0=0,nT=0,nV=0; long nextlb=1; long wmin=1L<<60; int wmini=0; long wn=0;
  SETI(minmarg,-1);
  while(CMP(v,V)<0){
    if(m>MX-10){ printf("m too large\n"); return 1; }
    counter(c);
    for(int i=1;i<=m;i++){ Fz(T2,c,i); SHL(T2,T2,1); SUB(KA[i],k[i],T2); }
    SETI(xs,0);
    for(int i=1;i<=m-1;i++){ if(SGN(KA[i])>0) continue;
      __gmpz_neg(T3,KA[i]);
      if(BIT(T3,0)){ SHL(x1,T3,i); if(CMP(x1,c)<=0&&CMP(x1,xs)>0) SET(xs,x1); }
      else { ADDI(T1,T3,1); SHL(x1,T1,i); if(CMP(x1,c)<=0&&CMP(x1,xs)>0) SET(xs,x1); SHL(x1,T3,i); if(CMP(x1,c)<=0&&CMP(x1,xs)>0) SET(xs,x1); } }
    if(m>=1 && d[m]==1 && SGN(k[m])==0){ SETI(x1,1); SHL(x1,x1,m-1); if(CMP(x1,c)<=0&&CMP(x1,xs)>0) SET(xs,x1); }
    SUB(tt,c,xs);
    if(SGN(tt)>0){ ADDI(T1,c,1); SHR(T1,T1,1); ADDI(T2,xs,1); SHR(T2,T2,1); SUB(odd,T1,T2);
      MULI(T1,tt,3); ADD(k[0],k[0],T1); MULI(T1,odd,2); SUB(k[0],k[0],T1);
      for(int i=1;i<=m;i++){ Fz(T2,xs,i); SHL(T2,T2,1); ADD(k[i],KA[i],T2); d[i]=BIT(xs,i-1); }
      ADD(v,v,tt); }
    /* D_FA at the event state */
    { int ok=(m==0||SGN(k[0])>0); for(int i=1;i<=m-1;i++){ if(i+1==m&&d[m]==1&&SGN(k[m])==0) continue; if(CMPI(k[i],2)<0&&CMPI(k[i+1],2)<0) ok=0; }
      for(int i=1;i<m;i++) if(SGN(k[i])==0&&d[i]==0&&d[i+1]==1) ok=0;  /* NF */
      for(int i=1;i<m;i++) if(SGN(k[i])==0&&d[i]==1&&d[i+1]==1) ok=0;  /* no 11 */
      if(!ok){ nviol++; printf("DFA VIOLATION at v="); pz(v); printf("\n"); } }
    if(printb) pst("B",v);
    int un=pred();
    if(un){ printf("UNHANDLED (exact G visit only) %s at v=2^%ld m=%d j=%d pairs below j at:",ptyp,nbits(v)-1,m,pr_j);
      for(int i=1;i<pr_j && i<m;i++) if(SGN(k[i])==0&&d[i]==0&&d[i+1]==0){ printf(" p=%d (depth %d) gap below=",i,m-i); pz(i>=2?k[i-1]:k[0]); printf(" gap above="); pz(k[i+1]); }
      printf("\n"); nun++; }
    /* collision margins */
    if(!strcmp(ptyp,"C0")||!strcmp(ptyp,"C0b")||!strcmp(ptyp,"C0T")||!strcmp(ptyp,"A")){
      int i=(ptyp[0]=='A')?pr_j-1:pr_p;  /* closing gap index */
      Z *below=(i>=2)?&k[i-1]:&k[0]; Z *above=(i+1<=m)?&k[i+1]:NULL;
      long bb=nbits(*below), ba=above?nbits(*above):999;
      const Z *mn= (above && CMP(*above,*below)<0)? (const Z*)above : (const Z*)below;
      if(CMPI(v,65536)>0 && (SGN(minmarg)<0 || CMP(*mn,minmarg)<0)) SET(minmarg,*mn);
      long mbits=bb<ba?bb:ba; if(mbits<wmin){ wmin=mbits; wmini=m-i; }
      if(mbits<mb){ printf("CL %s v=2^%ld i=%d m=%d depth=%d below=",ptyp,nbits(v)-1,i,m,m-i); pz(*below); printf(" above="); if(above) pz(*above); else printf("-");
        /* charges Delta_i, Delta_{i+1} */
        if(i>=2){ SHL(T1,KA[i],1); SUB(T1,KA[i-1],T1); printf(" D_i="); pz(T1); }
        if(i+1<=m){ SHL(T1,KA[i+1],1); SUB(T1,KA[i],T1); printf(" D_i+1="); pz(T1); }
        printf("\n"); }
      { double hb=2.0/(__gmpz_get_d(*below)+1.0), ha=above?2.0/(__gmpz_get_d(*above)+1.0):0; double h=hb+ha;
        int lbv=(int)nbits(v)-1; if(lbv>=30){ Hall+=h; if(m-i<=40) Hshal+=h; else Hdeep+=h; if(lbv>=120){ H120+=h; } } }
      wn++; }
    if(!strcmp(ptyp,"R")||!strcmp(ptyp,"RZZ")) nR++; else if(ptyp[0]=='A') nA++; else if(ptyp[0]=='C') nC0++; else if(ptyp[0]=='T') nT++; else nV++;
    save_before();
    if(gvisit()){ printf("ERR %s at visit ",why); pz(v); printf("\n"); return 1; }
    if(!un && cmpst()){ printf("CHARGEMAP MISMATCH %s at v=",ptyp); pz(v); printf("\n"); return 1; }
    if(!un) dcheck();
    ADDI(v,v,1); nev++;
    long lb=nbits(v)-1;
    if(lb>=nextlb||CMP(v,V)>=0){
      printf("W v~2^%ld events=%ld [R %ld A %ld C0 %ld T %ld V %ld] m=%d DFAviol=%ld chargemap-checked=%ld unhandled=%ld delta-formula-checks=%ld bad=%ld | window collisions %ld, min margin bits %ld (depth %d) | top gap bits %ld (",lb,nev,nR,nA,nC0,nT,nV,m,nviol,nchk,nun,ndchk,ndbad,wn,wn?wmin:-1,wmini,nbits(k[m]));
      if(nbits(k[m])<40) pz(k[m]); printf(") | min margin after 2^16 = "); pz(minmarg); printf(" | H(v>=2^30) all %.3g shallow(depth<=40) %.3g deep %.3g ; H(v>=2^120) %.3g\n",Hall,Hshal,Hdeep,H120); fflush(stdout);
      wmin=1L<<60; wn=0; nextlb=lb+8; }
  }
  if(printb==2) pst("FINAL",v);
  return 0;
}
