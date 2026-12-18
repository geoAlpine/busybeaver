/* agC_ctx.c (agent C): for steps in [T0,T1], count (state, read symbol, last K cells left of head, next K cells right).
 * ./agC_ctx SPEC T0 T1 K */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];long long T0=atoll(v[2]),T1=atoll(v[3]);int K=atoi(v[4]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S;int st=0;static long long cnt[12][1<<8][1<<8];
 for(long long i=0;i<T1;i++){int x=t[p];
  if(i>=T0){int l=0,r=0;for(int j=K;j>=1;j--)l=l*2+t[p-j];for(int j=1;j<=K;j++)r=r*2+t[p+j];cnt[2*st+x][l][r]++;}
  if(H[st][x]){printf("HALT %lld\n",i);return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];}
 for(int h=0;h<12;h++)for(int l=0;l<(1<<K);l++)for(int r=0;r<(1<<K);r++)if(cnt[h][l][r]){printf("%c%d ",'A'+h/2,h%2);for(int j=K-1;j>=0;j--)putchar('0'+(l>>j&1));putchar('|');for(int j=K-1;j>=0;j--)putchar('0'+(r>>j&1));printf(" %lld\n",cnt[h][l][r]);}
}
