/* agAH_death.c (agent AH): closure test at the DEATH of a pure-run level.
 * Synthetic L (r = 1, DL start) =  0 G_1 0 G_2 ... 0 G_k  [J1 attach]  1^h2 J2 1^h3 BETA
 *   level-1 counter G_i = 1^a X 1^b (a,b in {A0..A0+2}, X in {2,4} all combinations), the junction J1 in {3, 20, 02} attached as
 *   3: "0 1^h1 3"   20: "0 1^h1 2 0"   02: "... 1^h1 0 2" (h1 is the b of the last group);  J2 in {3, 20, 02};  h2 in 1..H2;
 *   h3 = H3 (large); BETA one of the 7 bottom phases {"3 2","2 0 2","0 3","0","","2","0 2"} (they contain J3).
 * Runs ROUNDS rounds (or to HALT).  Outcome classes: CLEAN (no K-a/K-b/K-c, no halt), KEXC (an exception of AGAC Lemma K but no
 * halt), HALT.  Tabulated by c2 = (h2 + phi(J2) + [J1 = 02]) mod 3.  Also checks that level 2 died (a run of 0 appeared between
 * J1 and J2: detected as the number of pure-run levels dropping) - reported as "died".
 * usage: agAH_death K H2 H3 A0 ROUNDS      cc -O2 -o _build/agAH_death agAH_death.c */
#include "agAH_core.h"
static int dg[1<<16]; static ll dc[1<<16]; static int nd;
static void P(int v, ll c){ if(c<=0) return; if(v==1 && nd && dg[nd-1]==1){ dc[nd-1]+=c; return; } dg[nd]=v; dc[nd]=c; nd++; }
int main(int argc,char**argv){ int K=atoi(argv[1]); int H2=atoi(argv[2]); ll H3=atoll(argv[3]); ll A0=atoll(argv[4]); ll RD=atoll(argv[5]);
  static const char *betas[]={"32","202","03","0","","2","02"}; static const char *JN[]={"3","20","02"};
  ll tab[3][3]={{0}}; ll tabj[3][3][3][3]; memset(tabj,0,sizeof tabj); ll inst=0;
  ll ex1[3][3]; memset(ex1,-1,sizeof ex1);
  for(int xb=0;xb<(1<<K);xb++) for(int av=0;av<3;av++) for(int j1=0;j1<3;j1++) for(int j2=0;j2<3;j2++) for(int h2=1;h2<=H2;h2++) for(int be=0;be<7;be++){
    nd=0; P(0,1);
    for(int i=0;i<K;i++){ if(i>0) P(0,1); ll a=A0+((av+i)%3), b=A0+((av+2*i+1)%3); int X=(xb>>i)&1?4:2; P(1,a); P(X,1); P(1,b); }
    ll h1=A0+av;
    if(j1==0){ P(0,1); P(1,h1); P(3,1); } else if(j1==1){ P(0,1); P(1,h1); P(2,1); P(0,1); } else { P(1,h1); P(0,1); P(2,1); }
    P(1,h2); if(j2==0) P(3,1); else if(j2==1){ P(2,1); P(0,1); } else { P(0,1); P(2,1); }
    P(1,H3); for(const char*p=betas[be];*p;p++) P(*p-'0',1);
    qn=0; QL=0; sn=0; for(int i=nd-1;i>=0;i--) qpush(dg[i],dc[i]); spush(1); QM=1; Ka=Kb=Kc=0;
    int c2=(int)((h2+(j2==0?1:(j2==1?2:0))+(j1==2))%3);
    ll rd=0; int halt=0;
    while(rd<RD){ if(qstep()){ halt=1; break; } if(qev) rd++; }
    int oc= halt?2:((Ka||Kb||Kc)?1:0); tab[c2][oc]++; tabj[j1][j2][c2][oc]++; inst++;
    if(ex1[c2][oc]<0 && oc!=(c2==1?0:(c2==0?1:2))){ ex1[c2][oc]=inst; printf("example %s c2=%d: K=%d X=%d av=%d J1=%s J2=%s h2=%d beta='%s' (K-a %lld K-b %lld K-c %lld, halt %d at round %lld)\n",oc==2?"HALT":(oc==1?"KEXC":"CLEAN"),c2,K,xb,av,JN[j1],JN[j2],h2,betas[be],Ka,Kb,Kc,halt,rd); }
  }
  printf("instances %lld (K=%d H2=%d H3=%lld A0=%lld ROUNDS=%lld)\n",inst,K,H2,H3,A0,RD);
  for(int c=0;c<3;c++) printf("c2=%d: CLEAN %lld  KEXC %lld  HALT %lld\n",c,tab[c][0],tab[c][1],tab[c][2]);
  return 0; }
