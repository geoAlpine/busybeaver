/* agHA_ex.c (agent HA): exhaustive small-state test of the AGGF closing-time maps (R, T with ph=1, lone T, A c>=2, A c=1,
 * C0 p>=2, C0 p=1, the C0-then-A composite) and of the C2 clock identity, against the exact G visit (gvisit of agFD_big /
 * agFI_fast, copied verbatim from agFJ_loc.c). Every D_FA state with m <= MMAX, gaps <= KMAX, k0 <= K0MAX; both ph = 0 and 1
 * (the algebra does not depend on ph except at R and T). Quantities K, B, t are scaled by 2^W (exact, __int128).
 * usage: agHA_ex MMAX KMAX K0MAX  |  agHA_ex rnd COUNT MMAX KMAX SEED */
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
long __gmpz_get_si(const Z);
typedef __int128 I;
#define WW 40
static int M; static long K[MX+8]; static int Dd[MX+8];
static long chk[32], mis[32]; static const char*nm[32]={"C2","R","T ph=1","lone T","V (K,B,t)","A c>=2","A c=1","C0 p>=2","C0 p=1",
 "C0A p>=2","C0A p=1","event time t=K_c","above c+1 unchanged","j=m A (info)","j=m C0 (info)","C0: next event not its A","margins","FI-4 bound K-E>=-2^(ph-1) (i<=m-1)","FI-4 bound attained (info, not a mismatch)"};
static long F(long x,int i){ return (x+(1L<<i))>>(i+1); }
static I P2(int e){ return ((I)1)<<e; }
/* state -> scaled K[1..m], B, t; E given, ph given */
static void kst(int m,const long*k,const int*d,long E,int ph,I*Kk,I*B,I*t,long*xo){
  long x=0; for(int i=m;i>=1;i--) x=2*x+d[i];
  I Es=(I)E<<WW;
  for(int i=1;i<=m;i++){ long ka=k[i]-2*F(x,i); Kk[i]=Es+(I)ka*P2(WW-(m-ph-i+1)); }
  long k0v=k[0]+x+2*(x/2); I K0=Es+(I)k0v*P2(WW-(m-ph+1));
  *B=(3*Es-K0)/2; *t=Es-(I)x*P2(WW-(m-ph+1)); *xo=x; }
static I eps(int m,int ph,int i){ return P2(WW-(m-ph-i+1)); }
static int LN; static void ckl(int c,I a,I b,int ln);
#define ck(c,a,b) ckl(c,a,b,__LINE__)
static void ckl(int c,I a,I b,int ln){ chk[c]++; if(a!=b){ mis[c]++; if(mis[c]<=5){ printf("MISMATCH [%s] line %d diff/2^(W-8)=%lld state:",nm[c],ln,(long long)((a-b)>>(WW-8))); for(int i=0;i<=M;i++) printf(" %d:%ld",i?Dd[i]:-1,K[i]); printf("\n"); } } }
/* classify state: returns 0 V, 1 A (c), 2 C0 (p), 3 R, 4 T, 5 other (multi pair / RZZ / tie) */
static int classify(int m,const long*k,const int*d,int*cp){
  int j=1; while(j<=m&&d[j]==0) j++;
  int np=0,p=0; for(int i=1;i+1<=m&&i<=j-2;i++) if(k[i]==0){ np++; p=i; }
  if(j>m){ for(int i=1;i<m;i++) if(k[i]==0) return 5; return 3; }
  if(np>1) return 5;
  if(np==1){ if(j-1>=p+2 && k[j-1]==1) return 5; /* C0/A tie: whole visit in the engine */ *cp=p; return 2; }
  if(j>=2&&k[j-1]==1){ *cp=j-1; return 1; }
  if(j==m&&k[m]==0) return 4;
  return 0; }
static Z fk[MX+8]; static int fd[MX+8];
static int dovisit(int m,const long*k,const int*d,long*ko,int*dout){ int fm=m; for(int i=0;i<=m;i++){ SETI(fk[i],k[i]); fd[i]=d[i]; }
  if(gvisit(fk,fd,&fm)) return -1; for(int i=0;i<=fm;i++){ ko[i]=__gmpz_get_si(fk[i]); dout[i]=fd[i]; } return fm; }
static int dfa(int m,const long*k,const int*d){
  if(k[0]<1) return 0;
  for(int i=1;i<m;i++){ if(k[i]==0&&d[i]==0&&d[i+1]==1) return 0; if(k[i]==0&&d[i]==1&&d[i+1]==1) return 0; }
  if(m>=1 && d[m]==0 && k[m]==0) return 0;
  for(int i=1;i<=m-1;i++){ if(i+1==m&&d[m]==1&&k[m]==0) continue; if(k[i]<2&&k[i+1]<2) return 0; }
  return 1; }
static void test(void){
  if(!dfa(M,K,Dd)) return;
  long E=5;
  for(int ph=0;ph<=1;ph++){
    I Ka[MX+8],Kb[MX+8],Kc[MX+8],Ba,Bb,ta,tb; long x,x2; long k2[MX+8]; int d2[MX+8];
    kst(M,K,Dd,E,ph,Ka,&Ba,&ta,&x);
    I e0=eps(M,ph,0);
    for(int i=1;i<=M-1;i++){ I lb=(I)E*P2(WW)-P2(WW+ph-1); chk[17]++; if(Ka[i]<lb){ mis[17]++; } if(Ka[i]==lb) chk[18]++; }
    { I lhs=(I)K[0]*e0, rhs=2*(ta-Ba)+((x&1)?e0:0); ck(0,lhs,rhs); }
    int c=0; int ty=classify(M,K,Dd,&c);
    if(ty==5) continue;
    int j=1; while(j<=M&&Dd[j]==0) j++;
    if(ty==3&&ph==1) continue;           /* R only at ph = 0 */
    int m2=dovisit(M,K,Dd,k2,d2); if(m2<0){ continue; }
    long E2=E+(ty==3?1:0); int ph2=ph; if(ty==3) ph2=1; if(ty==4) ph2=0;
    kst(m2,k2,d2,E2,ph2,Kb,&Bb,&tb,&x2);
    I Es=(I)E<<WW;
    if(ty==3){ ck(1,Kb[1],3*Es-2*Ba+e0); for(int i=1;i<=M;i++) ck(1,Kb[i+1],Ka[i]); ck(1,Kb[m2],Es+P2(WW)); ck(1,Bb,Es+3*eps(m2,1,0)/2); continue; }
    if(ty==4){ if(ph==1){ for(int i=1;i<=m2;i++) ck(2,Kb[i],Ka[i]); ck(2,Bb,Ba); ck(2,tb,ta+e0); }
               else { for(int i=1;i<=m2;i++) ck(3,Kb[i],Es+2*(Ka[i]-Es)); ck(3,Bb,Es+2*(Ba-Es)); ck(3,tb,Es+2*(ta-Es)+eps(m2,ph2,0)); } continue; }
    if(ty==0){ for(int i=1;i<=M;i++) ck(4,Kb[i],Ka[i]); ck(4,Bb,Ba); ck(4,tb,ta+e0); continue; }
    int top=(j==M); I ec=eps(M,ph,c);
    ck(11,ta,Ka[c]);
    if(ty==1){ /* A at c */
      long q=x>>(c+1);
      if(c>=2){ ck(top?13:16,(I)K[c-1]*ec,2*(Ka[c-1]-Ka[c])); }
      if(c+1<=M){ ck(top?13:16,(I)K[c+1]*2*ec,Ka[c+1]-Ka[c]-ec+((q&1)?2*ec:0)); }
      int cat=top?13:(c>=2?5:6);
      if(m2!=M-2){ ck(cat,1,0); continue; }
      if(c>=2){ ck(cat,Kb[c-1],Ka[c+1]+4*(Ka[c-1]-ta)); for(int l=1;l<=c-2;l++) ck(cat,Kb[l],ta+4*(Ka[l]-ta)-ec);
        ck(cat,Bb,ta+4*(Ba-ta)-ec); ck(cat,tb,ta-ec+4*e0); }
      else { ck(cat,Bb,ta+4*(Ba-ta)-(Ka[2]-ta)/2-3*e0); ck(cat,tb,ta+2*e0); }
      for(int l=c;l<=m2;l++) ck(top?13:12,Kb[l],Ka[l+2]);
      continue; }
    /* C0 at p = c */
    int p=c; long h=x>>(p+1);
    if(p>=2) ck(top?14:16,(I)K[p-1]*ec,2*(Ka[p-1]-Ka[p]));
    if(p+1<=M) ck(top?14:16,(I)K[p+1]*2*ec,Ka[p+1]-Ka[p]+((h&1)?2*ec:0));
    int cat=top?14:(p>=2?7:8);
    if(m2!=M+1){ ck(cat,1,0); continue; }
    ck(cat,Kb[1],ta+2*(ta-Ba)+(p>=2?e0+ec:2*e0));
    for(int l=1;l<=p-2;l++) ck(cat,Kb[l+1],Ka[l]+ec);
    if(p>=2) ck(cat,Kb[p],Ka[p-1]+ec/2);
    ck(cat,Kb[p+1],ta+3*ec);
    if(p+1<=M) ck(cat,Kb[p+2],Ka[p+1]+2*ec);
    for(int l=p+2;l<=M;l++) ck(top?14:12,Kb[l+1],Ka[l]);
    ck(cat,Bb,ta+ec+3*e0/4); ck(cat,tb,ta+ec+e0);
    if(top) continue;
    /* composite: run V visits from the post-C0 state to the next non-V visit */
    { long k3[MX+8]; int d3[MX+8]; int m3=m2; for(int i=0;i<=m2;i++){ k3[i]=k2[i]; d3[i]=d2[i]; }
      int c3=0, t3; int guard=0;
      for(;;){ if(!dfa(m3,k3,d3)){ t3=-1; break; } t3=classify(m3,k3,d3,&c3); if(t3!=0) break;
        long k4[MX+8]; int d4[MX+8]; int m4=dovisit(m3,k3,d3,k4,d4); if(m4<0){ t3=-1; break; } m3=m4; for(int i=0;i<=m3;i++){ k3[i]=k4[i]; d3[i]=d4[i]; } if(++guard>100000) break; }
      if(!(t3==1&&c3==p+1)){ chk[15]++; if(getenv("DBG")&&chk[15]<6) printf("next t3=%d c3=%d p=%d m3=%d\n",t3,c3,p,m3); continue; }
      int j3=1; while(j3<=m3&&d3[j3]==0) j3++; if(j3==m3){ chk[15]++; continue; }
      long k5[MX+8]; int d5[MX+8]; int m5=dovisit(m3,k3,d3,k5,d5); if(m5<0) continue;
      I Bc,tc; long x5; kst(m5,k5,d5,E,ph,Kc,&Bc,&tc,&x5);
      int cc=p>=2?9:10;
      if(m5!=M-1){ ck(cc,1,0); continue; }
      if(p>=2){ ck(cc,Kc[p],Ka[p+1]+4*(Ka[p-1]-ta)-8*ec); for(int l=1;l<=p-2;l++) ck(cc,Kc[l+1],ta+4*(Ka[l]-ta)-6*ec);
        ck(cc,Kc[1],ta+8*(ta-Ba)+4*e0-6*ec); }
      else ck(cc,Kc[1],Ka[2]+8*(ta-Ba)-6*ec);
      for(int l=p+2;l<=M;l++) ck(cc,Kc[l-1],Ka[l]);
      ck(cc,Bc,ta+3*e0-6*ec); }
  } }
static int KM,K0M;
static void rec(int i){ if(i>M){ test(); return; }
  for(int b=0;b<2;b++){ Dd[i]=b; for(long g=0;g<=KM;g++){ K[i]=g; rec(i+1); } } }
int main(int argc,char**argv){
  for(int i=0;i<MX;i++){ ZI(pos[i]); ZI(q[i]); }
  for(int i=0;i<MX+8;i++){ ZI(fk[i]); }
  ZI(T1);ZI(T2);ZI(T3);ZI(P);ZI(E_);ZI(Eold);
  if(!strcmp(argv[1],"rnd")){ long C=atol(argv[2]); int MM=atoi(argv[3]); KM=atoi(argv[4]); srand(atoi(argv[5]));
    for(long t=0;t<C;t++){ M=3+rand()%(MM-2); K[0]=1+rand()%KM;
      for(int i=1;i<=M;i++){ Dd[i]=rand()&1; int r=rand()%10; K[i]= r<2?0 : r<3?1 : r<5? 2+rand()%6 : rand()%KM; }
      test(); } }
  else { int MM=atoi(argv[1]); KM=atoi(argv[2]); K0M=atoi(argv[3]);
  for(M=1;M<=MM;M++) for(long k0=1;k0<=K0M;k0++){ K[0]=k0; rec(1); } }
  long tm=0; for(int c=0;c<19;c++){ printf("%-32s checks %10ld mismatches %ld\n",nm[c],chk[c],mis[c]); if(c!=13&&c!=14&&c!=18) tm+=mis[c]; }
  printf("TOTAL mismatches (excluding info rows) %ld\n",tm);
  return 0; }
