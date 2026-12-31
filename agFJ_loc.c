/* agFJ_loc.c (agent FJ): test of Lemma FI-1 at the level of G (the gvisit of agFD_big/agFI_fast, copied verbatim below).
 * For every D_FA state s with bounce j <= m-1 (and also j = m, reported separately), compare
 *   (full)  gvisit on the whole state, with
 *   (local) agFI_fast's construction: gvisit on k0..k_j, d_1..d_{j+1}, k_{j+1}:=5, sentinel d_{j+2}=1, k_{j+2}=5;
 *           new prefix = local gaps below the image Jp of j+1, s = Jp-(j+1), gaps/bits >= j+1 carried with index +s,
 *           x' = floor(x/2^j) 2^(Jp-1) + low bits.
 * Also checks: kappa'_{i+s} = kappa_i (i >= j+1), G(s) has NF and no-11 (Section "post-event" of AGFJ), k0' >= 1.
 * usage: agFJ_loc ex MMAX KMAX K0MAX     |  agFJ_loc rnd COUNT MMAX KMAX SEED */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MX 64
static const char*why;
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
static Z T1,T2,T3;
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
/* ---------------- test ---------------- */
static int M; static long K[MX+8]; static int Dd[MX+8];
static long cnt[8], fail[8];
static int dfa(void){ /* D_FA on (M,K,Dd) */
  if(K[0]<1) return 0;
  for(int i=1;i<M;i++){ if(K[i]==0&&Dd[i]==0&&Dd[i+1]==1) return 0; if(K[i]==0&&Dd[i]==1&&Dd[i+1]==1) return 0; }
  if(M>=1 && Dd[M]==0 && K[M]==0) return 0; /* last cell is 1 */
  for(int i=1;i<=M-1;i++){ if(i+1==M&&Dd[M]==1&&K[M]==0) continue; if(K[i]<2&&K[i+1]<2) return 0; }
  return 1; }
static Z fk[MX+8], lk[MX+8], X, NX, ka, kb; static int fd[MX+8], ld[MX+8];
static void test(void){
  if(!dfa()) return;
  int j=1; while(j<=M&&Dd[j]==0) j++;
  /* full */
  int fm=M; for(int i=0;i<=M;i++){ SETI(fk[i],K[i]); fd[i]=Dd[i]; }
  if(gvisit(fk,fd,&fm)){ fail[0]++; printf("full gvisit error %s\n",why); return; }
  /* post-event: NF, no-11, k0>=1, gaps >= 0, last cell 1 */
  { int bad=0; if(CMPI(fk[0],1)<0) bad=1; for(int i=1;i<=fm;i++) if(SGN(fk[i])<0) bad=1;
    for(int i=1;i<fm;i++) if(SGN(fk[i])==0&&fd[i+1]==1) bad=1;   /* 0 1 (NF) or 1 1 */
    if(fm>=1&&fd[fm]==0&&SGN(fk[fm])==0) bad=1;
    cnt[1]++; if(bad){ fail[1]++; if(fail[1]<5){ printf("output not NF/no-11/k0>=1:"); for(int i=0;i<=M;i++) printf(" %d:%ld",i?Dd[i]:-1,K[i]); printf("\n"); } } }
  if(j>M){ cnt[7]++; return; }  /* R: only the output check */
  if(j==M){ cnt[2]++; return; }  /* j = m: agFI_fast uses the whole visit */
  /* local, exactly as agFI_fast lines 216-229 */
  for(int i=0;i<=j;i++){ SETI(lk[i],K[i]); ld[i]=Dd[i]; }
  ld[j+1]=Dd[j+1]; SETI(lk[j+1],5); ld[j+2]=1; SETI(lk[j+2],5);
  int lm=j+2; int dj1=ld[j+1];
  cnt[0]++;
  if(gvisit(lk,ld,&lm)){ fail[0]++; printf("local gvisit error %s\n",why); return; }
  int Jp=lm-1; if(ld[lm]!=1||ld[Jp]!=dj1||CMPI(lk[Jp],5)!=0||CMPI(lk[lm],5)!=0){ fail[2]++; printf("sentinel disturbed\n"); return; }
  int s=Jp-(j+1); int mn=M+s;
  int bad=0;
  if(fm!=mn) bad=1;
  else { if(CMP(fk[0],lk[0])!=0) bad=1;
    for(int i=1;i<Jp;i++){ if(CMP(fk[i],lk[i])!=0||fd[i]!=ld[i]) bad=1; }
    for(int i=j+1;i<=M;i++){ if(CMPI(fk[i+s],K[i])!=0||fd[i+s]!=Dd[i]) bad=1; } }
  /* counters and kappa carry */
  SETI(X,0); for(int i=M;i>=1;i--){ SHL(X,X,1); if(Dd[i]) ADDI(X,X,1); }
  SHR(NX,X,j); SHL(NX,NX,Jp-1); for(int i=1;i<Jp;i++) if(ld[i]) __gmpz_setbit(NX,i-1);
  if(!bad){ SETI(T3,0); for(int i=fm;i>=1;i--){ SHL(T3,T3,1); if(fd[i]) ADDI(T3,T3,1); } if(CMP(T3,NX)!=0) bad=2; }
  if(!bad) for(int i=j+1;i<=M;i++){ Fz(T2,X,i); SHL(T2,T2,1); SETI(ka,K[i]); SUB(ka,ka,T2); Fz(T2,NX,i+s); SHL(T2,T2,1); SETI(kb,K[i]); SUB(kb,kb,T2); if(CMP(ka,kb)!=0) bad=3; }
  if(bad){ fail[3]++; if(fail[3]<10){ printf("MISMATCH(%d) j=%d s=%d:",bad,j,s); for(int i=0;i<=M;i++) printf(" %d:%ld",i?Dd[i]:-1,K[i]); printf("\n"); } }
  else cnt[3+ (s==1?0: s==-2?1: s==0?2:3)]++;
}
static int KM,K0M;
static void rec(int i){ if(i>M){ test(); return; }
  for(int b=0;b<2;b++){ Dd[i]=b; for(long g=0;g<=KM;g++){ K[i]=g; rec(i+1); } } }
int main(int argc,char**argv){
  for(int i=0;i<MX;i++){ ZI(pos[i]); ZI(q[i]); }
  for(int i=0;i<MX+8;i++){ ZI(fk[i]); ZI(lk[i]); }
  ZI(T1);ZI(T2);ZI(T3);ZI(P);ZI(E_);ZI(Eold);ZI(X);ZI(NX);ZI(ka);ZI(kb);
  if(!strcmp(argv[1],"ex")){ int MM=atoi(argv[2]); KM=atoi(argv[3]); K0M=atoi(argv[4]);
    for(M=1;M<=MM;M++) for(long k0=1;k0<=K0M;k0++){ K[0]=k0; rec(1); } }
  else { long C=atol(argv[2]); int MM=atoi(argv[3]); KM=atoi(argv[4]); srand(atoi(argv[5]));
    for(long t=0;t<C;t++){ M=2+rand()%(MM-1); K[0]=1+rand()%KM;
      for(int i=1;i<=M;i++){ Dd[i]=rand()&1; int r=rand()%10; K[i]= r<2?0 : r<3?1 : r<5? rand()%8 : rand()%KM; }
      test(); } }
  printf("bounce j<=m-1 compared %ld (C0-like s=+1 %ld, A s=-2 %ld, s=0 %ld, other s %ld), j=m %ld, R %ld | G(s) NF/no11/k0 checked %ld fails %ld | gvisit errors %ld sentinel %ld MISMATCH %ld\n",
    cnt[0],cnt[3],cnt[4],cnt[5],cnt[6],cnt[2],cnt[7],cnt[1],fail[1],fail[0],fail[2],fail[3]);
  return 0; }
