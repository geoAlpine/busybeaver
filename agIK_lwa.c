/* agIK_lwa.c (agent IK, 2027-01-02): exhaustive check of Lemma IK-A (AGIK §2) on small cases, plain TM F06.
   Tape: a = c(x-1), then an L-token word tau_1..tau_r at [x,b) (even widths w in {4,6,8,10}, states G0 = 0 1 0 1^(w-3),
   G1 = 0 1^(w-1)), then S_k at [b,hi] (S_k = content of Z_a after k calls from S0 = 0111010101, AGFR), blank beyond.
   A call at x (E onto x).  Prediction: N = n_{r+1}, n_1 = 1, n_{i+1} = P_i * (G0 ? ceil(n_i/2) : floor(n_i/2)), P = 2^((w-4)/2).
   If k + N <= 13: the head first leaves [x,oo) by D onto x-1 with c(x) = 0; every crossing of (b-1,b) is a call (E onto b,
   c(b) = 0) or a token return (A1 at b); widths unchanged, tau_i flipped iff n_i odd; [b,hi'] = S_{k+N}.  Otherwise: report
   what happens (expected: call 13 is not a token return).  usage: ./agIK_lwa RMAX        */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
enum{A,B,C,D,E,F};
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}}, MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}}, NX[6][2]={{B,D},{C,E},{F,A},{A,D},{C,E},{-1,C}};
#define TL 4096
static unsigned char t[TL]; static int hi;
static char Sk[20][64]; static int nS=0;
static long long steps;
/* run from head h in state s until head < lo; returns state, sets *ph; counts edge events at b */
static int run(int *ph,int s,int lo,int b,int *calls,int *rets,int *bad,long long cap){ int h=*ph;
  while(h>=lo){ if(steps++>cap) return -2; int c=t[h]; if(s==F&&c==0) return -1; int ns=NX[s][c], w=WR[s][c], mv=MV[s][c];
    t[h]=w; int nh=h+mv; if(nh>=TL-1) return -3; if(nh>hi) hi=nh;
    if(h==b-1&&nh==b){ if(ns==E&&t[b]==0) (*calls)++; else (*bad)++; }
    if(h==b&&nh==b-1){ if(s==A&&c==1) (*rets)++; else (*bad)++; }
    h=nh; s=ns; }
  *ph=h; return s; }
static void mkS(void){ int b=100; memset(t,0,sizeof t); t[b-1]=1; const char*S0="0111010101"; for(int i=0;i<10;i++) t[b+i]=S0[i]-'0'; hi=b+9;
  for(int k=0;k<=13;k++){ int n=0; for(int y=b;y<=hi;y++) Sk[k][n++]='0'+t[y]; Sk[k][n]=0; nS=k+1; if(k==13) break;
    int h=b,c1=0,r1=0,bd=0; steps=0; int s=run(&h,E,b,b,&c1,&r1,&bd,1000000); if(!(s==D&&h==b-1&&t[b]==0)){ printf("S gen stop at k=%d s=%d\n",k,s); break; } } }
int main(int argc,char**argv){ int RMAX=argc>1?atoi(argv[1]):4; mkS();
  for(int k=0;k<nS;k++) printf("S%d %s\n",k,Sk[k]);
  const int WS[4]={4,6,8,10}; long tot=0, inb=0, okc=0, badc=0, over=0, overtr=0;
  for(int r=0;r<=RMAX;r++){ long nw=1; for(int i=0;i<r;i++) nw*=8;
    for(long code=0;code<nw;code++){ int wv[8],st[8]; long cc=code; for(int i=0;i<r;i++){ wv[i]=WS[cc%4]; cc/=4; st[i]=cc%2; cc/=2; }
      long n=1, nn[9]; for(int i=0;i<r;i++){ nn[i]=n; long P=1L<<((wv[i]-4)/2); n = P*(st[i]==0 ? (n+1)/2 : n/2); } long N=n;
      for(int k=0;k<nS;k++) for(int a=0;a<2;a++){ tot++;
        memset(t,0,sizeof t); int x=50, y=x; t[x-1]=a;
        for(int i=0;i<r;i++){ t[y]=0; for(int j=1;j<wv[i];j++) t[y+j]=1; if(st[i]==0) t[y+2]=0; y+=wv[i]; }
        int b=y; int L=strlen(Sk[k]); for(int j=0;j<L;j++) t[b+j]=Sk[k][j]-'0'; hi=b+L-1;
        int h=x, calls=0, rets=0, bd=0; steps=0; int s=run(&h,E,x,b,&calls,&rets,&bd,100000LL); if(r==0) calls++; /* r = 0: the call at x = b is the start, not a crossing */
        int ok = (s==D&&h==x-1&&t[x]==0&&bd==0&&calls==N&&rets==N);
        if(ok){ y=x; for(int i=0;i<r;i++){ int ns= (nn[i]&1) ? 1-st[i] : st[i]; if(t[y]!=0) ok=0; for(int j=1;j<wv[i];j++){ int e = (ns==0&&j==2)?0:1; if(t[y+j]!=e) ok=0; } y+=wv[i]; }
          if(k+N<=13){ int L2=strlen(Sk[k+N]); for(int j=0;j<L2;j++) if(t[b+j]!=Sk[k+N][j]-'0') ok=0; for(int j=b+L2;j<=hi;j++) if(t[j]) ok=0; } }
        if(k+N<=13){ inb++; if(ok) okc++; else { badc++; if(badc<10) printf("BAD r=%d code=%ld k=%d a=%d N=%ld s=%d h-x=%d calls=%d rets=%d bd=%d\n",r,code,k,a,N,s,h-x,calls,rets,bd); } }
        else { over++; if(bd||s!=D) overtr++; } } } }
  printf("IKA RMAX=%d cases=%ld in-bound(k+N<=13)=%ld ok=%ld bad=%ld ; out-of-bound=%ld of which not clean=%ld\n",RMAX,tot,inb,okc,badc,over,overtr);
  return 0; }
