/* agCI_rnd.c (agent CI, 2026-12-20): random-content closure test.  ./_build/agCI_rnd SPEC RECSTATE SUFFIX NTRIALS MAXLEN NREC MAXSTEPS SEED
 *   Each trial: a random digit string (x11 groups, length 1..MAXLEN), then SUFFIX, head on blank in RECSTATE.  Runs until NREC right-end
 *   records in RECSTATE (or MAXSTEPS); at every record checks that the tape is again "digits x11 + SUFFIX" (pure).  Counts halts / impure / stuck. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){const char*s=v[1];int rq=v[2][0]-'A';const char*sf=v[3];int ntr=atoi(v[4]),ml=atoi(v[5]),nrec=atoi(v[6]);long long ms=atoll(v[7]);srand(atoi(v[8]));
int W[6][2],D[6][2],S[6][2],H[6][2];
for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b;H[q][b]=f[0]=='-';W[q][b]=H[q][b]?0:f[0]-'0';D[q][b]=f[1]=='R'?1:-1;S[q][b]=H[q][b]?0:f[2]-'A';}
long span=1L<<24;unsigned char*t=calloc(2*span,1);int sk=strlen(sf);long bad=0,halts=0,stuck=0;
for(int tr=0;tr<ntr;tr++){memset(t,0,2*span);int n=1+rand()%ml;long r=span;long lo=r;
 for(int k=0;k<n;k++){t[r++]=rand()&1;t[r++]=1;t[r++]=1;}for(int k=0;k<sk;k++)t[r++]=sf[k]-'0';long p=r,hi=p;int q=rq;int nr=0;long long i;
 for(i=0;i<ms&&nr<nrec;i++){int x=t[p];if(H[q][x]){halts++;printf("HALT trial %d n=%d\n",tr,n);break;}
  t[p]=W[q][x];p+=D[q][x];q=S[q][x];if(p<lo)lo=p;if(p<10||p>2*span-10){printf("OOB\n");break;}
  if(p>hi){hi=p;if(q==rq){nr++;/* check purity */ long z=p-1;int ok=1;for(int k=sk-1;k>=0;k--){if(t[z]!=sf[k]-'0')ok=0;z--;}
    long a=lo; while(a<=z && t[a]==0) a++; /* skip leading blanks */
    long len=z-a+1; /* must parse as groups x11 from right */ long y=z; while(y-2>=a-2 && y>=a){ if(!(t[y]==1&&t[y-1]==1)){ok=0;break;} y-=3; }
    if(y>=a) ok=0;
    if(!ok){bad++;if(bad<5){printf("IMPURE trial %d rec %d t=%lld: ",tr,nr,i);for(long k=lo;k<=p;k++)putchar('0'+t[k]);putchar('\n');}break;}}}}
 if(nr<nrec&&i>=ms)stuck++;}
printf("trials %d halts %ld impure %ld stuck %ld\n",ntr,halts,bad,stuck);}
