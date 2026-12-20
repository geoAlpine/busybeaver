/* agCV_ctx.c (agent CV, 2026-12-20): run-length contexts at the two kinds of walk starts of the F09 table.
 *  B0 at q (start of the leftward C/D walk): left of q read as 1^k1 (ending at q-1), 0^z1, 1^k2, 0^z2   (lengths capped at CAP)
 *  C0 at c (start of the rightward A run):  right of c read as 1^m1 (from c+1), 0^y1, 1^m2, 0^y2
 * Prints each distinct signature with its count, first step, and the previous state (who entered B / C).
 * usage: agCV_ctx SPEC N CAP   env START_STATE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
#define NS 200000
typedef struct { char kind; int pr; int a,b,c,d; long long n, first; } Sig;
static Sig sg[NS]; static int ns=0;
static void add(char kind,int pr,int a,int b,int c,int d,long long i){
 for(int j=0;j<ns;j++){Sig*s=&sg[j]; if(s->kind==kind&&s->pr==pr&&s->a==a&&s->b==b&&s->c==c&&s->d==d){s->n++;return;}}
 if(ns<NS){Sig*s=&sg[ns++]; s->kind=kind;s->pr=pr;s->a=a;s->b=b;s->c=c;s->d=d;s->n=1;s->first=i;} }
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int CAP=atoi(v[3]);
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0; int pr=-1;
 long lo=p,hi=p; long long i;
 for(i=0;i<N;i++){ int b=tp[p];
  if((st==1&&b==0)||(st==2&&b==0)){ int dir= st==1?-1:1; long x= p+dir; int L[4];
    for(int r=0;r<4;r++){ int want= (r%2==0)?1:0; int n=0; while(n<CAP && tp[x]==want && x>=lo-1 && x<=hi+1){n++;x+=dir;} if(x<lo-1||x>hi+1){ L[r]= -1; for(int u=r+1;u<4;u++)L[u]=-1; break;} L[r]=n; if(n==CAP){ for(int u=r+1;u<4;u++)L[u]=-2; break;} }
    add(st==1?'B':'C',pr,L[0],L[1],L[2],L[3],i); }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b]; pr=st; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p>hi)hi=p; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 for(int j=0;j<ns;j++){Sig*s=&sg[j]; printf("%c from %c : %d %d %d %d  n=%lld first=%lld\n",s->kind,s->pr<0?'-':'A'+s->pr,s->a,s->b,s->c,s->d,s->n,s->first);}
 return 0; }
