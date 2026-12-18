/* agA_where.c (agent A): where is the head, per state?  split the tape as agA_mid (left zone 1+(01+)*, middle,
 * right zone (00(000)*1)*); print histogram of: state, zone of head (L/M/R/O), and the cells head-3..head+3
 * written with the zone boundaries '|' (only boundaries within that window). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HS (1<<20)
static char *keys[HS]; static long long cnts[HS];
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]),T0=atoll(v[3]);int Wd=c>4?atoi(v[4]):3;
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<20;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0; char buf[256];
 for(long long i=0;i<=N;i++){
  if(i>=T0){ long a=lo,b=hi; while(a<=b&&!t[a])a++; while(b>=a&&!t[b])b--;
   long L=a; if(a<=b && t[a]){ long u=a; while(u<=b&&t[u])u++; L=u; while(u<=b && !t[u] && u+1<=b && t[u+1]){ u++; while(u<=b&&t[u])u++; L=u; } }
   long R=b+1; { long u=b; while(u>=L && t[u]){ long z=u-1, k=0; while(z>=L && !t[z]){z--;k++;} if(k>=2 && k%3==2 && z>=L-1 && (z<L || t[z])) { R=z+1; u=z; if(z<L) break; } else break; } }
   char zone = p<a?'O':p<L?'L':p<R?'M':p<=b?'R':'O';
   int n=sprintf(buf,"%c %c ",'A'+st,zone);
   for(long u=p-Wd;u<=p+Wd;u++){ if(u==a)buf[n++]='{'; if(u==L&&L<R)buf[n++]='|'; if(u==R)buf[n++]='|'; if(u==p)n+=sprintf(buf+n,"[%d]",t[u]); else buf[n++]='0'+t[u]; if(u==b)buf[n++]='}'; }
   buf[n]=0;
   unsigned long long h=1469598103934665603ULL; for(int k=0;k<n;k++) h=(h^buf[k])*1099511628211ULL;
   size_t q=h&(HS-1); while(keys[q] && strcmp(keys[q],buf)) q=(q+1)&(HS-1);
   if(!keys[q]){keys[q]=strdup(buf);} cnts[q]++; }
  int x=t[p];if(H[st][x]){printf("HALT %lld\n",i);return 0;} t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
 for(size_t q=0;q<HS;q++) if(keys[q]) printf("%s %lld\n",keys[q],cnts[q]);
}
