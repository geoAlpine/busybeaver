/* agAK_rand.c (agent AK): random hierarchies, long runs.  Instance = level-1 counter (K groups 0 1^a X 1^b, a in 1..AMAX,
 * b in BLO..BHI, X in {2,4}), J1 attached as in agAH_death, NLEV pure levels with h in HLO..HHI and random junctions, a random
 * bottom phase of the 7.  Only instances whose INNER pure levels all have c in {0,1} are kept (CFILT=0 keeps all).
 * Each is run ROUNDS rounds.  At every r=1 round start the inner pure levels are listed; we record whether an inner c=2 level was
 * ever seen ("c2seen"), and K-a/K-b/K-c.  Tally: halt with c2seen / halt without c2seen / no halt (with/without K-a).
 * Prints the first few halts without c2seen (they would refute "halt needs an inner c=2 level").
 * usage: agAK_rand N K AMAX BLO BHI NLEV HLO HHI ROUNDS rngseed     cc -O2 -o _build/agAK_rand agAK_rand.c */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static ll S_[1<<20], Rn[1<<20]; static int ns;
static void build(int n){ ns=0; Rn[0]=0; for(int i=0;i<n;i++){ if(tv[i]==1) Rn[ns]+=tc[i]; else { S_[ns]=tv[i]; ns++; Rn[ns]=0; } } }
static int jp[1<<16], jq[1<<16], jt[1<<16]; static int nj;
static void junc(void){ nj=0; for(int i=0;i<ns;i++){ if(S_[i]==3){ jp[nj]=jq[nj]=i; jt[nj]=1; nj++; }
      else if(i+1<ns && Rn[i+1]==0 && ((S_[i]==2&&S_[i+1]==0)||(S_[i]==0&&S_[i+1]==2))){ jp[nj]=i; jq[nj]=i+1; jt[nj]=(S_[i]==2)?2:3; nj++; i++; } } }
static int phi(int d){ return d==1?1:(d==2?2:0); }
static int innerc2(void){ for(int t=0;t+2<nj;t++) if(jp[t+1]==jq[t]+1){ ll h=Rn[jq[t]+1]; if((h+phi(jt[t+1])+(jt[t]==3))%3==2) return 1; } return 0; }
static ll urand(ll lo, ll hi){ return lo + (ll)(((unsigned long long)rand()<<31 ^ rand()) % (unsigned long long)(hi-lo+1)); }
int main(int argc,char**argv){ ll N=atoll(argv[1]); int K=atoi(argv[2]); int AMAX=atoi(argv[3]); ll BLO=atoll(argv[4]), BHI=atoll(argv[5]); int NL=atoi(argv[6]);
  ll HLO=atoll(argv[7]), HHI=atoll(argv[8]); ll RD=atoll(argv[9]); srand(atoi(argv[10])); int cf=getenv("CFILT")?atoi(getenv("CFILT")):1;
  static const char *betas[]={"32","202","03","0","","2","02"};
  ll kept=0, hc2=0, hno=0, nh=0, nhKa=0, nhc2=0, deathsC0=0; int shown=0;
  while(kept<N){ static ll v[1<<16], c[1<<16]; int n=0;
    #define PP(d,k) do{ ll _k=(k); if(_k>0){ if((d)==1 && n && v[n-1]==1) c[n-1]+=_k; else { v[n]=(d); c[n]=_k; n++; } } }while(0)
    PP(0,1); for(int i=0;i<K;i++){ if(i) PP(0,1); PP(1,urand(1,AMAX)); PP(rand()%2?4:2,1); PP(1,urand(BLO,BHI)); }
    int j=rand()%3; ll h1=urand(BLO,BHI); if(j==0){ PP(0,1); PP(1,h1); PP(3,1); } else if(j==1){ PP(0,1); PP(1,h1); PP(2,1); PP(0,1); } else { PP(1,h1); PP(0,1); PP(2,1); }
    for(int l=0;l<NL;l++){ PP(1,urand(HLO,HHI)); if(l==NL-1) break; int jj=rand()%3; if(jj==0) PP(3,1); else if(jj==1){ PP(2,1); PP(0,1); } else { PP(0,1); PP(2,1); } }
    int be=rand()%7; for(const char*p=betas[be];*p;p++) PP(*p-'0',1);
    qn=0; QL=0; sn=0; setL(v,c,n); spush(1); QM=1;
    { int m=ltok(tv,tc,1<<20); build(m); junc(); if(cf && innerc2()) continue; }
    kept++; ll ka=Ka,kb=Kb,kc=Kc; int c2=0, halt=0; ll rd=0;
    while(rd<RD){ if(qstep()){ halt=1; break; } if(qev){ rd++; if(qev==2 && !c2){ int m=ltok(tv,tc,1<<20); build(m); junc(); if(innerc2()) c2=1; } } }
    if(halt){ if(c2) hc2++; else { hno++; if(shown<5){ shown++; printf("halt without inner c=2 seen: instance %lld at round %lld (K-a %lld K-b %lld K-c %lld); init:",kept,rd,Ka-ka,Kb-kb,Kc-kc); printL(stdout,v,c,n); printf("\n"); } } }
    else { nh++; if(Ka!=ka) nhKa++; if(c2) nhc2++; } }
  printf("kept %lld (K=%d AMAX=%d b %lld..%lld NLEV=%d h %lld..%lld ROUNDS %lld): halt with c2 seen %lld, halt without %lld, no halt %lld (of which K-a %lld, c2 seen %lld)\n",
    N,K,AMAX,BLO,BHI,NL,HLO,HHI,RD,hc2,hno,nh,nhKa,nhc2); return 0; }
