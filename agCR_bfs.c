/* agCR_bfs.c (agent CR, 2026-12-20): SHORTEST halting (or leaving) path of the abstraction "left DFA state x exact right part"
 * (the same abstraction as agCK_pds.c), by breadth-first search over abstract configurations (q, f, right part).
 * usage: agCR_bfs SPEC LEFTDFA [MAXNODES]     env START=t (start after t real steps), BAD=q (left state q counts as halting),
 *        NAMES=file (lines "<idx> <name>", used only for printing).
 * Prints the path (step, left state name, machine state, right part head first) and, along it, the concrete left tape implied
 * by the path: a left move that guesses a cell different from the real one prints MISMATCH, and a DFA state that is not
 * delta(0, concrete left) prints STATEDIV (the first such line is where the abstraction forgets).  Breadth-first, so the path
 * found is a shortest one (in machine steps) among all abstract paths to a halting or BAD control.  Exhaustion without a hit
 * means no halt is reachable (then agCK_pds should say NOHALT). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef unsigned long long u64;
static int Wm[6][2],Mv[6][2],Nx[6][2],Hl[6][2]; static int n,*d0,*d1,*pst,*pq,*py;
typedef struct { int q,f,len,par; unsigned char *r; } Node; /* r: right part, head cell first, trailing zeros stripped */
static Node *nd; static long nn,cap;
static u64 *ht; static long *hv; static size_t hc;
static u64 hsh(int q,int f,const unsigned char*r,int len){u64 h=1469598103934665603ULL^(u64)(q*8+f); for(int i=0;i<len;i++){h^=r[i]+1;h*=1099511628211ULL;} h^=(u64)len; h*=0x9E3779B97F4A7C15ULL; return h|1;}
static long find_or_add(int q,int f,unsigned char*r,int len,int par,int*isnew){ while(len>0&&!r[len-1])len--; u64 h=hsh(q,f,r,len); size_t i=h&(hc-1);
 while(ht[i]){ if(ht[i]==h){Node*x=&nd[hv[i]]; if(x->q==q&&x->f==f&&x->len==len&&!memcmp(x->r,r,len)){*isnew=0;return hv[i];}} i=(i+1)&(hc-1);}
 if(nn>=cap){*isnew=-1;return -1;} Node*x=&nd[nn]; x->q=q;x->f=f;x->len=len;x->par=par;x->r=malloc(len?len:1);memcpy(x->r,r,len); ht[i]=h; hv[i]=nn; *isnew=1; return nn++; }
static char **names;
int main(int argc,char**argv){const char*s=argv[1];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){Hl[f][b]=1;continue;}Wm[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 FILE*F=fopen(argv[2],"r");if(fscanf(F,"%d",&n)!=1)return 2;d0=malloc(4*n);d1=malloc(4*n);for(int i=0;i<n;i++)if(fscanf(F,"%d %d",&d0[i],&d1[i])!=2)return 2;fclose(F);
 pst=calloc(n+1,4);for(int q=0;q<n;q++){pst[d0[q]+1]++;pst[d1[q]+1]++;}for(int q=0;q<n;q++)pst[q+1]+=pst[q];pq=malloc(4*pst[n]);py=malloc(4*pst[n]);int*fl=calloc(n,4);
 for(int q=0;q<n;q++){int a=d0[q];pq[pst[a]+fl[a]]=q;py[pst[a]+fl[a]]=0;fl[a]++;a=d1[q];pq[pst[a]+fl[a]]=q;py[pst[a]+fl[a]]=1;fl[a]++;}
 names=calloc(n,sizeof(char*)); if(getenv("NAMES")){FILE*G=fopen(getenv("NAMES"),"r"); char line[4096]; while(fgets(line,sizeof line,G)){int i; char*sp; i=strtol(line,&sp,10); if(i>=0&&i<n){ line[strcspn(line,"\n")]=0; names[i]=strdup(sp+ (*sp==' '));}} fclose(G);}
 cap=argc>3?atol(argv[3]):20000000; nd=malloc(sizeof(Node)*cap); hc=1; while(hc<2*(size_t)cap)hc<<=1; ht=calloc(hc,8); hv=malloc(sizeof(long)*hc);
 int BAD=getenv("BAD")?atoi(getenv("BAD")):-1; long long T=getenv("START")?atoll(getenv("START")):0;
 unsigned char *L0=0; long l0n=0; int isnew; unsigned char buf[1<<16];
 if(T){ long S=1L<<24; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S; int st=0;
   for(long long i=0;i<T;i++){int b=tp[p]; if(Hl[st][b]){printf("halts before START\n");return 1;} tp[p]=Wm[st][b];p+=Mv[st][b];st=Nx[st][b];if(p<lo)lo=p;if(p>hi)hi=p;}
   long a=lo; while(a<p&&!tp[a])a++; l0n=p-a; L0=malloc(l0n+1); memcpy(L0,tp+a,l0n); int q=0; for(long u=0;u<l0n;u++) q=(L0[u]?d1:d0)[q];
   long b=hi; while(b>p&&!tp[b])b--; int len=b-p+1; if(len>(1<<15)){printf("right too long\n");return 2;} memcpy(buf,tp+p,len); find_or_add(q,st,buf,len,-1,&isnew); free(tp); }
 else find_or_add(0,0,buf,0,-1,&isnew);
 long hit=-1; long head=0; long levelend=nn; int depth=0;
 while(head<nn){ if(head==levelend){depth++; levelend=nn;}
  Node x=nd[head]; int b=x.len?x.r[0]:0;
  if(Hl[x.f][b]||x.q==BAD){hit=head;break;}
  int c=Wm[x.f][b],g=Nx[x.f][b];
  if(Mv[x.f][b]>0){ int ql=(c?d1:d0)[x.q]; int len=x.len?x.len-1:0; memcpy(buf,x.r+(x.len?1:0),len); long r=find_or_add(ql,g,buf,len,head,&isnew); if(isnew<0){printf("node cap reached at depth %d (no hit yet)\n",depth);return 3;} }
  else for(int i=pst[x.q];i<pst[x.q+1];i++){ int len=(x.len?x.len-1:0); buf[0]=py[i]; buf[1]=c; memcpy(buf+2,x.r+(x.len?1:0),len); long r=find_or_add(pq[i],g,buf,len+2,head,&isnew); if(isnew<0){printf("node cap reached at depth %d (no hit yet)\n",depth);return 3;} }
  head++; }
 if(hit<0){printf("EXHAUSTED: %ld abstract configurations, no halting or BAD control reachable\n",nn);return 0;}
 /* path */
 long *path=malloc(sizeof(long)*(depth+5)); int pl=0; for(long v=hit;v>=0;v=nd[v].par) path[pl++]=v;
 printf("SHORTEST path: %d steps (%ld configurations explored)%s\n",pl-1,nn, nd[hit].q==BAD?" ends in BAD state":" ends in a halting (state,symbol)");
 static unsigned char LT[1<<22]; long ln=l0n; if(l0n) memcpy(LT,L0,l0n); int nmis=0,ndiv=0;
 for(int k=pl-1;k>=0;k--){ Node*x=&nd[path[k]];
   int qq=0; for(long u=0;u<ln;u++) qq=(LT[u]?d1:d0)[qq];
   if(qq!=x->q){ ndiv++; if(ndiv<=3){printf("STATEDIV: DFA state %s, delta(concrete left)=%s; concrete left (last 80): ",names[x->q]?names[x->q]:"?",names[qq]?names[qq]:"?"); for(long u=ln>80?ln-80:0;u<ln;u++)putchar('0'+LT[u]); printf("\n");} }
   printf("%6lld [%s] %c ",T+(pl-1-k),names[x->q]?names[x->q]:"",'A'+x->f); for(int i=0;i<x->len&&i<100;i++)putchar('0'+x->r[i]); if(x->len>100)printf("..(%d)",x->len); printf("\n");
   if(k>0){ Node*y=&nd[path[k-1]]; int b=x->len?x->r[0]:0; if(Mv[x->f][b]>0){ LT[ln++]=Wm[x->f][b]; } else { int guess=y->len?y->r[0]:0; int real=ln?LT[ln-1]:0; if(ln)ln--; if(guess!=real){nmis++; if(nmis<=3) printf("MISMATCH: guessed %d, real cell %d\n",guess,real);} } } }
 return 0; }
