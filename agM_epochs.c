/* agM_epochs.c (agent M): candidate 5. Print the whole tape [lo,hi] at every new left record reached in state A
   (epoch start) and at every new right record, up to T steps.  Lines: "L t lo hi tape" / "R t pos state tape". */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB1LD_1LC0RE_1LA1RC_0LC0LA_0RF0RC_---0RB";
 long long T=atoll(v[1]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;
 for(long long i=0;i<T;i++){ int x=t[p]; if(H[st][x]){printf("HALT %lld\n",i);fflush(stdout);return 0;} t[p]=W[st][x];p+=M[st][x];st=X[st][x];
  int ev=0; if(p>hi){hi=p;ev=2;} if(p<lo){lo=p; if(st==0)ev=1;}
  if(ev){ printf("%c %lld %ld %ld %c ",ev==1?'L':'R',i+1,lo-S,hi-S,'A'+st); for(long u=lo;u<=hi;u++){if(u==p)putchar('[');putchar('0'+t[u]);if(u==p)putchar(']');} putchar('\n'); fflush(stdout);}}
 printf("END %lld\n",T);
}
