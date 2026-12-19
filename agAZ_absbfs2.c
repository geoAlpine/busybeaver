/* agAZ_absbfs2.c: like agAZ_absbfs, with the exact left stack hash-consed (trie of (parent, bit)), so nodes are small.
 * Abstraction: left tape exact, right tape = state of a DFA (agE_pds LREGEX format, reads the right tape from the far end).
 * Leaks (a left move writing outside the DFA language) are counted and dropped.  BFS from the real configuration after T0.
 *   ./agAZ_absbfs2 DFAFILE  env T0 MAXN SHOW (path lines printed)                                     */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
static int W[6][2],M[6][2],X[6][2],Hh[6][2];
static int nq, (*dl)[2], *acc, **pv, *pn;
/* trie */
static int32_t *tpar; static uint8_t *tbit; static int32_t *tlen; static long tn,tcap; static long *th; static size_t thc;
static int tchild(int p,int b){ uint64_t k=((uint64_t)(uint32_t)p<<1)|b; size_t i=(k*0x9E3779B97F4A7C15ULL)&(thc-1);
  while(th[i]>=0){ if(tpar[th[i]]==p&&tbit[th[i]]==b) return th[i]; i=(i+1)&(thc-1);}
  if(tn==tcap){tcap*=2;tpar=realloc(tpar,tcap*4);tbit=realloc(tbit,tcap);tlen=realloc(tlen,tcap*4);}
  tpar[tn]=p;tbit[tn]=b;tlen[tn]=p<0?1:tlen[p]+1; th[i]=tn; return tn++; }
typedef struct { int32_t s; int32_t q; int32_t par; uint8_t st, rd; } Node;
static Node *nd; static long nn,ncap; static long *ht; static size_t hc;
static long add(int par,int s,int st,int rd,int q){ uint64_t k=((uint64_t)(uint32_t)s*1000003u)^((uint64_t)q<<40)^(st*2+rd)*0x51ED27ULL; size_t i=(k*0x9E3779B97F4A7C15ULL)&(hc-1);
  while(ht[i]>=0){Node*a=&nd[ht[i]]; if(a->s==s&&a->q==q&&a->st==st&&a->rd==rd) return -1; i=(i+1)&(hc-1);}
  if(nn==ncap){ncap*=2;nd=realloc(nd,ncap*sizeof(Node));}
  nd[nn]=(Node){s,q,par,st,rd}; ht[i]=nn; return nn++; }
static void pstack(int s,int n){ char b[64]; int k=0; while(s>=0&&k<n){b[k++]='0'+tbit[s]; s=tpar[s];} for(int i=k-1;i>=0;i--)putchar(b[i]); }
int main(int argc,char**argv){
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  FILE*F=fopen(argv[1],"r"); if(!F||fscanf(F,"%d",&nq)!=1) return 2;
  acc=calloc(nq,sizeof(int)); { static char line[1<<20]; if(!fgets(line,sizeof line,F)||!fgets(line,sizeof line,F)) return 2; char*p=line; for(;;){char*e; long v=strtol(p,&e,10); if(e==p)break; acc[v]=1; p=e;} }
  dl=malloc(nq*sizeof *dl); for(int i=0;i<nq;i++) if(fscanf(F,"%d %d",&dl[i][0],&dl[i][1])!=2) return 2;
  pv=calloc(nq,sizeof(int*)); pn=calloc(nq,sizeof(int));
  for(int a=0;a<nq;a++) if(acc[a]) for(int x=0;x<2;x++){int b=dl[a][x]; if(!acc[b]) continue; pv[b]=realloc(pv[b],(pn[b]+1)*sizeof(int)); pv[b][pn[b]++]=a*2+x;}
  long long T0=atoll(getenv("T0")?getenv("T0"):"346"); long MAXN=atol(getenv("MAXN")?getenv("MAXN"):"50000000"); int SHOW=atoi(getenv("SHOW")?getenv("SHOW"):"60");
  long S=1<<22; uint8_t*tp=calloc(2*S,1); long h=S,lo=S,hi=S; int st=0;
  for(long long t=0;t<T0;t++){int r=tp[h]; tp[h]=W[st][r]; h+=M[st][r]; st=X[st][r]; if(h<lo)lo=h; if(h>hi)hi=h;}
  int q=0; for(long i=hi;i>h;i--) q=dl[q][tp[i]]; if(!acc[q]){printf("start right side not in the DFA language\n");return 1;}
  tcap=1<<22; tpar=malloc(tcap*4); tbit=malloc(tcap); tlen=malloc(tcap*4); thc=1ull<<27; th=malloc(thc*sizeof(long)); memset(th,-1,thc*sizeof(long));
  ncap=1<<22; nd=malloc(ncap*sizeof(Node)); hc=1ull<<28; ht=malloc(hc*sizeof(long)); memset(ht,-1,hc*sizeof(long));
  long a=lo; while(a<h&&!tp[a])a++; int s=-1; for(long i=a;i<h;i++) s=tchild(s,tp[i]);
  add(-1,s,st,tp[h],q); long leaks=0;
  for(long cur=0;cur<nn;cur++){
    if(nn>MAXN){printf("MAXN nn=%ld cur=%ld leaks=%ld trie=%ld\n",nn,cur,leaks,tn);return 0;}
    Node c=nd[cur];
    if(Hh[c.st][c.rd]){
      long ch[200000]; int k=0; long p=cur; while(p>=0&&k<200000){ch[k++]=p;p=nd[p].par;}
      printf("HALT depth %d nodes %ld leaks %ld\n",k,nn,leaks);
      for(int i=(k-1<SHOW?k-1:SHOW);i>=0;i--){ if(i==SHOW) {} Node*z=&nd[ch[i]]; printf("%5d %c%d |Lt|=%d q=%d ",k-1-i,'A'+z->st,z->rd,z->s<0?0:tlen[z->s],z->q); pstack(z->s,40); putchar('\n');}
      return 0;
    }
    int w=W[c.st][c.rd], g=X[c.st][c.rd];
    if(M[c.st][c.rd]>0){ int ns=tchild(c.s,w); for(int i=0;i<pn[c.q];i++) add(cur,ns,g,pv[c.q][i]&1,pv[c.q][i]>>1); }
    else { int qq=dl[c.q][w]; if(!acc[qq]){leaks++;continue;} int r=0,ns=-1; if(c.s>=0){r=tbit[c.s];ns=tpar[c.s];} add(cur,ns,g,r,qq); }
  }
  printf("CLOSED nn=%ld leaks=%ld\n",nn,leaks); return 0;
}
