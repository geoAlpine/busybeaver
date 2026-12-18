/* agC_dist.c (agent C): over steps [T0,T1): minimum distance from the head to the last 1 and to the first 1, and the
 * cells right of the head that never change.  ./agC_dist SPEC T0 T1 */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]),T1=atoll(v[3]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,hi=S;int st=0;long maxp=0,last1=0;long long when=0;
 for(long long i=0;i<T1;i++){if(i==T0){last1=hi;while(!t[last1])last1--;maxp=p;}
  if(i>=T0&&p>maxp){maxp=p;when=i;}
  int x=t[p];if(H[st][x]){printf("HALT\n");return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p>hi)hi=p;}
 printf("last 1 at T0: %ld; rightmost head after T0: %ld (step %lld); distance %ld\n",last1-S,maxp-S,when,last1-maxp);
 for(long u=maxp+1;u<=last1;u++)putchar('0'+t[u]);putchar('\n');
}
