/* epoch.c (agent I): the epoch map of candidate 4 on two binary numbers.
   T = sum 2^{s_i} (left list: s_i = sum_{j>=i} v_j + (#elements right of i)), U = sum 2^{t_i} (right list: t_i = sum_{j<=i} d_j + i).
   One cycle: T -= 1, U += 1.  At an epoch start (normal frame, leftmost run 11):
     j = bitlen(T)+1;  U_end = U + T;  digits of U_end: t_0 < t_1 < ...  g_0 = t_0, g_i = t_i - t_{i-1} - 1.
     shifted phase: T = 2^j - 1; for l = 0,1,...: need T >= 2^{g_l} - 1 (else shifted overflow);  T -= 2^{g_l}-1;
        n = g_l odd ? (5 g_l + 1)/2 : 5 g_l / 2;  T = T*2^{n+2} + 2^n - 1;  stop after the first even g_l
        (if all digits are odd: the defect runs off the end -> off-model).
     next epoch start: U = (U_end >> (t_l + 1)) + 1, T as computed.
   usage: epoch E [start: from the state at the start of epoch 2 (hard-coded bits)]  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NB (1<<22)
typedef struct { unsigned char *b; long n; } Num;    /* bits, n = bit length bound */
static Num mk(void){ Num x; x.b=calloc(NB,1); x.n=0; return x; }
static long blen(Num *x){ long i=x->n; while(i>0 && !x->b[i-1]) i--; x->n=i; return i; }
static void add(Num *a, Num *b, Num *r){ long n=(a->n>b->n?a->n:b->n)+1; int c=0; for(long i=0;i<n;i++){ int s=a->b[i]+b->b[i]+c; r->b[i]=s&1; c=s>>1; } r->n=n; blen(r); }
static void inc(Num *a){ long i=0; while(a->b[i]){ a->b[i]=0; i++; } a->b[i]=1; if(i+1>a->n) a->n=i+1; }
static int subsmall(Num *a, long g){ /* a -= 2^g - 1 ; return 0 if negative */
  /* a - 2^g + 1 */ inc(a); long i=g; while(i<a->n && !a->b[i]) i++; if(i>=a->n) return 0; a->b[i]=0; for(long k=g;k<i;k++) a->b[k]=1; blen(a); return 1; }
static int ge(Num *a, long g){ /* a >= 2^g - 1 ? */ blen(a); if(a->n>g) return 1; for(long i=0;i<g;i++) if(!a->b[i]) return 0; return 1; }
int main(int c,char**v){ int E=atoi(v[1]); int verbose=c>2;
  Num T=mk(), U=mk(), Ue=mk();
  /* epoch 2 start (from agI_fast BITS): T bits 2 3 4 8 9 10 11 12 | U bits 2 */
  int tb[]={2,3,4,8,9,10,11,12}; for(int i=0;i<8;i++) T.b[tb[i]]=1; T.n=13; U.b[2]=1; U.n=3;
  long maxd=0; int maxchain=0; long hist[64]={0};
  for(int e=2;e<E;e++){
    long bt=blen(&T), bu=blen(&U); long j=bt+1;
    if(bu>bt){ printf("epoch %d: bitlen(U)=%ld > bitlen(T)=%ld\n",e,bu,bt); }
    add(&U,&T,&Ue);
    /* digits */
    static long tpos[1<<20]; int nt=0; for(long i=0;i<Ue.n;i++) if(Ue.b[i]) tpos[nt++]=i;
    long d=tpos[0]; if(d>maxd) maxd=d; if(d<64) hist[d]++;
    /* shifted phase */
    for(long i=0;i<NB&&i<j+2;i++) T.b[i]= i<j; T.n=j; blen(&T);
    int l; int ok=0; char chain[4096]; int cl=0;
    for(l=0;l<nt;l++){ long g= l==0? tpos[0] : tpos[l]-tpos[l-1]-1;
      if(!ge(&T,g)){ printf("epoch %d: SHIFTED OVERFLOW (T too small at stage %d, g=%ld)\n",e,l,g); return 0; }
      subsmall(&T,g); long n= g%2? (5*g+1)/2 : 5*g/2;
      /* T = T*2^{n+2} + 2^n - 1 */
      long tn=blen(&T); if(tn+n+3>=NB){ printf("too long\n"); return 0; }
      memmove(T.b+n+2,T.b,tn); memset(T.b,0,n+2); for(long i=0;i<n;i++) T.b[i]=1; T.n=tn+n+2;
      if(cl<4000) cl+=sprintf(chain+cl,"%ld ",g);
      if(g%2==0){ ok=1; break; } }
    if(!ok){ printf("epoch %d: ALL DIGITS ODD (defect runs off the end), j=%ld\n",e,j); return 0; }
    if(l+1>maxchain) maxchain=l+1;
    /* U = (Ue >> (t_l+1)) + 1 */
    long sh=tpos[l]+1; memset(U.b,0,U.n+2); for(long i=sh;i<Ue.n;i++) U.b[i-sh]=Ue.b[i]; U.n=Ue.n-sh; if(U.n<0)U.n=0; inc(&U); blen(&U);
    memset(Ue.b,0,Ue.n+2); Ue.n=0;
    if(verbose || e<=12 || e%100==0) printf("overflow %d: j=%ld d=%ld digits(U_end)=%d MT chain k: %s bitlen U=%ld T=%ld\n",e,j,d,nt,chain,blen(&U),blen(&T));
  }
  printf("done %d epochs: max d=%ld, longest MT chain %d; d histogram:",E,maxd,maxchain); for(int i=0;i<12;i++) printf(" %ld",hist[i]); printf("\n");
  return 0; }
