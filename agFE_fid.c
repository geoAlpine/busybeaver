/* agFE_fid.c (agent FE, 2026-12-31): exhaustive check, for small parameters, of the counting identities used by AGFD §1.3-§1.5
 * and AGFA FA-6.  F_i(x) = #{1 <= n <= x : v2(n) = i} is computed by COUNTING (not by the closed form), and compared with:
 *  (Fc)  F_i(x) = floor((x + 2^i) / 2^(i+1))                                   (the definition used in AGFA)
 *  (C0b) x' = 2(x - 2^p - 1) equals the value of the C0 bit string 0,1^(p-1),1,0,1^(j-p-2),0,(bits of x above j)
 *  (C0F) F_{l+1}(x') = F_l(x) - 2^(p-1-l)[l<=p-1] - [l=p] - [l=j-1]  for 0 <= l <= L
 *  (Ab)  x' = (q+1)2^(j-2) - 1 equals the value of the A bit string 1^(j-2),(bits of x above j)
 *  (AF)  F_l(x') = F_{l+2}(x) (l >= j-1);  F_l(x') = (q+1)2^(j-3-l) (1 <= l <= j-3);  F_{j-2}(x') = F_j(x) = ceil(q/2) (j>=3)
 *  (F5)  x = 2^i(2q+1): F_i = q+1, F_{i-1} = 2q+1, F_{i+1} = ceil(q/2)
 * usage: agFE_fid XMAXBITS */
#include <stdio.h>
#include <stdlib.h>
typedef long long L;
static int v2(L n){ int v=0; while(!(n&1)){ n>>=1; v++; } return v; }
#define LMAX 24
static L cnt[LMAX+2];
static void Fall(L x, L*out){ for(int i=0;i<=LMAX;i++) out[i]=0; for(L n=1;n<=x;n++){ int v=v2(n); if(v<=LMAX) out[v]++; } }
int main(int argc,char**argv){
  int XB=atoi(argv[1]); L XM=1LL<<XB; long bad=0, nC0=0, nA=0, nFc=0;
  L Fx[LMAX+1], Fy[LMAX+1];
  /* (Fc) */
  for(L x=0;x<XM;x++){ Fall(x,Fx); for(int i=0;i<=XB+1&&i<=LMAX;i++){ nFc++; if(Fx[i]!=((x+(1LL<<i))>>(i+1))){ bad++; printf("Fc x=%lld i=%d\n",x,i);} } }
  for(L x=1;x<XM;x++){ int j=v2(x)+1; Fall(x,Fx);
    /* C0: pair (p,p+1) below j needs j >= p+2 */
    for(int p=1;p+2<=j;p++){ L xp=2*(x-(1LL<<p)-1); if(xp<0){bad++;continue;}
      /* bit string value: new index i has weight 2^(i-1) */
      L val=0; int i=1; i++;                         /* index 1: 0 */
      for(int t=0;t<p-1;t++,i++) val+=1LL<<(i-1);     /* 1^(p-1) */
      val+=1LL<<(i-1); i++;                           /* lower pair element -> 1 */
      i++;                                            /* upper pair element -> 0 */
      for(int t=0;t<j-p-2;t++,i++) val+=1LL<<(i-1);   /* 1^(j-p-2) */
      i++;                                            /* d_j -> 0 */
      val += (x>>j)<<(i-1);                           /* old bits above j, shifted by one index */
      nC0++; if(val!=xp){ bad++; printf("C0b x=%lld p=%d\n",x,p); }
      Fall(xp,Fy);
      for(int l=0;l+1<=LMAX&&l<=XB+1;l++){ L pred=Fx[l]-((l<=p-1)?(1LL<<(p-1-l)):0)-(l==p)-(l==j-1); if(Fy[l+1]!=pred){ bad++; printf("C0F x=%lld p=%d l=%d\n",x,p,l);} }
    }
    /* A at gap j-1: j >= 2, x = 2^(j-1)(2q+1) */
    if(j>=2){ L q=(x>>(j-1))>>1; L xp=(q+1)*(1LL<<(j-2))-1; L val=((1LL<<(j-2))-1) + ((x>>j)<<(j-2)); nA++;
      if(val!=xp){ bad++; printf("Ab x=%lld\n",x); }
      Fall(xp,Fy);
      for(int l=1;l+2<=LMAX&&l<=XB+1;l++){
        if(l>=j-1 && Fy[l]!=Fx[l+2]){ bad++; printf("AF1 x=%lld l=%d\n",x,l); }
        if(l<=j-3 && Fy[l]!=(q+1)*(1LL<<(j-3-l))){ bad++; printf("AF2 x=%lld l=%d\n",x,l); } }
      if(j>=3 && (Fy[j-2]!=Fx[j] || Fx[j]!=(q+1)/2)){ bad++; printf("AF3 x=%lld\n",x); }
      int i=j-1; if(i>=1){ if(Fx[i]!=q+1||Fx[i-1]!=2*q+1||Fx[i+1]!=(q+1)/2){ bad++; printf("F5 x=%lld\n",x);} } }
  }
  printf("FID x < 2^%d: Fc %ld checks, C0 %ld cases, A %ld cases, failures %ld\n",XB,nFc,nC0,nA,bad);
  return bad?1:0;
}
