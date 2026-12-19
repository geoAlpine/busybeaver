/* agAH_sig.c (agent AH): at every round start, writes the separator word of L (top first): each non-1 digit, with the runs of 1s
 * between them shown as '+' (>=1) or '.' (empty); maximal blocks of standard units "0+2+"/"0+4+" are collapsed to 'G'.
 * Prints the word (with round, r) whenever it changes.  usage: agAH_sig ROUNDS seed     cc -O2 -o _build/agAH_sig agAH_sig.c */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static char cur[1<<16], prv[1<<16];
static void sig(int n, char *o){ /* build sequence sigma_0 r_1 sigma_1 ... */
  static char raw[1<<17]; int m=0; int i=0;
  /* raw: digits as chars, '+' for nonempty run, '.' for empty run between two digits */
  int lastdig=0;
  for(i=0;i<n;i++){ if(tv[i]==1){ raw[m++]='+'; lastdig=0; } else { if(lastdig) raw[m++]='.'; raw[m++]='0'+tv[i]; lastdig=1; } if(m>(1<<17)-8) break; }
  raw[m]=0;
  /* collapse units "0+2+" "0+4+" (followed by 0 or end) */
  int p=0,q=0; while(p<m){ if(raw[p]=='0'&&raw[p+1]=='+'&&(raw[p+2]=='2'||raw[p+2]=='4')&&raw[p+3]=='+'&&raw[p+4]=='0'){ if(q==0||o[q-1]!='G') o[q++]='G'; p+=4; continue; } o[q++]=raw[p++]; }
  o[q]=0; }
int main(int argc,char**argv){ ll N=atoll(argv[1]); int seed=atoi(argv[2]); qinit(seed); ll rounds=0; prv[0]=0;
  while(rounds<N){ if(qstep()){ printf("HALT %lld\n",rounds); return 0; }
    if(qev){ rounds++; int n=ltok(tv,tc,1<<20); sig(n,cur); if(strcmp(cur,prv)){ printf("%lld %d %s\n",rounds,qev-1,cur); strcpy(prv,cur);} } }
  return 0; }
