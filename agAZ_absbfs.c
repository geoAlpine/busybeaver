/* agAZ_absbfs.c: BFS in the abstraction "left tape exact (a stack), right tape = a DFA state" for machine #1, to get
 * the shortest abstract path to a halt (a diagnostic for why agE_pds says HALTREACH).
 * DFA file (agE_pds LREGEX format) reads the right tape from the far end towards the head.
 *   ./agAZ_absbfs DFAFILE   env T0 (start = real configuration after T0 steps), LCAP (max |Lt|), MAXN (max nodes)
 * Prints the path (state, read, |Lt|, top of Lt, dfa state) if a halt is reached. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
static int W[6][2],M[6][2],X[6][2],Hh[6][2];
static int nq, (*dl)[2], *acc, **pv, *pn;
typedef struct { int par; uint16_t len; uint8_t st, rd; int q; uint32_t off; } Node;
static Node *nd; static long nn, ncap; static uint8_t *pool; static size_t pl, pcap;
static long *ht; static size_t hcap;
static uint64_t hsh(const uint8_t *s,int len,int st,int rd,int q){uint64_t h=1469598103934665603ULL^(st*2+rd)^((uint64_t)q<<8);for(int i=0;i<len;i++)h=(h^s[i])*1099511628211ULL;return h^len;}
static long add(int par,const uint8_t*s,int len,int st,int rd,int q){
  uint64_t h=hsh(s,len,st,rd,q); size_t i=h&(hcap-1);
  while(ht[i]>=0){Node*a=&nd[ht[i]]; if(a->len==len&&a->st==st&&a->rd==rd&&a->q==q&&!memcmp(pool+a->off,s,len)) return -1; i=(i+1)&(hcap-1);}
  if(nn==ncap){ncap*=2;nd=realloc(nd,ncap*sizeof(Node));}
  if(pl+len+1>pcap){pcap=pcap*2+len;pool=realloc(pool,pcap);}
  memcpy(pool+pl,s,len); nd[nn]=(Node){par,len,st,rd,q,(uint32_t)pl}; pl+=len; ht[i]=nn; return nn++;
}
int main(int argc,char**argv){
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  FILE*F=fopen(argv[1],"r"); if(!F||fscanf(F,"%d",&nq)!=1) return 2;
  acc=calloc(nq,sizeof(int)); { char line[1<<16]; fgets(line,sizeof line,F); fgets(line,sizeof line,F); char*p=line; for(;;){char*e; long v=strtol(p,&e,10); if(e==p)break; acc[v]=1; p=e;} }
  dl=malloc(nq*sizeof *dl); for(int i=0;i<nq;i++) if(fscanf(F,"%d %d",&dl[i][0],&dl[i][1])!=2) return 2;
  pv=calloc(nq,sizeof(int*)); pn=calloc(nq,sizeof(int));
  for(int a=0;a<nq;a++) if(acc[a]) for(int x=0;x<2;x++){int b=dl[a][x]; if(!acc[b]) continue; pv[b]=realloc(pv[b],(pn[b]+1)*sizeof(int)); pv[b][pn[b]++]=a*2+x;}
  long long T0=atoll(getenv("T0")?getenv("T0"):"346"); int LCAP=atoi(getenv("LCAP")?getenv("LCAP"):"200"); long MAXN=atol(getenv("MAXN")?getenv("MAXN"):"20000000");
  /* real start */
  long S=1<<22; uint8_t*tp=calloc(2*S,1); long h=S,lo=S,hi=S; int st=0;
  for(long long t=0;t<T0;t++){int r=tp[h]; tp[h]=W[st][r]; h+=M[st][r]; st=X[st][r]; if(h<lo)lo=h; if(h>hi)hi=h;}
  long a=lo; while(a<h&&!tp[a])a++; int q=0; for(long i=hi;i>h;i--){ q=dl[q][tp[i]]; } if(!acc[q]){printf("start right side not in the DFA language\n");return 1;}
  ncap=1<<20; nd=malloc(ncap*sizeof(Node)); pcap=1<<24; pool=malloc(pcap); hcap=1ull<<26; ht=malloc(hcap*sizeof(long)); memset(ht,-1,hcap*sizeof(long));
  uint8_t buf[70000]; int len=0; for(long i=a;i<h;i++) buf[len++]=tp[i];
  add(-1,buf,len,st,tp[h],q);
  long leaks=0, capped=0;
  for(long cur=0;cur<nn;cur++){
    if(nn>MAXN){printf("MAXN reached nn=%ld (cur %ld) leaks %ld capped %ld\n",nn,cur,leaks,capped);return 0;}
    Node c=nd[cur]; memcpy(buf,pool+c.off,c.len); len=c.len;
    if(Hh[c.st][c.rd]){
      printf("HALT path (nodes %ld):\n",nn); long p=cur; int k=0;
      long chain[100000]; while(p>=0&&k<100000){chain[k++]=p;p=nd[p].par;}
      for(int i=k-1;i>=0;i--){Node*z=&nd[chain[i]]; printf("%c%d |Lt|=%d q=%d Lt-top=",'A'+z->st,z->rd,z->len,z->q); int from=z->len>40?z->len-40:0; for(int j=from;j<z->len;j++)putchar('0'+pool[z->off+j]); putchar('\n');}
      return 0;
    }
    int w=W[c.st][c.rd], g=X[c.st][c.rd];
    if(M[c.st][c.rd]>0){ if(len>=LCAP){capped++;continue;} buf[len]=w; for(int i=0;i<pn[c.q];i++){int qq=pv[c.q][i]>>1,x=pv[c.q][i]&1; add(cur,buf,len+1,g,x,qq);} }
    else { int qq=dl[c.q][w]; if(!acc[qq]){leaks++; if(getenv("SHOWLEAK")&&leaks<=atoi(getenv("SHOWLEAK"))){ printf("LEAK %ld path:\n",leaks); long pp=cur; long ch[100000]; int k=0; while(pp>=0&&k<100000){ch[k++]=pp;pp=nd[pp].par;} for(int i=k-1;i>=0;i--){Node*z=&nd[ch[i]]; if(i>30) continue; printf("  %c%d |Lt|=%d q=%d Lt-top=",'A'+z->st,z->rd,z->len,z->q); int from=z->len>30?z->len-30:0; for(int j=from;j<z->len;j++)putchar('0'+pool[z->off+j]); putchar('\n');} printf("  depth %d\n",k);} continue;} int r=0; if(len>0){r=buf[len-1];len--;} add(cur,buf,len,g,r,qq); }
  }
  printf("CLOSED nn=%ld leaks %ld capped %ld\n",nn,leaks,capped);
  return 0;
}
