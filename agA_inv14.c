/* agA_inv14.c (agent A): does the real orbit stay in a 14-letter configuration DFA (agA_regex14.py output)?
 * word = tape from min(first 1, head) to max(last 1, head), head letter 2+2f+b at the head.
 *   ./_build/agA_inv14 SPEC AFILE N [T0]  -> OK N / VIOLATION step S state X : runs (head cell shown as [b])  */
#include <stdio.h>
#include <stdlib.h>
static int d[1<<16][14], acc[1<<16];
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[3]),T0=c>4?atoll(v[4]):0;
 FILE*F=fopen(v[2],"r");int n;if(fscanf(F,"%d",&n)!=1)return 2;char line[1<<16];fgets(line,sizeof line,F);fgets(line,sizeof line,F);
 {char*p=line;for(;;){char*e;long x=strtol(p,&e,10);if(e==p)break;acc[x]=1;p=e;}}
 for(int i=0;i<n;i++)for(int a=0;a<14;a++)if(fscanf(F,"%d",&d[i][a])!=1)return 2;
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 for(long long i=0;i<=N;i++){
  if(i>=T0){long a=lo,b=hi;while(a<p&&!t[a])a++;while(b>p&&!t[b])b--;int q=0;for(long u=a;u<=b;u++)q=d[q][u==p?2+2*st+t[u]:t[u]];
   if(!acc[q]){printf("VIOLATION step %lld state %c :",i,'A'+st);for(long u=a;u<=b;){if(u==p){printf(" [%d]",t[u]);u++;continue;}long e=u;while(e<=b&&e!=p&&t[e]==t[u])e++;printf(" %d^%ld",t[u],e-u);u=e;}printf("\n");return 1;}}
  int x=t[p];if(H[st][x]){printf("HALT %lld\n",i);return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
 printf("OK %lld\n",N);
}
