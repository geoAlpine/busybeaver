/* screen_tape.c (2026-12-18, bear, agent 3): print the tape (as a 0/1 string, head marked by its state
 * letter) at every width record on side SIDE (L/R) whose time is > FACTOR x the previous printed one.
 *   ./screen_tape SPEC N SIDE FACTOR */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); char SIDE=v[3][0]; double FAC=atof(v[4]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long span=1L<<20; unsigned char*t=calloc(2*span,1); long p=span,lo=p,hi=p; int st=0; double last=0;
  for(long long i=1;i<=N;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);return 0;}
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
    int rec=0; if(p>hi){hi=p; rec=(SIDE=='R');} if(p<lo){lo=p; rec=(SIDE=='L');}
    if(rec && i>last*FAC){ last=i; printf("%12lld %c w=%4ld ",i,'A'+st,hi-lo);
      for(long q=lo;q<=hi;q++) putchar(q==p? 'a'+st : '0'+t[q]); putchar('\n'); } }
}
