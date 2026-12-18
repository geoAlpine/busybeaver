/* agA_rwin.c (agent A): distinct run-length head windows: the run under the head (with the head's offsets from
 * both of its ends) and K runs on each side; lengths > C written as "C+1 or more".  Printed as agA_regex14
 * regex pieces, e.g.  0{2}1{4}1*<C1>1{1}0{3}0* ; outermost runs only as lower bounds. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HS (1<<22)
static char *keys[HS]; static long long cnts[HS];
static int MODP=6;
static int put(char*b,int sym,long len,int C,int exact){ if(len<=C&&exact) return sprintf(b,"%d{%ld}",sym,len);
  if(!exact) { if(len<=C) return sprintf(b,"%d{%ld}%d*",sym,len,sym); return sprintf(b,"%d{%d}%d*",sym,C+1,sym); }
  if(MODP<=0) return sprintf(b,"%d{%d}%d*",sym,C+1,sym);
  long r=C+1+((len-C-1)%MODP); return sprintf(b,"%d{%ld}(%d{%d})*",sym,r,sym,MODP); }
int main(int c,char**v){const char*s=v[1];long long N=atoll(v[2]),T0=atoll(v[3]);int K=atoi(v[4]),C=atoi(v[5]); if(c>6) MODP=atoi(v[6]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 long S=1<<22;unsigned char*t=calloc(2*S,1);long p=S,lo=S,hi=S;int st=0;char buf[2048];long lim=1<<20;
 for(long long i=0;i<=N;i++){
  if(i>=T0){int n=0; int x=t[p];
   long a=p;while(a>p-lim&&t[a-1]==x)a--; long e=p;while(e<p+lim&&t[e+1]==x)e++;
   /* left runs */
   long ends[64],lens[64];int syms[64];int nl=0;long u=a-1;
   for(int k=0;k<K;k++){int y=t[u];long z=u;while(z>u-lim&&t[z-1]==y)z--;syms[nl]=y;lens[nl]=u-z+1;ends[nl]=z;nl++;u=z-1;}
   if(!(ends[nl-1]<=lo)) n+=sprintf(buf+n,"%d",1-syms[nl-1]); for(int k=nl-1;k>=0;k--) n+=put(buf+n,syms[k],lens[k],C,!(k==nl-1&&ends[k]<=lo));
   if(p-a>0) n+=put(buf+n,x,p-a,C,1)-0; /* left part of head run: exact if <=C else at least */
   if(p-a>C){ n=n; }
   n+=sprintf(buf+n,"<%c%d>",'A'+st,x);
   if(e-p>0) n+=put(buf+n,x,e-p,C,1);
   u=e+1;
   for(int k=0;k<K;k++){int y=t[u];long z=u;while(z<u+lim&&t[z+1]==y)z++;n+=put(buf+n,y,z-u+1,C,!(k==K-1&&z>=hi)); if(k==K-1&&!(z>=hi)) n+=sprintf(buf+n,"%d",1-y); u=z+1;}
   buf[n]=0;
   unsigned long long h=1469598103934665603ULL;for(int k=0;k<n;k++)h=(h^buf[k])*1099511628211ULL;
   size_t q=h&(HS-1);while(keys[q]&&strcmp(keys[q],buf))q=(q+1)&(HS-1);if(!keys[q])keys[q]=strdup(buf);cnts[q]++;}
  int x=t[p];if(H[st][x]){printf("HALT %lld\n",i);return 0;}t[p]=W[st][x];p+=M[st][x];st=X[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
 for(size_t q=0;q<HS;q++)if(keys[q])printf("%s %lld\n",keys[q],cnts[q]);
}
