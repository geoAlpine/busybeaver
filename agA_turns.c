/* agA_turns.c (agent A): print the tape (RLE, head marked) at every turning point of the head, steps T0..T1 */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]),T1=atoll(v[3]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<22;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0,last=0;long lastp=0;int MIN=c>4?atoi(v[4]):0;
 for(long long i=0;i<=T1;i++){int x=t[p];if(H[st][x]){printf("HALT\n");return 0;}int m=M[st][x];
  if(i>=T0&&m!=last&&labs(p-lastp)>=MIN){long a=lo,b=hi;while(a<p&&!t[a])a++;while(b>p&&!t[b])b--;printf("%9lld %c%c:",i,'A'+st,m>0?'>':'<');
   for(long u=a;u<=b;){if(u==p){printf(" [%d]",t[u]);u++;continue;}long e=u;while(e<=b&&e!=p&&t[e]==t[u])e++;if(e-u==1)printf(" %d",t[u]);else printf(" %d^%ld",t[u],e-u);u=e;}printf("\n");}
  if(m!=last)lastp=p;last=m;t[p]=W[st][x];p+=m;st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
}
