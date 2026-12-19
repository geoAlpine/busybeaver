/* agAH_lev.c (agent AH): unified level parse of L at round starts.
 * L top first = r_0 s_0 r_1 s_1 ... s_{n-1} r_n   (s = digits != 1, r = runs of 1s, possibly empty).
 * Junctions: s_i = 3, or an empty run r_i between (s_{i-1},s_i) in {(2,0),(0,2)}.  Levels = pieces between junctions.
 * Prints, whenever the part below the first junction changes, the round, r, and the level list:
 *   level contents as runs/separators, junctions as |3| |20| |02|.  The first level (the level-1 counter) is summarised.
 * usage: agAH_lev ROUNDS seed [ALL]     cc -O2 -o _build/agAH_lev agAH_lev.c */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static char cur[1<<17], prv[1<<17];
static ll S_[1<<20], Rn[1<<20]; static int ns;
static void build(int n){ ns=0; Rn[0]=0; for(int i=0;i<n;i++){ if(tv[i]==1) Rn[ns]+=tc[i]; else { S_[ns]=tv[i]; ns++; Rn[ns]=0; } } }
static int isj(int i){ /* junction at separator index i? returns 1 for "3" at i, 2 for (s_{i-1},s_i)=(2,0) empty r_i, 3 for (0,2) */
  if(S_[i]==3) return 1; if(i>0 && Rn[i]==0 && S_[i-1]==2 && S_[i]==0) return 2; if(i>0&&Rn[i]==0&&S_[i-1]==0&&S_[i]==2) return 3; return 0; }
int main(int argc,char**argv){ ll N=atoll(argv[1]); int seed=atoi(argv[2]); int all=argc>3; qinit(seed); ll rounds=0; prv[0]=0;
  init_from_env();
  while(rounds<N){ if(qstep()){ printf("HALT %lld\n",rounds); return 0; }
    if(qev){ rounds++; int n=ltok(tv,tc,1<<20); build(n);
      /* find first junction */
      char *o=cur; int i0=-1; for(int i=0;i<ns;i++){ if(isj(i)){ i0=i; break; } }
      if(i0<0){ o+=sprintf(o," (no junction)"); }
      else { /* from separator i0 (for a 2-separator junction, from i0-1) */
        int i=i0; if(isj(i0)>=2) i=i0-1;
        while(i<ns){ int j2 = (i+1<ns)? isj(i+1):0;
          if(S_[i]==3){ o+=sprintf(o," |3|"); }
          else if(j2==2||j2==3){ o+=sprintf(o, j2==2?" |20|":" |02|"); i++; }
          else o+=sprintf(o," %lld",S_[i]);
          if(Rn[i+1]) o+=sprintf(o," %lld",Rn[i+1]); else if(i+1<ns && !(i+2<ns && isj(i+2)>=2) ) o+=sprintf(o," .");
          i++; if(o-cur>100000) break; } }
      *o=0;
      if(all || strcmp(cur,prv)){ /* level-1 summary: number of separators before i0, last run before */
        printf("%lld %d k=%d h1=%lld:%s\n",rounds,qev-1,i0,i0>=0?Rn[i0]:-1,cur); strcpy(prv,cur);} } }
  return 0; }
