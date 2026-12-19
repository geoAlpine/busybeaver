/* agAH_pure.c (agent AH): pure-run levels.  At every round start (r = 1 and r = 0), the raw sequence L = r_0 s_0 r_1 s_1 ...;
 * junctions = a separator 3, or an empty run between (2,0) or (0,2).  A pure-run level = exactly one run h between two
 * consecutive junctions u (above) and d (below) with no other separator.  Prints (when the list changes) for each pure-run
 * level counted from the BOTTOM junction: h, u, d and c = (h + phi(d) + [u = 02]) mod 3, phi(3)=1, phi(20)=2, phi(02)=0.
 * Also prints the bottom word (everything after the last junction).  usage: agAH_pure ROUNDS seed (env INIT)  */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static ll S_[1<<20], Rn[1<<20]; static int ns;
static void build(int n){ ns=0; Rn[0]=0; for(int i=0;i<n;i++){ if(tv[i]==1) Rn[ns]+=tc[i]; else { S_[ns]=tv[i]; ns++; Rn[ns]=0; } } }
static int jp[1<<16], jq[1<<16], jt[1<<16]; static int nj;
static const char *JN[]={"?","3","20","02"};
static char cur[1<<16], prv[1<<16];
int main(int argc,char**argv){ ll N=atoll(argv[1]); int seed=atoi(argv[2]); qinit(seed);
  init_from_env();
  ll rounds=0; prv[0]=0;
  while(rounds<N){ if(qstep()){ printf("HALT %lld\n",rounds); return 0; }
    if(!qev) continue; rounds++; int n=ltok(tv,tc,1<<20); build(n);
    nj=0; for(int i=0;i<ns;i++){ if(S_[i]==3){ jp[nj]=jq[nj]=i; jt[nj]=1; nj++; }
      else if(i+1<ns && Rn[i+1]==0 && ((S_[i]==2&&S_[i+1]==0)||(S_[i]==0&&S_[i+1]==2))){ jp[nj]=i; jq[nj]=i+1; jt[nj]=(S_[i]==2)?2:3; nj++; i++; } }
    char *o=cur; o+=sprintf(o,"nj=%d",nj);
    for(int t=nj-2;t>=0;t--){ if(jp[t+1]==jq[t]+1){ ll h=Rn[jq[t]+1]; int u=jt[t], d=jt[t+1]; int phi=d==1?1:(d==2?2:0);
        o+=sprintf(o," [L%d h=%lld %s/%s c=%lld]",nj-1-t,h,JN[u],JN[d],(h+phi+(u==3))%3); } }
    o+=sprintf(o," | bottom:"); if(nj>0){ int i=jq[nj-1]; o+=sprintf(o," %s",JN[jt[nj-1]]); for(int k=i+1;k<ns;k++){ if(Rn[k]) o+=sprintf(o," 1^%lld",Rn[k]); o+=sprintf(o," %lld",S_[k]); } if(Rn[ns]) o+=sprintf(o," 1^%lld",Rn[ns]); }
    if(strcmp(cur,prv)){ printf("%lld r=%d %s\n",rounds,qev-1,cur); strcpy(prv,cur); } }
  return 0; }
