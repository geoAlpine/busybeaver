/* agAC_lem.c (agent AC, 2026-12-19): exhaustive check of the case analysis (Lemmas B, C, D, K of AGAC_2026-12-19.md) on the T1 rules
 * of agAB_seg1.c (DeepMind statements re-typed by agent AB). No machine is simulated: every left word over digits 0..6 of length <= NMAX
 * in both modes, every rule, every R option (c in 0..CMAX).   cc -O2 -o _build/agAC_lem agAC_lem.c && ./_build/agAC_lem 9 7 */
/* lem NMAX CMAX: exhaustive check of the case analysis of Lemmas C, D, K on the T1 rules (left digits top first,
   R abstract: every rule that reads R is tried with every option; c in 0..CMAX).
   I(l): no (0,0) at positions (i,i+1), i>=1.   K(l): no (3,0) at positions (i,i+1), i>=1.
   Checks, over all l with digits 0..6, |l| <= NMAX, both modes:
   C: I(l) and step not [CR, top (0,0), C3 c>=1] and not [DL, top (2,0), D1]  =>  I(l');  and DL with I(l) never sees top 0,0,0.
   D: step result is DL with top (2,0) and source satisfies I  =>  source is DL with top (0,0,3,0) | (0,3,0) | (1,3,0), or CR with top (0,0)/(2,0).
   K: K(l) and step not in {CR top (3,0) C3 c>=1; DL top (1,0,2,0) D4; DL top (5,0) D1}  =>  K(l').  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int I(const int*l,int n){ for(int i=1;i+1<n;i++) if(l[i]==0&&l[i+1]==0) return 0; return 1; }
static int Kc(const int*l,int n){ for(int i=1;i+1<n;i++) if(l[i]==3&&l[i+1]==0) return 0; return 1; }
static int top(const int*l,int n,const int*p,int k){ if(n<k) return 0; for(int i=0;i<k;i++) if(l[i]!=p[i]) return 0; return 1; }
static long long fails[4], checked;
static void show(const char*tag,int m,const int*l,int n,const char*rule,int m2,const int*t,int k){ if(fails[0]+fails[1]+fails[2]+fails[3]>20) return; printf("%s: %s [",tag,m?"DL":"CR"); for(int i=0;i<n;i++) printf("%d,",l[i]); printf("] %s -> %s [",rule,m2?"DL":"CR"); for(int i=0;i<k;i++) printf("%d,",t[i]); printf("]\n"); }
static int CM;
static void one(int m,const int*l,int n,const char*rule,int c,int m2,const int*t,int k){
  checked++;
  static const int z00[2]={0,0}, z20[2]={2,0}, z30[2]={3,0}, z1020[4]={1,0,2,0}, z50[2]={5,0}, a[4]={0,0,3,0}, b[3]={0,3,0}, d[3]={1,3,0};
  int excC = (m==0 && top(l,n,z00,2) && !strcmp(rule,"C3") && c>=1) || (m==1 && top(l,n,z20,2) && !strcmp(rule,"D1"));
  if(I(l,n) && !excC && !I(t,k)){ fails[0]++; show("C-fail",m,l,n,rule,m2,t,k); }
  if(I(l,n) && m2==1 && top(t,k,z20,2)){ int ok = (m==1&&(top(l,n,a,4)||top(l,n,b,3)||top(l,n,d,3))) || (m==0&&(top(l,n,z00,2)||top(l,n,z20,2))); if(!ok){ fails[1]++; show("D-fail",m,l,n,rule,m2,t,k);} }
  if(m2==0 && (top(t,k,z00,2)||top(t,k,z20,2)) && !(m==0 && top(l,n,z00,2))){ fails[3]++; show("B-fail",m,l,n,rule,m2,t,k); }
  int excK = !strcmp(rule,"D4e") || (m==0 && top(l,n,z20,2)) || (m==0 && top(l,n,z00,2)) || (m==0 && top(l,n,z30,2) && !strcmp(rule,"C3") && c>=1) || (m==1 && top(l,n,z1020,4) && !strcmp(rule,"D4")) || (m==1 && top(l,n,z50,2) && !strcmp(rule,"D1"));
  if(Kc(l,n) && !excK && !Kc(t,k)){ fails[2]++; show("K-fail",m,l,n,rule,m2,t,k); }
}
static int mk(int c,const int*X,int nx,int*out){ int n=0; for(int k=0;k<c;k++) out[n++]=1; for(int i=0;i<nx;i++) out[n++]=X[i]; if(n) out[0]+=2; return n; }
static long long haltI;
static void steps(int m,const int*l,int n){
  int T[128],X[128],k;
  if(m==0){
    one(m,l,n,"C1/C2",0,1,l,n);
    for(int c=0;c<=CM;c++){ k=mk(c,l,n,T); one(m,l,n,"C3",c,0,T,k); }
    T[0]=0; for(int i=0;i<n;i++) T[i+1]=l[i]; if(n) T[1]++; one(m,l,n,"C4",0,0,T,n+1); return;
  }
  if(n==0){ T[0]=1; one(m,l,n,"D0",0,0,T,1); return; }
  int a=l[0];
  if(a>=2){ T[0]=1; T[1]=a-2; for(int i=1;i<n;i++) T[i+1]=l[i]; one(m,l,n,"D1",0,0,T,n+1); return; }
  if(a==0){
    if(n==1){ one(m,l,n,"D2a",0,1,T,0); return; }
    if(l[1]==0){ if(n==2){ one(m,l,n,"D2b",0,1,T,0); return; } if(l[2]==0){ if(I(l,n)) haltI++; return; }
      T[0]=l[2]-1; for(int i=3;i<n;i++) T[i-2]=l[i]; one(m,l,n,"D2c",0,1,T,n-2); return; }
    T[0]=l[1]-1; for(int i=2;i<n;i++) T[i-1]=l[i]; one(m,l,n,"D2d",0,1,T,n-1); return;
  }
  if(n==1){ one(m,l,n,"D3a",0,1,T,0); return; }
  if(l[1]==0){ int nx=0; X[nx++]=0; for(int i=2;i<n;i++) X[nx++]=l[i]; if(nx>1) X[1]++;
    one(m,l,n,"D4e",0,1,X,nx); /* R empty variant: DL(0::↑L) */
    for(int c=0;c<=CM;c++){ k=mk(c,X,nx,T); one(m,l,n,"D4",c,0,T,k); } return; }
  T[0]=l[1]-1; for(int i=2;i<n;i++) T[i-1]=l[i]; one(m,l,n,"D3b",0,1,T,n-1);
}
int main(int argc,char**argv){ int NM=atoi(argv[1]); CM=atoi(argv[2]); int l[64];
  for(int n=0;n<=NM;n++){ long long tot=1; for(int i=0;i<n;i++) tot*=7;
    for(long long x=0;x<tot;x++){ long long y=x; for(int i=0;i<n;i++){ l[i]=y%7; y/=7; } steps(0,l,n); steps(1,l,n); } }
  printf("successors checked %lld; Lemma C failures %lld, Lemma D failures %lld, Lemma K failures %lld, Lemma B failures %lld; DL halting configurations satisfying I: %lld\n",checked,fails[0],fails[1],fails[2],fails[3],haltI);
}
