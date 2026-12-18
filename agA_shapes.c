/* agA_shapes.c: sample the tape every K steps; print each distinct "skeleton": the sequence of runs where a
 * 1-run is written as o (odd length) / e (even length) and a 0-run as its exact length (or >20) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]),K=atoll(v[3]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 static char seen[1<<20][1]; (void)seen;
 size_t HS=1<<22; unsigned long long *hs=calloc(HS,8); char buf[8192];
 for(long long i=0;i<=N;i++){int x=t[p];if(H[st][x]){printf("HALT %lld\n",i);return 0;}
  t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;
  if(i%K==0){long a=lo,b=hi;while(a<=b&&!t[a])a++;while(b>=a&&!t[b])b--;int n=0;
   for(long u=a;u<=b;){long e=u;while(e<=b&&t[e]==t[u])e++;long L=e-u;
     if(t[u]) n+=sprintf(buf+n,"%c",(L&1)?'o':'e'); else n+=(L>20?sprintf(buf+n,"(>20)"):sprintf(buf+n,"(%ld)",L)); u=e; if(n>8000)break;}
   buf[n]=0; unsigned long long h=1469598103934665603ULL; for(int k=0;k<n;k++) h=(h^buf[k])*1099511628211ULL; h|=1;
   size_t q=h&(HS-1); int dup=0; while(hs[q]){ if(hs[q]==h){dup=1;break;} q=(q+1)&(HS-1);} if(!dup){hs[q]=h; printf("%lld %s\n",i,buf);} }}
}
