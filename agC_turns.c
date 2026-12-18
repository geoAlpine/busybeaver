/* agC_turns.c (agent C): from T0, at each step where (state,read) is in the given set, print step, letter and the
 * tape from the leftmost 1 to the rightmost 1 with the head as [Xb].  ./agC_turns SPEC T0 N LETTERS(e.g. A0,F1) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]);long N=atol(v[3]);const char*L=v[4];
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;long n=0;
 for(long long i=0;;i++){int x=t[p];
  char key[3]={'A'+st,'0'+x,0};
  if(i>=T0&&strstr(L,key)){long a=lo,b=hi;while(a<p&&!t[a])a++;while(b>p&&!t[b])b--;printf("%lld ",i);
   for(long u=a;u<=b;u++){if(u==p)printf("[%c%d]",'A'+st,x);else putchar('0'+t[u]);}putchar('\n');if(++n>=N)return 0;}
  if(H[st][x]){printf("HALT\n");return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
}
