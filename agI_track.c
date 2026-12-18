/* track T0 T1: at sweep starts, print j (trail length after leftmost 11), number of L runs, list of R gaps (with residues), defect index */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],M[6][2],X[6][2],H[6][2];
#define S (1L<<23)
static unsigned char t[2*S];
int main(int c,char**v){ const char*s="1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---";
 for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = s + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
 long long T0=atoll(v[1]),T1=atoll(v[2]); int onlydef=c>3;
 long p=S; int st=0; long lo=S,hi=S; int prevst=-1;
 for(long long i=0;i<T1;i++){ int x=t[p];
  if(i>=T0 && st==1 && x==0 && prevst!=0){
    long a=lo; while(!t[a])a++;
    long q=a+2; int j=0; while(q+1<p && t[q]==0 && t[q+1]==1 && !(q+2<p && t[q+2]==1)){ q+=2; j++; }
    int nruns=0; for(long k=a;k<p;k++) if(t[k]&&!t[k-1]) nruns++;
    /* R side: skip swept run */
    long k=p+1; while(k<=hi&&t[k])k++;
    char buf[4000]; int bl=0; int ndef=0, di=-1, gi=0; long dval=-1;
    while(k<=hi){ long l=0; while(k<=hi&&!t[k]){l++;k++;} if(k>hi) break; long o=0; while(k<=hi&&t[k]){o++;k++;}
      if(gi>0 && l%5!=4){ndef++; if(di<0){di=gi;dval=l;}}
      if(bl<3900) bl+=sprintf(buf+bl," %ld%s",l,o>1?"*":""); gi++; }
    if(!onlydef || ndef) printf("%lld j=%d runsL=%d ndef=%d defidx=%d defgap=%ld ngaps=%d R:%s\n",i,j,nruns,ndef,di,dval,gi, bl>150?"..":buf);
  }
  if(H[st][x]){printf("halt\n");return 0;}
  prevst=st; t[p]=W[st][x]; p+=M[st][x]; st=X[st][x]; if(p<lo)lo=p; if(p>hi){hi=p;}
 }
 return 0; }
