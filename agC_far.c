/* agC_far.c (agent C): run SPEC up to N steps; at every new left or right record print step, side, state, width and
 * the tape with the leading run of 1s collapsed to its length.  Steps after T0 only.  ./agC_far SPEC T0 N */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]),N=atoll(v[3]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 for(long long i=1;i<=N;i++){int x=t[p];if(H[st][x]){printf("HALT %lld\n",i);fflush(stdout);return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];
  int rec=0;if(p<lo){lo=p;rec='L';}if(p>hi){hi=p;rec='R';}
  if(rec&&i>=T0){long u=lo+1;long n1=0;while(u<=hi&&t[u]){n1++;u++;}printf("%lld %c %c w=%ld 1^%ld ",i,rec,'A'+st,hi-lo+1,n1);for(;u<=hi;u++)putchar(u==p?'*':'0'+t[u]);putchar('\n');fflush(stdout);}
  if(p<2||p>2*S-2){printf("tape end\n");return 0;}}
 printf("done %lld\n",N);
}
