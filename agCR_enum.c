/* agCR_enum.c (agent CR, 2026-12-20): exhaustive search over small left DFAs for the "left DFA x exact right stack" abstraction
 * of agCK_pds.c (same rules, re-implemented with dense arrays so one DFA takes microseconds).
 * usage: agCR_enum SPEC NMIN NMAX [MAXPRINT]      env START=t: start from the configuration after t blank-tape steps.
 * Enumerates every complete DFA over {0,1} with n states (NMIN <= n <= NMAX), start 0, d(0,0)=0, all states reachable from 0,
 * in canonical BFS numbering (each isomorphism class once).  For each, computes post* (Schwoon saturation) and checks whether a
 * control (q,f) with a halting (f,b) on top is reachable with a live continuation.  Prints every DFA for which NO halt is reachable
 * ("NOHALT n d0 d1 ..."); such a DFA can be given to agCK_pds to write a cert_check certificate, which cert_check then checks.
 * Nothing printed here is trusted.  Also prints per-n counts. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wm[6][2],Mv[6][2],Nx[6][2],Hl[6][2];
static int n,d[16][2];
static int NC,SF,NS,MB; /* states: controls 0..NC-1, mids NC..NC+2NC-1, SF, chain SF+1.. */
static unsigned char *have; /* have[(s*4+a)*NS+t] */
static int *wk; static int wn,wcap;
static int *outv; static int *outn; static int OUTC; /* out lists, fixed cap per state */
static int *epsv; static int *epsn;
static unsigned char *rstk; static long rlen; static int ictl0_state, ictl0_q; /* START */
static inline void add(int s,int a,int t){ size_t k=((size_t)s*4+a)*NS+t; if(have[k])return; have[k]=1; if(wn==wcap){wcap*=2;wk=realloc(wk,sizeof(int)*3*wcap);} wk[3*wn]=s;wk[3*wn+1]=a;wk[3*wn+2]=t;wn++; }
static int pre_n[16],pre_q[16][32],pre_y[16][32];
static int M(int c,int y){return NC+c*2+y;}
static int run(void){ /* returns 1 if halt reachable */
 NC=6*n; SF=3*NC; NS=SF+1+(int)rlen; OUTC=4*NS;
 memset(have,0,(size_t)NS*4*NS); memset(outn,0,sizeof(int)*NS); memset(epsn,0,sizeof(int)*NS); wn=0;
 for(int q=0;q<n;q++)pre_n[q]=0;
 for(int q=0;q<n;q++)for(int y=0;y<2;y++){int t=d[q][y]; pre_q[t][pre_n[t]]=q; pre_y[t][pre_n[t]]=y; pre_n[t]++;}
 if(!rlen) add(0,2,SF); else { int prev=ictl0_q*6+ictl0_state; for(long i=0;i<rlen;i++){add(prev,rstk[i],SF+1+i);prev=SF+1+i;} add(prev,2,SF);}
 for(int c=0;c<NC;c++)for(int y=0;y<2;y++) add(c,y,M(c,y));
 while(wn){ wn--; int p=wk[3*wn],a=wk[3*wn+1],q=wk[3*wn+2];
  if(outn[p]>=OUTC){fprintf(stderr,"outc\n");exit(3);} outv[(size_t)p*OUTC+outn[p]++]=a*NS+q;
  if(a==3){ epsv[(size_t)q*OUTC+epsn[q]++]=p; for(int i=0;i<outn[q];i++){int e=outv[(size_t)q*OUTC+i];int aa=e/NS,qq=e%NS; if(aa!=3) add(p,aa,qq);} continue; }
  if(p>=NC){ for(int i=0;i<epsn[p];i++) add(epsv[(size_t)p*OUTC+i],a,q); continue; }
  int ql=p/6,f=p%6;
  if(a==2){ int m=M(p,0); add(m,2,q); for(int i=0;i<epsn[m];i++) add(epsv[(size_t)m*OUTC+i],2,q); continue; }
  if(Hl[f][a]) continue;
  int c=Wm[f][a],g=Nx[f][a];
  if(Mv[f][a]>0){ add(d[ql][c]*6+g,3,q); }
  else for(int i=0;i<pre_n[ql];i++){int qp=pre_q[ql][i],y=pre_y[ql][i]; int m=M(qp*6+g,y); add(m,c,q); for(int j=0;j<epsn[m];j++) add(epsv[(size_t)m*OUTC+j],c,q);}
 }
 /* live */
 static char live[4096]; memset(live,0,NS); live[SF]=1;
 for(int ch=1;ch;){ch=0;for(int x=0;x<NS;x++)if(!live[x])for(int i=0;i<outn[x];i++)if(live[outv[(size_t)x*OUTC+i]%NS]){live[x]=1;ch=1;break;}}
 for(int q=0;q<n;q++)for(int f=0;f<6;f++)for(int hb=0;hb<2;hb++){ if(!Hl[f][hb])continue; int p=q*6+f;
   for(int i=0;i<outn[p];i++){int e=outv[(size_t)p*OUTC+i];int a=e/NS,t=e%NS; if(!live[t])continue; if(a==hb||(a==2&&hb==0)) return 1;
     if(a==3) for(int j=0;j<outn[t];j++){int e2=outv[(size_t)t*OUTC+j]; if((e2/NS==hb||(e2/NS==2&&hb==0))&&live[e2%NS]) return 1;}}}
 return 0; }
static long long cnt,good; static int maxprint;
/* canonical BFS enumeration: fill transitions in order (0,0),(0,1),(1,0),...; a target may be any existing state or the next new one */
static int nused;
static void rec(int pos){
 if(pos==2*n){ if(nused!=n) return; cnt++; if(!run()){ good++; if(good<=maxprint){printf("NOHALT %d",n);for(int q=0;q<n;q++)printf(" %d %d",d[q][0],d[q][1]);printf("\n");fflush(stdout);} } return; }
 int q=pos/2,y=pos%2;
 if(q>=nused) return; /* state q not reached by earlier transitions: not BFS-canonical */
 if(pos==0){ d[0][0]=0; rec(1); return; }
 for(int t=0;t<=nused&&t<n;t++){ int was=nused; if(t==nused) nused++; d[q][y]=t; rec(pos+1); nused=was; }
}
int main(int argc,char**argv){ const char*s=argv[1]; int a=atoi(argv[2]),b=atoi(argv[3]); maxprint=argc>4?atoi(argv[4]):20;
 for(int f=0;f<6;f++)for(int bb=0;bb<2;bb++){const char*t=s+7*f+3*bb;if(t[0]=='-'){Hl[f][bb]=1;continue;}Wm[f][bb]=t[0]-'0';Mv[f][bb]=t[1]=='R'?1:-1;Nx[f][bb]=t[2]-'A';}
 long long T=getenv("START")?atoll(getenv("START")):0; unsigned char *lt=0; long llen=0; int st0=0; long p0=0;
 if(T){ long S=1L<<24; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S; int st=0;
   for(long long i=0;i<T;i++){int x=tp[p]; if(Hl[st][x]){printf("halts before START\n");return 1;} tp[p]=Wm[st][x];p+=Mv[st][x];st=Nx[st][x];if(p<lo)lo=p;if(p>hi)hi=p;}
   long aa=lo,bb2=hi; while(aa<p&&!tp[aa])aa++; while(bb2>p&&!tp[bb2])bb2--; llen=p-aa; lt=malloc(llen+1); memcpy(lt,tp+aa,llen);
   rlen=bb2-p+1; rstk=malloc(rlen); memcpy(rstk,tp+p,rlen); st0=st; free(tp); if(rlen>3000){printf("right part too long\n");return 2;} }
 int maxNS=3*6*b+1+(int)rlen; have=malloc((size_t)maxNS*4*maxNS); outv=malloc(sizeof(int)*(size_t)maxNS*4*maxNS); outn=malloc(4*maxNS);
 epsv=malloc(sizeof(int)*(size_t)maxNS*4*maxNS); epsn=malloc(4*maxNS); wcap=1<<16; wk=malloc(sizeof(int)*3*wcap);
 for(n=a;n<=b;n++){ cnt=good=0; nused=1;
   if(T){ /* initial left state depends on the DFA: handled by recomputing in run via ictl0_q; set by wrapper below */ }
   /* wrapper: for START, the initial left state is delta(0, left part); compute inside rec via hook */
   if(!T){ unsigned char z=0; extern void recT(int,unsigned char*,long,int); recT(0,&z,0,0); }
   else { /* enumerate, computing the left state per DFA */
     /* small trick: reuse rec but patch run() input through a global computed at the leaf */
     extern void recT(int,unsigned char*,long,int); recT(0,lt,llen,st0); }
   printf("n=%d dfas %lld nohalt %lld\n",n,cnt,good); fflush(stdout); }
 return 0; }
static unsigned char *g_lt; static long g_llen; static int g_st0;
static void recT2(int pos){
 if(pos==2*n){ if(nused!=n) return; cnt++; int q=0; for(long i=0;i<g_llen;i++) q=d[q][g_lt[i]]; ictl0_q=q; ictl0_state=g_st0;
   int r=run(); if(getenv("ALL")){printf("%s %d",r?"HALT":"NOHALT",n);for(int k=0;k<n;k++)printf(" %d %d",d[k][0],d[k][1]);printf("\n");}
   else if(!r){ good++; if(good<=maxprint){printf("NOHALT %d",n);for(int k=0;k<n;k++)printf(" %d %d",d[k][0],d[k][1]);printf("\n");fflush(stdout);} } if(!r&&getenv("ALL"))good++; return; }
 int q=pos/2,y=pos%2; if(q>=nused) return;
 if(pos==0){ d[0][0]=0; recT2(1); return; }
 for(int t=0;t<=nused&&t<n;t++){ int was=nused; if(t==nused) nused++; d[q][y]=t; recT2(pos+1); nused=was; }
}
void recT(int pos,unsigned char*lt,long llen,int st0){ g_lt=lt; g_llen=llen; g_st0=st0; recT2(pos); }
