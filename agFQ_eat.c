/* agFQ_eat.c (agent FQ, 2027-01-01): the h=010 front gadget ("eat step") of F06 with the region right of it abstract.
   Tape at the bottom call:  ... 1011 | tau = 1011 + k pairs (counter c, MSB first) | z: 0 1 0 | o = z+3: L-word ...
   The cells >= o are an L-word (0 1^odd)* followed by the tail: never stored.  Oracle (sound by the certified token
   rules + the tail hypothesis): an E-event at x (state E, c(x)=0) with x <= o and [x,o) in (0 1^odd)* is a call into
   the L-word [x,oo); it is replaced by its return (D at x-1, c(x)=0) and o := x.  Any other move onto a cell >= o is an
   error (the gadget would read abstract cells).  The run starts at the bottom call (E at z) and stops at the first left
   move from u (start of tau): contract return if D and c(u)=0.
   Checks: res = contract return, and [u,o) = 0 1^{2j} (0 1^odd)* with j >= 2.  Prints a summary per k, and with a
   3rd argument every (k,c).  Usage: agFQ_eat KMIN KMAX [verbose] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WT[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
enum{SA,SB,SC,SD,SE,SF};
static unsigned char tp[4096];
static int blocks(int a,int e){ int y=a; while(y<e){ if(tp[y]!=0) return 0; y++; int q=0; while(y<e&&tp[y]){q++;y++;} if(!(q&1)) return 0; } return 1; }

/* the macro system of AGFQ §3 on bit strings (MSB first): states A(p), Bz(p), C(p,q); returns the number of L-word calls
   and writes the predicted [u,o) at the exit into out. */
static long macro(int k,unsigned long long c,char*out){ char p[200],q[200]; int lp=0,lq=0,st=0; long calls=1; /* BNC + first call: A(c1) */
  for(int j=k-1;j>=0;j--) p[lp++]='0'+((c>>j)&1); p[lp++]='1';
  for(;;){ int allp=1; for(int i=0;i<lp;i++) if(p[i]=='0') allp=0; int allq=1; for(int i=0;i<lq;i++) if(q[i]=='0') allq=0;
    if(st==0){ if(allp){ int n=lp; int L=0; out[L++]='0'; for(int i=0;i<2*n+4;i++) out[L++]='1'; out[L]=0; return calls; }
      int i=lp-1; while(p[i]=='1') p[i--]='0'; p[i]='1'; st=1; calls++; continue; }               /* A(y01^t) -> Bz(y10^t) */
    if(st==1){ if(allp){ int n=lp; int L=0; out[L++]='0'; for(int i=0;i<2*n+2;i++) out[L++]='1'; out[L++]='0'; out[L++]='1'; out[L]=0; return calls; }
      if(p[lp-1]=='0'){ lp--; lq=0; st=2; calls++; continue; }                                       /* Bz(x0) -> C(x,e) */
      lp--; { int i=lp-1; while(p[i]=='1') p[i--]='0'; p[i]='1'; } calls++; continue; }               /* Bz(x1) -> Bz(x+1) */
    if(!allq){ int i=lq-1; while(q[i]=='1') q[i--]='0'; q[i]='1'; calls++; continue; }                /* C(p,q) -> C(p,q+1) */
    if(allp){ int n=lp,mm=lq; int L=0; out[L++]='0'; for(int i=0;i<2*n+2;i++) out[L++]='1'; out[L++]='0'; for(int i=0;i<2*mm+3;i++) out[L++]='1'; out[L]=0; return calls; }
    if(p[lp-1]=='0'){ lp--; for(int i=0;i<=lq;i++) q[i]='0'; lq++; calls++; continue; }               /* C(x0,1^m) -> C(x,0^(m+1)) */
    lp--; { int i=lp-1; while(p[i]=='1') p[i--]='0'; p[i]='1'; } st=1; lq=0; calls++; continue; } }   /* C(x1,1^m) -> Bz(x+1) */
static long nmacbad=0;
int main(int argc,char**argv){ int stdin_mode=!strcmp(argv[1],"-"); int K0=stdin_mode?0:atoi(argv[1]),K=stdin_mode?0:atoi(argv[2]); int vb=argc>3;
  for(int k=K0;k<=K;k++){ long nbad=0,nok=0; long hist[64]={0}; long maxcalls=0; unsigned long long P=1ULL<<k;
    for(unsigned long long c=0;c<P;c++){ if(stdin_mode){ if(scanf("%d %llu",&k,&c)!=2) return 0; vb=1; }
      memset(tp,0,sizeof tp); int u=200; int y=u; tp[u-4]=1; tp[u-3]=0; tp[u-2]=1; tp[u-1]=1;
      tp[y++]=1;tp[y++]=0;tp[y++]=1;tp[y++]=1; for(int j=0;j<k;j++){ int bit=(c>>(k-1-j))&1; tp[y++]=bit; tp[y++]=bit; }
      int z=y; tp[z]=1;tp[z+1]=1;tp[z+2]=1; int o=z+3; int H=o,S=SE; long steps=9,calls=0; /* after BNC at z (9 steps, reads c(z+3)=0) */ int res=0;
      for(;;){
        if(S==SE&&H<=o&&H>u&&tp[H]==0&&blocks(H,o)){ /* call into the L-word [H,oo) */
          if(H<o||1){ o=H; calls++; if(getenv("TRC")){ printf("   call%ld o-u=%d : ",calls,o-u); for(int q=u;q<o;q++) putchar('0'+tp[q]); printf("\n"); } H=H-1; S=SD; continue; } }
        int r=tp[H]; if(S==SF&&r==0){res=-1;break;} int ph=H; tp[H]=WT[S][r]; H+=MV[S][r]; S=NX[S][r]; steps++;
        if(H>=o&&!(H==o&&S==SE)){ res=-2; break; }
        if(ph==u&&H==u-1){ res=(S==SD&&tp[u]==0)?1:-3; break; }
        if(steps>2000000000L){res=-4;break;} }
      int hl=-1; if(res==1&&tp[u]==0){ int r=0; while(u+1+r<o&&tp[u+1+r]) r++; if(r>=4&&!(r&1)&&blocks(u+1+r,o)) hl=r; }
      { char mo[400]; long mc=macro(k,c,mo); int L=strlen(mo); int same=(mc==calls)&&(o-u==L); for(int q=0;q<L&&same;q++) if(tp[u+q]!='0'+0&&0) same=0; for(int q=0;q<L&&same;q++) if(tp[u+q]!=mo[q]-'0') same=0; if(!same){ nmacbad++; if(nmacbad<10) printf("MACRO MISMATCH k=%d c=%llu calls %ld/%ld out %s\n",k,c,calls,mc,mo); } }
      if(res!=1||hl<0) nbad++; else { nok++; hist[hl<63?hl:63]++; } if(calls>maxcalls) maxcalls=calls;
      if(vb||res!=1||hl<0){ printf("k=%d c=%llu res=%d calls=%ld steps=%ld o-z=%d out=",k,c,res,calls,steps,o-z); for(int q=u;q<o;q++) putchar('0'+tp[q]); printf("\n"); } if(stdin_mode){ c=0; P=2; k=0; continue; } }
    printf("K=%d ok=%ld bad=%ld macro-mismatch=%ld maxcalls=%ld head-length hist:",k,nok,nbad,nmacbad,maxcalls); for(int i=0;i<64;i++) if(hist[i]) printf(" %d:%ld",i,hist[i]); printf("\n"); fflush(stdout); }
  return 0; }
