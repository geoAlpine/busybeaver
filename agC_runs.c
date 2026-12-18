/* agC_runs.c (agent C): for steps in [T0,T1), the distinct (head letter, last NL runs left of the head, first NR runs
 * right of the head) with run lengths capped: 1..5 exact, larger as 'e'(even)/'o'(odd).  The head cell is not in
 * the runs.  Left runs stop at the first 1 of the tape, right runs at the last 1.  Prints count and pattern.
 * ./agC_runs SPEC T0 T1 NL NR */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HS (1<<22)
static unsigned long long key[HS]; static long long cnt[HS]; static char *txt[HS];
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]),T1=atoll(v[3]);int nl=atoi(v[4]),nr=atoi(v[5]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 for(long long i=0;i<T1;i++){int x=t[p];
  if(i>=T0){char buf[256];int k=0;long a=lo,b=hi;while(a<p&&!t[a])a++;while(b>p&&!t[b])b--;
   /* left runs */ char lr[64][4];int nlr=0;long u=p-1;while(u>=a&&nlr<nl){long e=u;while(e>=a&&t[e]==t[u])e--;long L=u-e;char cc=L<=5?'0'+L:(L%2?'o':'e');lr[nlr][0]='0'+t[u];lr[nlr][1]=cc;nlr++;u=e;}
   if(u<a&&nlr<nl){lr[nlr][0]='|';lr[nlr][1]=' ';nlr++;}
   for(int j=nlr-1;j>=0;j--){if(lr[j][0]=='|'){buf[k++]='|';}else{buf[k++]=lr[j][0];buf[k++]='^';buf[k++]=lr[j][1];buf[k++]=' ';}}
   k+=sprintf(buf+k,"[%c%d] ",'A'+st,x);
   int nrr=0;u=p+1;while(u<=b&&nrr<nr){long e=u;while(e<=b&&t[e]==t[u])e++;long L=e-u;char cc=L<=5?'0'+L:(L%2?'o':'e');buf[k++]='0'+t[u];buf[k++]='^';buf[k++]=cc;buf[k++]=' ';nrr++;u=e;}
   if(u>b&&nrr<nr)buf[k++]='|';buf[k]=0;
   unsigned long long h=1469598103934665603ULL;for(int j=0;j<k;j++)h=(h^buf[j])*1099511628211ULL;
   unsigned sl=h&(HS-1);while(key[sl]&&key[sl]!=h)sl=(sl+1)&(HS-1);if(!key[sl]){key[sl]=h;txt[sl]=strdup(buf);}cnt[sl]++;}
  if(H[st][x]){printf("HALT\n");return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
 for(int j=0;j<HS;j++)if(key[j])printf("%lld\t%s\n",cnt[j],txt[j]);
}
