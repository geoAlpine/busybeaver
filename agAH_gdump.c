/* agAH_gdump.c (agent AH): group representation of L at round starts (agAH_grp.h); prints rounds where parse fails,
 * and (with SHOW=1) every round start where the groups after the first stopper-type group change.  usage: agAH_gdump ROUNDS seed */
#include "agAH_core.h"
#include "agAH_grp.h"
static ll tv[1<<20], tc[1<<20], tv2[1<<20], tc2[1<<20]; static GW w;
int main(int argc,char**argv){ ll N=atoll(argv[1]); int seed=atoi(argv[2]); int show=getenv("SHOW")!=NULL; qinit(seed); ll rounds=0, bad=0, rt=0;
  while(rounds<N){ if(qstep()){ printf("HALT %lld\n",rounds); return 0; }
    if(qev){ rounds++; int n=ltok(tv,tc,1<<20); int ok=parse_tok(tv,tc,n,&w);
      if(!ok){ bad++; if(bad<20){ printf("PARSEFAIL %lld r=%d:",rounds,qev-1); printL(stdout,tv,tc,n<60?n:60); printf("\n"); } continue; }
      int n2=gw_tok(&w,tv2,tc2); int same=(n2==n); for(int i=0;same&&i<n;i++) if(tv[i]!=tv2[i]||tc[i]!=tc2[i]) same=0; if(!same){ rt++; if(rt<5){ printf("ROUNDTRIP %lld\n",rounds);} }
      if(show){ printf("%lld r=%d m=%d: ",rounds,qev-1,w.m); print_gw(stdout,&w,200); printf("\n"); } } }
  printf("END rounds %lld parse failures %lld roundtrip failures %lld\n",rounds,bad,rt); return 0; }
