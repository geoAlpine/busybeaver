/* agC_par.c (agent C): parity census.  For steps in [T0,T1): every maximal 1-run whose left neighbour is a single
 * 0 with a 1 before it ("1 0 1^L"), classify by L parity and by where the head is relative to the run
 * (inside / just right / just left / far) and the state.  ./agC_par SPEC T0 T1 */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]),T1=atoll(v[3]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;static long long cnt[2][4][6];long long shown=0;
 for(long long i=0;i<T1;i++){
  if(i>=T0&&(i%7==0)){for(long u=lo+2;u<=hi;u++){if(t[u]&&!t[u-1]&&t[u-2]&&!(u-3>=lo&&!t[u-3]&&0)){long e=u;while(e<=hi&&t[e])e++;long L=e-u;
     {long z=hi;while(z>lo&&!t[z])z--; if(e>z){u=e;continue;}}
     int where= (p>=u&&p<e)?0:(p==e?1:(p==u-1?2:3));
     cnt[L%2][where][st]++;
     if(L%2==0&&where==3&&shown<6){shown++;printf("even run far from head at %lld: run at %ld len %ld head %ld %c\n",i,u-lo,L,p-lo,'A'+st);}
     u=e;}}}
  int x=t[p];if(H[st][x]){printf("HALT\n");return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
 const char*wn[4]={"head-in","head-right","head-left","far"};
 for(int par=0;par<2;par++)for(int w=0;w<4;w++){printf("%s %-10s",par?"odd ":"even",wn[w]);for(int q=0;q<6;q++)printf(" %c:%lld",'A'+q,cnt[par][w][q]);printf("\n");}
}
