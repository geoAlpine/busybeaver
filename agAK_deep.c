/* agAK_deep.c (agent AK): at every round start, parse L into separators/runs, find the first junction J1 (3, or 20/02 with an
 * empty run), and print (when it changes) the round, r, the number of junctions, J1, and the raw tokens just above J1
 * (the deepest part of the level-1 counter, last W tokens).  usage: agAK_deep ROUNDS seed W   (env INIT; FROM=round to start printing) */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static char cur[1<<14], prv[1<<14];
int main(int argc,char**argv){ ll N=atoll(argv[1]); int seed=atoi(argv[2]); int W=atoi(argv[3]); ll FR=getenv("FROM")?atoll(getenv("FROM")):0;
  qinit(seed); init_from_env(); ll rounds=0;
  while(rounds<N){ if(qstep()){ printf("HALT %lld\n",rounds); return 0; }
    if(!qev) continue; rounds++; if(rounds<FR) continue; int n=ltok(tv,tc,1<<20);
    /* first junction: token index */
    int j=-1, jt=0; int nj=0;
    for(int i=0;i<n;i++){ if(tv[i]==3){ if(j<0){j=i;jt=1;} nj++; }
      else if(i+1<n && ((tv[i]==2&&tv[i+1]==0)||(tv[i]==0&&tv[i+1]==2))){ if(j<0){j=i;jt=(tv[i]==2)?2:3;} nj++; i++; } }
    char*o=cur; o+=sprintf(o,"nj=%d J1=%s ::",nj,jt==1?"3":jt==2?"20":jt==3?"02":"-");
    if(j>=0){ int st=j-W<0?0:j-W; for(int i=st;i<j+3 && i<n;i++){ if(tv[i]==1) o+=sprintf(o," 1^%lld",tc[i]); else o+=sprintf(o," %lld",tv[i]); } }
    if(strcmp(cur,prv)){ printf("%lld r=%d %s\n",rounds,qev-1,cur); strcpy(prv,cur);} }
  return 0; }
