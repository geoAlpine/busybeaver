/* agCK_rrep SPEC TSTART NTR STEPS PROB MMIN MMAX KEEPD SEED : repeated left-replacement test.  From the configuration at TSTART,
 * run STEPS steps; at every step where the head moves left (after a right move), with probability PROB replace the left part beyond
 * (partial suffix + KEEPD digits) by m random digits x11 (m uniform in [MMIN,MMAX]).  Count halts over NTR trials. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int W[6][2],M[6][2],N[6][2],H[6][2];
static int digitok(unsigned char*a,long n){
 if(n%3==0){for(long i=0;i<n;i+=3)if(!(a[i+1]&&a[i+2]))return 0; return 1;}
 if(n%3==2){ if(!(a[0]&&a[1]))return 0; for(long i=2;i<n;i+=3)if(!(a[i+1]&&a[i+2]))return 0; return 1;}
 return 0;}
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]);int ntr=atoi(v[3]);long long ms=atoll(v[4]);double pr=atof(v[5]);int mmin=atoi(v[6]),mmax=atoi(v[7]),keep=atoi(v[8]);srand(atoi(v[9]));
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;N[f][b]=t[2]-'A';}
 long S=1L<<24; unsigned char*t0=calloc(2*S,1),*tp=calloc(2*S,1); long p0=S; int st0=0;
 for(long long i=0;i<T0;i++){int b=t0[p0];t0[p0]=W[st0][b];p0+=M[st0][b];st0=N[st0][b];}
 int halts=0,nrep=0,nfail=0; static unsigned char snapc[1<<16]; long snp=0,snlo=0,snhi=0; int snst=0; long long snt=0;
 for(int tr=0;tr<ntr;tr++){memcpy(tp,t0,2*S); long p=p0; int st=st0; int lastmv=1; long lo=S-50000;
  for(long long i=0;i<ms;i++){int b=tp[p]; if(H[st][b]){halts++; printf("HALT trial %d step %lld reps %d; last replacement at step %lld gave: %c ",tr,i,nrep,snt,'A'+snst); for(long u=snlo;u<=snhi;u++){if(u==snp)putchar('[');putchar('0'+snapc[u-snlo]);if(u==snp)putchar(']');} printf("\n halting config: "); {long a=p-60,bb=p+60; for(long u=a;u<=bb;u++){if(u==p)putchar('[');putchar('0'+tp[u]);if(u==p)putchar(']');}} printf("\n"); break;}
   int mv=M[st][b]; tp[p]=W[st][b]; p+=mv; st=N[st][b];
   if(mv<0&&lastmv>0&&(double)rand()/RAND_MAX<pr){
     long a=lo; while(a<p&&!tp[a])a++; long L=p-a; int sfx=-1;
     for(int sx=0;sx<=3&&sx<=L;sx++){long n=L-sx; if(n==0||digitok(tp+a,n)){sfx=sx;break;}}
     if(sfx<0){nfail++;} else { long n=L-sfx; long kc=3L*keep; if(kc>n) kc=n-(n%3); long cut=p-sfx-kc; for(long u=a;u<cut;u++)tp[u]=0;
       int m=mmin+rand()%(mmax-mmin+1); long w=cut; for(int k=0;k<m;k++){tp[--w]=1;tp[--w]=1;tp[--w]=rand()&1;} nrep++; { long a2=w; while(a2<p&&!tp[a2])a2++; long b2=p; long e=p; for(long u=p;u<p+30000&&u<2*S;u++) if(tp[u]) e=u; b2=e; if(b2-a2<(1<<16)-2){snlo=a2;snhi=b2;snp=p;snst=st;snt=i;memcpy(snapc,tp+a2,b2-a2+1);} } } }
   lastmv=mv; if(p<lo+100||p>2*S-100)break; }
 }
 printf("trials %d halts %d replacements %d parsefail %d\n",ntr,halts,nrep,nfail);}
