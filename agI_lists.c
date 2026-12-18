/* lists T0 T1: from the first r=2 sweep start after T0, run the list model (L: pop x, last+=1, push x zeros;
   R: pending m, digits D: (m-1,D) = (0^k, e, rest) -> pending k+1, digits (e-1, rest)) one cycle per r=2 sweep start,
   and compare with the real tape parsed at every r=2 sweep start until T1. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],M[6][2],X[6][2],H[6][2];
#define S (1L<<24)
static unsigned char t[2*S];
static long Lr[1<<20], Rr[1<<20]; static int nL, nR; static long pend;
static long mL[1<<20], mR[1<<20]; static int mnL, mnR; static long mpend; static int mRinf;
static void parse(long p, long lo, long hi){
  nL=0; long a=lo; while(!t[a]) a++; long u=a; while(u<p){ long l=0; while(u<p&&t[u]){l++;u++;} Lr[nL++]=l; while(u<p&&!t[u]) u++; }
  long k=p+1; k+=2; long g=0; while(k<=hi&&!t[k]){g++;k++;} pend=g; nR=0; if(k<=hi){ k++; while(k<=hi){ long l=0; while(k<=hi&&!t[k]){l++;k++;} if(k>hi) break; Rr[nR++]=l; k++; } } }
int main(int c,char**v){ const char*s="1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---";
 for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = s + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
 long long T0=atoll(v[1]),T1=atoll(v[2]);
 long p=S; int st=0; long lo=S,hi=S; int prevst=-1; int started=0; long long ncyc=0;
 for(long long i=0;i<T1;i++){ int x=t[p];
  if(i>=T0 && st==1 && x==0 && prevst!=0 && t[p+1]&&t[p+2]&&!t[p+3]){
    parse(p,lo,hi);
    if(!started){ started=1; mnL=nL; for(int q=0;q<nL;q++) mL[q]=(Lr[q]-1)/2; mL[0]=Lr[0]; /* leftmost raw */
      mpend=pend/5; mnR=nR; for(int q=0;q<nR;q++) mR[q]=(Rr[q]-4)/5; printf("start %lld: nL=%d pend=%ld nR=%d\n",i,nL,mpend,nR); }
    else {
      /* model cycle */
      if(mnL<2){ printf("model overflow at %lld\n",i); return 0; }
      long xx=mL[--mnL]; if(mnL==1) mL[0]+=2; else mL[mnL-1]+=1; for(long q=0;q<xx;q++) mL[mnL++]=0;
      /* R: D=(mpend-1, mR...) */
      static long D[1<<20]; int nd=0; D[nd++]=mpend-1; for(int q=0;q<mnR;q++) D[nd++]=mR[q];
      int kk=0; while(kk<nd && D[kk]==0) kk++;
      if(kk==nd){ mpend=kk+1; mnR=0; } else { D[kk]--; mpend=kk+1; mnR=0; for(int q=kk;q<nd;q++) mR[mnR++]=D[q]; }
      ncyc++;
      /* compare */
      int ok = (nL==mnL) && (pend==5*mpend) && (nR==mnR);
      if(ok) { if(Lr[0]!=mL[0]) ok=0; for(int q=1;q<nL&&ok;q++) if(Lr[q]!=2*mL[q]+1) ok=0; for(int q=0;q<nR&&ok;q++) if(Rr[q]!=5*mR[q]+4) ok=0; }
      if(!ok){ printf("MISMATCH at %lld after %lld cycles (nL %d/%d pend %ld/%ld nR %d/%d)\n",i,ncyc,nL,mnL,pend,5*mpend,nR,mnR); return 1; }
    }
  }
  if(H[st][x]){printf("halt\n");return 0;}
  prevst=st; t[p]=W[st][x]; p+=M[st][x]; st=X[st][x]; if(p<lo)lo=p; if(p>hi){hi=p;}
 }
 printf("list model matches the tape for %lld cycles\n",ncyc); return 0; }
