/* fa_acc.c (agent FA): G accelerated.  Between "events" every visit is a plain V visit, during which
 *   c -> c-1,  kappa_i = k_i - 2*floor((c+2^i)/2^(i+1))  constant (i>=1),  k0 += 1 (c odd) or 3 (c even).
 * So the state at any later counter value x is  k_i = kappa_i + 2 F_i(x),  bits = binary(x).
 * Candidate event counter values (the visit FROM x may be non-plain): x=0 (R); for 1<=i<=m-1 with kappa_i<=-1 odd:
 * x=2^i(-kappa_i) (annihilation, k_i=1 at a bounce at i+1); with kappa_i<=0 even: x=2^i(1-kappa_i) (a '1 0' forms)
 * and x=-kappa_i 2^i (the pair is passed: C0); x=2^(m-1) if the top defect is a 1 on the last cell (top retreat).
 * At the largest candidate x* <= c we jump, then do one exact G visit (gvisit of agFA_inv.c).
 * usage: fa_acc MAXVISITS MODE   MODE 0: summary per power of 2; 1: check (step plain visits one by one and compare);
 *        2: print every event state */
#define main inv_main
#include "agFA_inv.c"
#undef main
static long F(long c,int i){ return (c+(1L<<i))>>(i+1); }
int main(int argc,char**argv){
  long V=atol(argv[1]); int mode=atoi(argv[2]);
  m=0; k[0]=2; long v=1;   /* state = E record #v */
  long nev=0, nviol=0, lastviol=0; long mincoll=1L<<62, mincollv=0; long minDelta=1L<<62, minDv=0; int minDi=0;
  long nextp=2;
  while(v<V){
    for(int i=0;i<=m;i++) if(k[i]>(1L<<61)){ printf("OVERFLOW GUARD gap at v=%ld\n",v); return 1; }
    if(v>(1L<<61)){ printf("v limit\n"); return 0; }
    if(m>58){ printf("m too large %d\n",m); return 1; }
    long c=0; for(int i=m;i>=1;i--) c=2*c+d[i];
    long ka[MX]; for(int i=1;i<=m;i++) ka[i]=k[i]-2*F(c,i);
    long xs=0;
    for(int i=1;i<=m-1;i++){ long kp=ka[i]; if(kp>0) continue;
      __int128 P2=(__int128)1<<i;
      if(kp&1){ __int128 x=P2*(-(__int128)kp); if(x<=c&&x>xs) xs=(long)x; }
      else { __int128 x1=P2*(1-(__int128)kp), x2=P2*(-(__int128)kp); if(x1<=c&&x1>xs) xs=(long)x1; if(x2<=c&&x2>xs) xs=(long)x2; } }
    if(m>=1 && d[m]==1 && k[m]==0){ long x=1L<<(m-1); if(x<=c&&x>xs) xs=x; }
    long t=c-xs;
    if(t>0){
      if(mode==1){ /* step one by one; every visit must be plain */
        long k0s=k[0];
        for(long s=0;s<t;s++){ int m0=m; long cc=0; for(int i=m;i>=1;i--) cc=2*cc+d[i];
          if(gvisit()){ printf("ERR plain step %s at visit %ld\n",why,v+s); return 1; }
          long c2=0; for(int i=m;i>=1;i--) c2=2*c2+d[i];
          if(m!=m0||c2!=cc-1){ printf("NONPLAIN visit %ld (m %d->%d c %ld->%ld)\n",v+s,m0,m,cc,c2); return 1; } }
        for(int i=1;i<=m;i++) if(k[i]!=ka[i]+2*F(xs,i)){ printf("JUMP MISMATCH gap %d at visit %ld\n",i,v+t); return 1; }
        long odd = ((c+1)>>1) - ((xs+1)>>1);
        if(k[0]!=k0s+3*t-2*odd){ printf("JUMP MISMATCH k0 at visit %ld\n",v+t); return 1; }
      } else {
        long odd = ((c+1)>>1) - ((xs+1)>>1);
        if(k[0] > (1L<<61) || t > (1L<<59)){ printf("OVERFLOW GUARD at v=%ld\n",v); return 1; }
        k[0]+=3*t-2*odd; for(int i=1;i<=m;i++){ k[i]=ka[i]+2*F(xs,i); d[i]=(xs>>(i-1))&1; }
      }
      v+=t;
    }
    /* state at x*: worst state of the stretch.  D_FA check and slack. */
    { int ok=(m==0||k[0]>=1); for(int i=1;i<=m-1;i++){ if(i+1==m&&d[m]==1&&k[m]==0) continue; if(k[i]<2&&k[i+1]<2) ok=0; }
      if(!ok){ nviol++; lastviol=v; }
      /* collision slack: for every gap i with k_i<=1 (a '1 0', a pair, or a gap 1), the neighbouring gaps */
      if(v>65536) for(int i=1;i<=m;i++) if(k[i]<=1){ if(i==m && d[m]==1 && k[m]==0) continue;
        if(i>=2 && k[i-1]<mincoll){ mincoll=k[i-1]; mincollv=v; } if(i+1<=m && !(i+1==m&&d[m]==1&&k[m]==0) && k[i+1]<mincoll){ mincoll=k[i+1]; mincollv=v; } }
      /* Delta_i = kappa_{i-1} - 2 kappa_i for the gaps that close in this epoch (kappa_i<=0) */
      long cc=0; for(int i=m;i>=1;i--) cc=2*cc+d[i];
      if(v>65536) for(int i=2;i<=m-1;i++){ long a1=k[i-1]-2*F(cc,i-1), b1=k[i]-2*F(cc,i); if(b1<=0 || a1<=0){ long D=a1-2*b1; if(D<0)D=-D; if(D<minDelta){minDelta=D;minDv=v;minDi=i;} } }
    }
    if(mode==2){ printf("EV %ld | %ld",v,k[0]); for(int i=1;i<=m;i++) printf(" %d:%ld",d[i],k[i]); printf("\n"); }
    if(gvisit()){ printf("ERR %s at visit %ld\n",why,v); return 1; }
    v++; nev++;
    if(v>=nextp||v>=V){ printf("v=%ld events=%ld m=%d DFA-violations=%ld (last %ld) | after 2^16: min neighbour gap of a gap<=1 = %ld (v %ld); min |Delta| of closing pairs = %ld (v %ld, i=%d)\n",v,nev,m,nviol,lastviol,mincoll,mincollv,minDelta,minDv,minDi); fflush(stdout); while(nextp<=v) nextp*=2; }
  }
  return 0;
}
