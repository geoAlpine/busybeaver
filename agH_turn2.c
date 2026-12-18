/* agH_turn2.c (agent H): print the tape at every right->left or left->right turn of the head (KIND l: when
 * the head turns from moving left to moving right; r: the other), between steps T0 and T1.
 *   ./agH_turn2 SPEC T0 T1 KIND */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){ const char*s=v[1]; long long T0=atoll(v[2]),T1=atoll(v[3]); char K=v[4][0];
  int W[6][2],M[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';M[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<22; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0; int last=0;
  for(long long i=1;i<=T1;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    int d=M[st][x]; t[p]=W[st][x]; p+=d; st=S[st][x]; if(p>hi)hi=p; if(p<lo)lo=p;
    int turn = (K=='l' && last==-1 && d==1) || (K=='r' && last==1 && d==-1) || K=='a';
    last=d;
    if(i>=T0 && turn){ printf("%12lld %c %4ld ",i,'A'+st,p-lo); for(long q=lo;q<=hi;q++) putchar(q==p?'a'+st:'0'+t[q]); putchar('\n');}
  }
}
