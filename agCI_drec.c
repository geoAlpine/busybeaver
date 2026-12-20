/* agCI_drec.c (agent CI, 2026-12-20): right-end record digit view for the a/b/c species, extended from agCE_drec.c.
 *   ./_build/agCI_drec SPEC T1 EVERY RECSTATE SKIP [T0 T2]
 *   At every right-end record in state RECSTATE: skip SKIP cells left of the head, then read 3-cell digits x11 -> x leftwards.
 *   Prints "R t #n pre=<unparsed cells> suf=<skipped cells> D=<digits, leftmost first> len=<number of digits>" for every EVERY-th
 *   record (or all records with T0<=t<=T2), and "L t state w=" at every left-end extension.
 *   env INITD=<digits> SUF=<cells>: start from the record whose digits are given (tape = digits as x11, then SUF, head on blank in
 *   RECSTATE); STOPAFTER=k: stop k records after the first left-end extension; MAXD=n: print at most n digits.
 *   c: SPEC as is, RECSTATE D, SKIP 1, SUF 1.  a: use the mirror machine 1LB---_0LC0RA_1RD0LB_1RE0LF_1RF1RC_1RB0RD, RECSTATE B, SKIP 1, SUF 1. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char buf[1<<26];
int main(int c,char**v){const char*s=v[1];long long t1=atoll(v[2]),every=atoll(v[3]);int rq=v[4][0]-'A';int skip=atoi(v[5]);
long long t0=c>6?atoll(v[6]):-1,t2=c>7?atoll(v[7]):-1;
int W[6][2],D[6][2],S[6][2],H[6][2];
for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b;H[q][b]=f[0]=='-';W[q][b]=H[q][b]?0:f[0]-'0';D[q][b]=f[1]=='R'?1:-1;S[q][b]=H[q][b]?0:f[2]-'A';}
long span=1L<<27;unsigned char*t=calloc(2*span,1);long p=span,lo=p,hi=p;int q=0;long long nr=0,nl=0,nafter=0;long long stopk=getenv("STOPAFTER")?atoll(getenv("STOPAFTER")):0;
if(getenv("INITD")){const char*dg=getenv("INITD");const char*sf=getenv("SUF")?getenv("SUF"):"";long n=strlen(dg);long r=span-3*n-10;lo=r;
for(long k=0;k<n;k++){t[r++]=dg[k]=='1';t[r++]=1;t[r++]=1;}for(const char*z=sf;*z;z++)t[r++]=*z=='1';p=r;hi=p;q=rq;}
for(long long i=1;i<=t1;i++){int x=t[p];if(H[q][x]){printf("HALT %lld\n",i);return 0;}
t[p]=W[q][x];p+=D[q][x];q=S[q][x];
if(p<lo){lo=p;nl++;printf("L %lld %c w=%ld\n",i,'A'+q,hi-lo+1);continue;}
if(p>hi){hi=p;if(q!=rq)continue;nr++;if(stopk&&nl){nafter++;if(nafter>stopk)return 0;}if(!(nr%every==0||(i>=t0&&i<=t2)))continue;
long r=p-1-skip;char*d=buf+sizeof(buf)/2;char*e=d;
while(r-2>=lo){if(t[r-1]==1&&t[r]==1){*--d='0'+t[r-2];r-=3;}else break;}
printf("R %lld #%lld pre=",i,nr);for(long k=lo;k<=r;k++)putchar('0'+t[k]);printf(" suf=");for(long k=p-skip;k<p;k++)putchar('0'+t[k]);printf(" D=");
{long nd=e-d,mx=getenv("MAXD")?atol(getenv("MAXD")):nd; fwrite(d,1,nd<mx?nd:mx,stdout);printf(" len=%ld\n",nd);}}}}
