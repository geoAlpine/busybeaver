/* agDR (agent DR, 2026-12-31), F06 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC. Build: gcc -O2. */
/* agent DR: check the observed wave law on the run from blank.
 * For every END (E0 at e, c(e+1)=c(e+2)=1) with even first run k:
 *  W1: k in {2,4,6,8}
 *  W2: if k=2: either RIGHT-END form (hi-e==10 and c(e+1..hi)=1101010101) or the previous even-k END was at the same e with k' in {4,6,8},
 *      and c(e+3)=0, c(e+4..e+3+a)=1^a, c(e+4+a)=0, c(e+5+a)=1 with a=k'-3.
 *  W3: if k in {4,6,8} and the previous even-k END was a k=2 pair-close at e0 (not right end): e = e0-4 if k=6, e0-6 if k=4 or 8.
 *      (Otherwise it is counted as a 'wave start'.)  Also for k in {4,6,8}: c(e+k+1)=0 and c(e+k+2)=1.
 * Prints the counts and the first violations. Usage: wave STEPS */
#include <stdio.h>
#include <stdlib.h>
static const int W_[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
static unsigned char tp[T];
int main(int argc,char**argv){
  long steps=atol(argv[1]);
  long h=T/2,lo=h,hi=h,t; int s=0;
  long pe=-1; int pk=0, pright=0; long n[10]={0}, nre=0, npair=0, nstart=0, v1=0,v2=0,v3=0,v4=0; int shown=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0&&tp[h+1]&&tp[h+2]){
      long k=0; while(tp[h+1+k]) k++;
      if(!(k&1) && hi-h<=10){ printf("RIGHTEND t=%ld k=%ld hi-e=%ld\n",t,k,hi-h); if(k==2) nre++; }
      else if(!(k&1)){
        n[k<9?k:9]++;
        if(k>8){ v1++; if(shown++<20) printf("W1 t=%ld k=%ld\n",t,k); }
        if(k==2){
          int re = (hi-h==10); const char *tw="1101010101"; for(int i=0;i<10&&re;i++) if(tp[h+1+i]!=tw[i]-'0') re=0;
          if(re){ nre++; pright=1; }
          else {
            int ok = (pe==h && pk>=4 && pk<=8 && !pright);
            if(ok){ int a=pk-3; if(tp[h+3]) ok=0; for(int i=0;i<a&&ok;i++) if(!tp[h+4+i]) ok=0; if(ok&&(tp[h+4+a]||!tp[h+5+a])) ok=0; }
            if(!ok){ v2++; if(shown++<20) printf("W2 t=%ld e=%ld hi-e=%ld prev e=%ld k'=%d\n",t,h-T/2,hi-h,pe-T/2,pk); }
            else npair++;
            pright=0;
          }
        } else {
          if(tp[h+k+2]!=1){ v4++; if(shown++<20) printf("W4 t=%ld e=%ld k=%ld\n",t,h-T/2,k); }
          if(pk==2 && !pright && pe>=0){
            long want = pe - (k==6?4:6);
            if(h!=want){ nstart++; printf("shift t=%ld e=%ld prev=%ld shift=%ld k=%ld hi-e=%ld\n",t,h-T/2,pe-T/2,pe-h,k,hi-h); }
          } else { nstart++; printf("start t=%ld e=%ld k=%ld hi-e=%ld\n",t,h-T/2,k,hi-h); }
          pright=0;
        }
        pe=h; pk=(int)k;
      }
    }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    tp[h]=W_[s][r]; h+=MV[s][r]; s=NX[s][r];
    if(h<lo)lo=h; if(h>hi)hi=h;
    if(h<4||h>T-4){printf("overflow\n");return 1;}
  }
  printf("steps=%ld even-k ENDs: k2 %ld k4 %ld k6 %ld k8 %ld; right-end k2 %ld, k2 pair-closes %ld, non-continuation k>=4 %ld; viol W1 %ld W2 %ld W4 %ld\n",
    steps,n[2],n[4],n[6],n[8],nre,npair,nstart,v1,v2,v4);
  return 0;
}
