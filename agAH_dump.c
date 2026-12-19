/* agAH_dump.c (agent AH): prints the full L (groups compressed as [a X b]) at every non-chain round start and the following
 * NEXT rounds.  usage: agAH_dump ROUNDS seed [NEXT] [FROMROUND]   (env INIT as agAG_rle)   cc -O2 -o _build/agAH_dump agAH_dump.c */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20];
static int ischain(int n){ int i=0; if(n<1||tv[0]!=0) return 0;
  for(;;){ if(i>=n||tv[i]!=0) return 0; i++; if(i<n&&tv[i]==1) i++; if(i>=n) return 0; if(tv[i]==4) return 1; if(tv[i]!=2) return 0; i++;
    if(i>=n||tv[i]!=1) return 0; i++; } }
static void pr(int n){ int i=0; /* compress std groups */
  while(i<n){ if(tv[i]==0){ int j=i+1; ll a=0; if(j<n&&tv[j]==1){a=tc[j];j++;} if(j<n&&(tv[j]==2||tv[j]==4)){ ll X=tv[j]; j++; ll b=0; if(j<n&&tv[j]==1){b=tc[j];j++;}
        if(b>=1 && j<n && tv[j]==0){ printf(" [%lld %lld %lld]",a,X,b); i=j; continue; } } }
    if(tv[i]==1) printf(" 1^%lld",tc[i]); else printf(" %lld",tv[i]); i++; } }
int main(int argc,char**argv){ ll N=atoll(argv[1]); int seed=atoi(argv[2]); int NX=argc>3?atoi(argv[3]):2; ll FR=argc>4?atoll(argv[4]):0;
  qinit(seed); init_from_env();
  ll rounds=0; int after=0;
  while(rounds<N){ if(qstep()){ printf("HALT round %lld\n",rounds); return 0; }
    if(qev){ rounds++; int n=ltok(tv,tc,1<<20); int ch=ischain(n);
      if(rounds>=FR && (!ch || after>0)){ printf("%lld r=%d %s:",rounds,qev-1,ch?"C":"N"); pr(n); printf("\n"); }
      if(!ch) after=NX; else if(after>0) after--; } }
  return 0; }
