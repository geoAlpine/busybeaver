/* agFA_inv.c (agent FA, file agFA_inv.c): exhaustive / random test of "Inv(s) and ISO_t(s) => s in the domain, G(s) = Ms(s), Inv(G(s))".
 * Inv = J0 (k0+d1 odd) & J1 (k_i odd <=> odd number of marks L (k_L=1) with |L-i|<=1, 1<=i,L<=m) & NO11 (no adjacent 1 1).
 * ISO_t = for 1<=i<=m-1: max(k_i,k_{i+1}) >= t, except the pair (k_{m-1},k_m) when d_m=1,k_m=0.
 * Ms: one visit on cells (the 15 rules of agEX_rules.rule Part 1, logic of agEX_mc.c).  G: the gap table (as agFA_g.c).
 * usage: agFA_inv ex MMAX KMAX K0MAX T       (exhaustive)
 *        agFA_inv rnd COUNT MMAX KMAX T SEED   (random)
 *        agFA_inv dfa MMAX KMAX K0MAX 0  /  agFA_inv dfarnd COUNT MMAX KMAX 0 SEED : the same with the filter D_FA only (NF, k0>=1, no 1 1, no two
 *        consecutive gaps both <2 except the end pair); checks only "Ms not stuck and G = Ms". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 1<<16
static unsigned char tp[N]; static long lo,hi,h;
static inline int c(long x){ return (x<0||x>=(N))?0:tp[x]; }
static inline void wr(long x,int v){ tp[x]=v; if(x<lo)lo=x; if(x>hi)hi=x; }
static void put(long p,const char*q){ for(int i=0;q[i];i++) wr(p+i,q[i]-'0'); }
static long last1(void){ long x=hi; while(x>=lo&&!tp[x])x--; return x; }
static long sr(void){ long n=0; while(c(h)==0&&c(h+1)==1){ wr(h,1); wr(h+1,0); h+=2; n++; } return n; }
static const char*why; int TR=0;
#define TRC(nm,n) do{ if(TR) printf(" %s%ld",nm,(long)(n)); }while(0)
static int msvisit(void){
  long e1=last1(); long steps=0;
  for(;;){ if(++steps>1000000){why="loop";return 1;}
    if(c(h)==0){
      if(h>e1){
        if(c(h-2)==1&&c(h-1)==0){ put(h-1,"10110"); h=h-1; TRC("RB",0); e1=last1(); continue; }
        if(c(h-4)==0&&c(h-3)==1&&c(h-2)==1&&c(h-1)==1&&h-4>=lo){ put(h-4,"10110110"); h=h-4; TRC("RB0",0); e1=last1(); continue; }
        why="right end"; return 1; }
      if(c(h+1)==1){ long nn=sr(); TRC(c(h)?"SR1":"SR0",nn); continue; }
      if(c(h+1)==0&&c(h+2)==1){ put(h,"111"); h+=3; long nn=sr(); TRC(c(h)?"ZR1":"ZR0",nn); continue; }
      if(c(h+1)==0&&c(h+2)==0&&c(h+3)==1){ put(h,"1110"); h+=4; long nn=sr(); TRC(c(h)?"ZZR1":"ZZR0",nn); continue; }
      if(c(h+1)==0&&c(h+2)==0&&c(h+3)==0&&c(h+4)==1){ why="HALT 00001"; return 1; }
      why="E reads 0"; return 1;
    } else {
      int leftblank=(h-1<lo)||(h-1==lo&&c(lo)==0);
      if(leftblank){ put(h-2,"010"); h-=2; TRC("LEND",0); break; }
      if(h-1==lo&&c(lo)==1){ put(h-4,"01001"); h-=4; TRC("DLEND",0); break; }
      if(c(h-1)==0&&c(h-2)==1&&h-2>=lo){ long n=0; while(c(h-2*n-1)==0&&c(h-2*n-2)==1&&h-2*n-2>=lo) n++;
        long b=h-2*n; wr(b,1); for(long i=0;i<n;i++){ wr(b+2*i+1,1); wr(b+2*i+2,0);} h=b; TRC("SL",n); continue; }
      if(c(h-1)==1&&c(h-2)==0&&h-2>=lo){ long n=0; while(c(h-2*n-1)==1&&c(h-2*n-2)==0&&h-2*n-2>=lo) n++;
        long b=h-2*n; wr(b,1); for(long i=0;i<n;i++){ wr(b+2*i+1,0); wr(b+2*i+2,1);} h=b; TRC("DL",n); continue; }
      if(c(h-1)==1&&c(h-2)==1&&c(h-3)==1&&h-3>=lo){ put(h-3,"1101"); h-=3; TRC("ZL0",0); continue; }
      if(c(h-1)==1&&c(h-2)==1&&c(h-3)==0&&c(h+1)==1&&h-3>=lo){ put(h-3,"11010"); h-=3; TRC("ZG",0); continue; }
      why="E reads 1"; return 1;
    }
  }
  if(h!=lo||c(h)!=0){ why="not E record"; return 1; }
  return 0;
}
#define MX 64
static long k[MX]; static int d[MX], m;
/* G on (k,d,m): returns 0 ok, else error string in why. (Same table as agFA_g.c.) */
static int gvisit(void){
  static long del[MX]; static int rm[MX];
  for(int i=1;i<m;i++) if(k[i]==0&&d[i]==1&&d[i+1]==1){ why="11"; return 1; }
  int j=1; while(j<=m&&d[j]==0) j++;
  int st[MX],sk[MX]; int ns=0,a=1;
  while(a<j){ if(k[a]==0){ if(a+1>m||d[a+1]!=0){why="nf";return 1;} if(a+1<m && k[a+1]==0){why="000";return 1;} if(a+1==m&&k[a+1]==0){why="nftop";return 1;} st[ns]=a;sk[ns]=2;ns++;a+=2;} else {st[ns]=a;sk[ns]=1;ns++;a++;} }
  for(int s=0;s+1<ns;s++) if(sk[s]==1&&k[st[s]]==1&&sk[s+1]==2){why="Z1ZZ";return 1;}
  int R=(j>m);
  if(R && ns>=2 && sk[ns-1]==1&&k[st[ns-1]]==1&&sk[ns-2]==1&&k[st[ns-2]]==1){why="RZ1Z1";return 1;}
  int md=R?1:0;
  for(int i=1;i<=m;i++){ del[i]=0; rm[i]=0; }
  for(int s=ns-1;s>=0;s--){ int b=st[s];
    if(sk[s]==1){ del[b]=md?2:4; d[b]=1; }
    else { if(!md){ del[b]=0; d[b]=1; del[b+1]=2; d[b+1]=0; md=1; } else { rm[b]=rm[b+1]=1; md=0; } } }
  if(!R) d[j]=0;
  long shift=md?3:2;
  long pos[MX]; int bit[MX]; int n=0;
  if(md){ pos[n]=2; bit[n]=0; n++; }
  long p=2*k[0];
  for(int i=1;i<=m;i++){ if(!rm[i]){ pos[n]=p+del[i]+shift; bit[n]=d[i]; n++; } p+=1+2*k[i]; }
  long Eold=p-1, E=Eold+shift;
  if(R){ pos[n]=Eold+3+shift; bit[n]=1; n++; E=Eold+3+shift; }
  for(int t=1;t<n;t++) if(pos[t]<pos[t-1]){ if(pos[t]==pos[t-1]-1&&bit[t]==0&&bit[t-1]==1){ long tq=pos[t]; pos[t]=pos[t-1]; pos[t-1]=tq; bit[t]=1; bit[t-1]=0; } else { why="order"; return 1; } }
  int n2=0; long q[MX]; int qb[MX];
  for(int t=0;t<n;t++){ if(t+1<n&&bit[t]==0&&bit[t+1]==1&&pos[t+1]==pos[t]+1){ t++; continue; } q[n2]=pos[t]; qb[n2]=bit[t]; n2++; }
  while(n2>0&&qb[n2-1]==0&&q[n2-1]>=E){ if(q[n2-1]==E) E--; n2--; }
  m=n2; if(m==0){ if((E+1)&1){why="parity0";return 1;} k[0]=(E+1)/2; }
  else { if(q[0]&1){why="parity";return 1;} k[0]=q[0]/2;
    for(int i=1;i<m;i++){ long g=q[i]-q[i-1]-1; if(g<0||(g&1)){why="parity";return 1;} k[i]=g/2; }
    long g=E-q[m-1]; if(g<0||(g&1)){why="end parity";return 1;} k[m]=g/2; }
  for(int i=1;i<=m;i++) d[i]=qb[i-1];
  return 0;
}
static int T;
static int J0(void){ return m==0 ? (k[0]&1) : ((k[0]+d[1])&1); }
static int RCLEAN(void){ int j=1; while(j<=m&&d[j]==0) j++; if(j<=m) return 1; for(int i=1;i<m;i++) if(k[i]==0) return 0; return 1; }
static int BND(void){ if(m>=1&&k[1]==1) return 0; if(m>=1&&k[m]==1) return 0; return 1; }
static int J1(void){ int cv[MX]={0}; for(int L=1;L<=m;L++) if(k[L]==1) for(int i=L-1;i<=L+1;i++) if(i>=1&&i<=m) cv[i]^=1;
  for(int i=1;i<=m;i++) if(((k[i]&1)!=0)!=(cv[i]!=0)) return 0; return 1; }
static int NO11(void){ for(int i=1;i<m;i++) if(k[i]==0&&d[i]&&d[i+1]) return 0; return 1; }
static int ISO(void){ for(int i=0;i<=m-1;i++){ if(i+1==m&&d[m]==1&&k[m]==0) continue; long mx=k[i]>k[i+1]?k[i]:k[i+1]; if(mx<T) return 0; } return 1; }
static int NF(void){ if(m>0&&d[m]==0&&k[m]==0) return 0; for(int i=1;i<m;i++) if(k[i]==0&&d[i]==0&&d[i+1]==1) return 0; return k[0]>=1; }
static int DFAMODE=0;
static int NO11b(void){ for(int i=1;i<m;i++) if(k[i]==0&&d[i]&&d[i+1]) return 0; return 1; }
static int DFA(void){ if(m>0 && k[0]<1) return 0; if(!NO11b()) return 0; for(int i=1;i<=m-1;i++){ if(i+1==m&&d[m]==1&&k[m]==0) continue; if(k[i]<2&&k[i+1]<2) return 0; } return 1; }
static long tested, fails[8];
static void pr(const char*tag,long*kk,int*dd,int mm){ printf("%s k0=%ld",tag,kk[0]); for(int i=1;i<=mm;i++) printf(" %d:%ld",dd[i],kk[i]); printf("\n"); }
static void test(void){
  if(DFAMODE){ if(!NF()||!DFA()) return; } else if(!NF()||!J0()||!J1()||!NO11()||!ISO()||!BND()||!RCLEAN()) return;
  tested++;
  long k0s[MX]; int d0s[MX]; int m0=m; memcpy(k0s,k,sizeof k); memcpy(d0s,d,sizeof d);
  /* cells */
  static char s[N]; int n=0; for(long t=0;t<k[0];t++){s[n++]='0';s[n++]='1';}
  for(int i=1;i<=m;i++){ s[n++]='0'+d[i]; for(long t=0;t<k[i];t++){s[n++]='0';s[n++]='1';} } s[n]=0;
  memset(tp,0,n+4000); lo=hi=2000; h=2000; put(2000,s); lo=2000;
  int r1=msvisit(); const char*w1=why;
  int r2=gvisit(); const char*w2=why;
  int bad=0;
  if(r1||r2){ fails[0]++; if(fails[0]<10){ printf("STUCK/DOMAIN ms=%s g=%s : ",r1?w1:"ok",r2?w2:"ok"); pr("",k0s,d0s,m0);} bad=1; }
  else { /* compare cells */
    static char b[N]; int q=0; long x=0; (void)x;
    for(long t=0;t<k[0];t++){b[q++]='0';b[q++]='1';} for(int i=1;i<=m;i++){ b[q++]='0'+d[i]; for(long t=0;t<k[i];t++){b[q++]='0';b[q++]='1';} } b[q]=0;
    long e=last1(); int same=(e-lo+1==q); if(same) for(long y=lo;y<=e;y++) if(tp[y]!='0'+0+ (b[y-lo]-'0') ) { if(tp[y]!=b[y-lo]-'0'){same=0;break;} }
    if(!same){ fails[1]++; if(fails[1]<10){ printf("G!=Ms : "); pr("",k0s,d0s,m0);} bad=1; }
    else if(DFAMODE){ int after=DFA(); if(!after){ /* predecessor lemma FA-P: s must have two consecutive gaps (end exempt) both <=3, or a bottom pair with k0<=2 */
        int ok=0; for(int i=1;i<=m0-1;i++){ if(i+1==m0&&d0s[m0]==1&&k0s[m0]==0) continue; if(k0s[i]<=3&&k0s[i+1]<=3) ok=1; }
        if(m0>=2 && k0s[1]==0 && d0s[1]==0 && d0s[2]==0 && k0s[0]<=2) ok=1;
        if(!ok){ fails[6]++; if(fails[6]<10){ printf("FA-P counterexample: "); pr("",k0s,d0s,m0); pr("   ->",k,d,m);} } else fails[7]++; } }
    else if(!DFAMODE) {
      if(!J0()){ fails[2]++; if(fails[2]<10){ printf("J0 broken: "); pr("",k0s,d0s,m0); pr("   ->",k,d,m);} bad=1; }
      if(!J1()){ fails[3]++; if(fails[3]<10){ printf("J1 broken: "); pr("",k0s,d0s,m0); pr("   ->",k,d,m);} bad=1; }
      if(!BND()){ fails[5]++; if(fails[5]<10){ printf("BND broken: "); pr("",k0s,d0s,m0); pr("   ->",k,d,m);} bad=1; }
      if(!NO11()){ fails[4]++; if(fails[4]<10){ printf("NO11 broken: "); pr("",k0s,d0s,m0); pr("   ->",k,d,m);} bad=1; }
    } }
  (void)bad;
  m=m0; memcpy(k,k0s,sizeof k); memcpy(d,d0s,sizeof d);
}
static int MM,KM,K0M;
static void rec(int i){ /* choose d_i,k_i for i=1..m */
  if(i>m){ test(); return; }
  for(int dv=0;dv<2;dv++) for(int kv=0;kv<=KM;kv++){ d[i]=dv; k[i]=kv;
    if(i>1 && k[i-1]==0 && ((d[i-1]==1&&dv==1)||(d[i-1]==0&&dv==1))) continue;
    if(i>1 && i-1>=1){ /* ISO on (k_{i-2},k_{i-1}) can be checked once k_{i-1} known: done in test() */ }
    rec(i+1); }
}
int main(int argc,char**argv){
  if(!strcmp(argv[1],"dfa")){ DFAMODE=1; argv[1]="ex"; }
  if(!strcmp(argv[1],"dfarnd")){ DFAMODE=1; argv[1]="rnd"; }
  if(!strcmp(argv[1],"ex")){ MM=atoi(argv[2]); KM=atoi(argv[3]); K0M=atoi(argv[4]); T=atoi(argv[5]);
    for(int mm=0;mm<=MM;mm++){ m=mm; for(int k0=1;k0<=K0M;k0++){ k[0]=k0; rec(1); } printf("m=%d tested=%ld fails: dom %ld G!=Ms %ld J0 %ld J1 %ld NO11 %ld BND %ld FA-P-fail %ld leave-DFA %ld\n",mm,tested,fails[0],fails[1],fails[2],fails[3],fails[4],fails[5],fails[6],fails[7]); fflush(stdout); } }
  else { long C=atol(argv[2]); MM=atoi(argv[3]); KM=atoi(argv[4]); T=atoi(argv[5]); srand(atoi(argv[6]));
    for(long t=0;t<C;t++){ m=rand()%(MM+1); k[0]=1+rand()%KM;
      for(int i=1;i<=m;i++){ d[i]=rand()&1; int r=rand()%10; k[i]= r<2?0 : r<3?1 : r<5? rand()%8 : rand()%KM; }
      /* repair parity toward J1/J0 */
      int cv[MX]={0}; for(int L=1;L<=m;L++) if(k[L]==1) for(int i=L-1;i<=L+1;i++) if(i>=1&&i<=m) cv[i]^=1;
      for(int i=1;i<=m;i++) if(k[i]!=1 && ((k[i]&1)!=cv[i])) k[i]++;
      if(m>=1 && !((k[0]+d[1])&1)) k[0]++;
      test(); }
    printf("random tested=%ld fails: dom %ld G!=Ms %ld J0 %ld J1 %ld NO11 %ld\n",tested,fails[0],fails[1],fails[2],fails[3],fails[4]); }
}
