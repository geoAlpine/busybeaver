/* agAK_raw.c (agent AK): print raw L (top first, runs as 1^n) at every round start in [FROM,TO].
 * usage: agAK_raw seed FROM TO   (env INIT as agAH_core)   cc -O2 -o _build/agAK_raw agAK_raw.c */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20];
int main(int argc,char**argv){ int seed=atoi(argv[1]); ll FR=atoll(argv[2]), TO=atoll(argv[3]); qinit(seed); init_from_env();
  ll rounds=0; while(rounds<TO){ if(qstep()){ printf("HALT %lld\n",rounds); return 0; }
    if(qev){ rounds++; if(rounds>=FR){ int n=ltok(tv,tc,1<<20); printf("%lld r=%d R=%lld:",rounds,qev-1,sn?S[sn-1]:-1); printL(stdout,tv,tc,n); printf("\n"); } } }
  return 0; }
