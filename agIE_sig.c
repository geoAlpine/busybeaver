/* agIE_sig.c (agent IE, 2027-01-02): F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC.
 * The digit-level signal of the h=010 eat (AGIB section 1.2) as an explicit finite transducer, and its closure.
 *
 * rho-model.  tau = 1011 + k aligned pairs (bits of c, MSB first, pair = bb) at cells u..z0-1.  The region right of z0 is
 * replaced by a rho-responder: the run starts with the head on z0-1 in D (the first crossing of z0 is <D), and every
 * right move across z0 in state X reads 1 there and comes straight back in state rho(X) (rho: E->A, C->A, B->D; other X
 * is an error).  The run stops at the first left move across u+4 (the left record of pair 1 is one <D).
 *
 *   agIE_sig sim K C            records (crossing lists) at the aligned boundaries u+4, u+6, ..., z0 in the rho-model
 *   agIE_sig cmp FILE           FILE lines "k c rec_0 ... rec_k" (expanded IBD records of the real simulator, '.' = none):
 *                               compares every boundary with the rho-model (exact strings, cells included)
 *   agIE_sig subst KMAX         for every k <= KMAX and every c: the rho-model records == the letter substitution T_b
 *                               (below) iterated over the bits, and every record is <D then (>X1 <rho(X)v) blocks
 *   agIE_sig runs L             exhaustive: max number of runs of w over {a,c} over all bit strings of length <= L
 *   agIE_sig cnt2 L             exhaustive: max over bit strings of the second-largest run count of w
 *   agIE_sig modes L [v]        exhaustive: the full-letter modes (AGIB notation X=E, Y=EB, B, C) over all bit strings <= L
 *   agIE_sig fullmodes K J      the full-letter modes of every reachable word, from the closed abstract set
 *   agIE_sig tiles K J NMAX     the modes' transitions (bit, mode, n) -> (mode', n') for n = 1..NMAX (TROW lines)
 *   env PLANT=1,2,3             planted errors: rho(C)=D / the s0 C-flip removed / the class image cut to one element
 *   agIE_sig abs K J CAP [v]    abstract closure over {a,c} (counts: exact 1..K-1, or >=K with residue mod 2^J)
 *   agIE_sig absck K J D        every concrete word of every bit string of length <= D abstracts into the closed set
 *
 * The substitution (derived from the box table with rho on the right, see AGIE section 2): letters = the states of the
 * right crossings, B, C, E.  State 11 (pair content): B->EB, E->EB, C->() and go to 10.  State 10: B->C, E->C, C->B and
 * go to 11.  T_1 starts in 11; T_0 emits E and starts in 10.  Identifying a = B = E and c = C:
 *   s0: a^n -> c^n, c^m -> a^ceil(m/2) (flip if m odd);  s1: a^n -> a^2n, c^m -> a^floor(m/2) (flip if m odd).
 * Every machine step is done here in C. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64;
static const int WT[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static const char*SN="ABCDEF";
static int PLANT=0;   /* env PLANT=1: rho(C)=D (wrong); 2: s0 C->B without the flip; 3: img() enumerates t = 0 only */
static int RHO(int x){ if(PLANT==1&&x==2) return 3; return x==4?0: x==2?0: x==1?3: -1; }
/* ---------- rho-model simulation ---------- */
typedef struct { char*s; long n,cap; } str;
static void sadd(str*r,char d,int st,int v){ if(r->n+4>r->cap){ r->cap=r->cap?2*r->cap:64; r->s=realloc(r->s,r->cap);} r->s[r->n++]=d; r->s[r->n++]=SN[st]; r->s[r->n++]='0'+v; r->s[r->n]=0; }
static str REC[80]; static int KK; static long simsteps;
/* returns 0 ok, 1 halt, 2 bad rho entry, 3 ends wrong, 4 step cap */
static int sim(int k,u64 c,long cap){ static unsigned char tp[256]; memset(tp,0,sizeof tp);
  tp[0]=1;tp[1]=0;tp[2]=1;tp[3]=1; for(int j=0;j<k;j++){ int b=(c>>(k-1-j))&1; tp[4+2*j]=b; tp[5+2*j]=b; }
  int z0=4+2*k; KK=k; for(int j=0;j<=k;j++){ REC[j].n=0; if(REC[j].s) REC[j].s[0]=0; }
  int H=z0-1,S=3; sadd(&REC[k],'<',3,tp[H]); long n=0; if(k==0){ simsteps=0; return 0; }   /* k = 0: the first crossing of z0 = u+4 is the end */
  for(;;){ if(++n>cap) return 4; int r=tp[H]; if(S==5&&r==0) return 1; int w=WT[S][r],mv=MV[S][r],ns=NX[S][r]; tp[H]=w; int nh=H+mv; S=ns;
    if(nh==z0){ sadd(&REC[k],'>',S,1); int b=RHO(S); if(b<0) return 2; S=b; sadd(&REC[k],'<',S,tp[H]); continue; }
    if(mv>0 && nh>=4 && ((nh-4)%2==0)){ sadd(&REC[(nh-4)/2],'>',S,tp[nh]); }
    if(mv<0 && H>=4 && ((H-4)%2==0)){ sadd(&REC[(H-4)/2],'<',S,tp[nh]); if(H==4){ simsteps=n; return S==3?0:3; } }
    H=nh; if(H<0||H>=z0){ return 3; } } }
static void cmd_sim(int k,u64 c){ int r=sim(k,c,1L<<40); printf("SIM k=%d c=%llu res=%d steps=%ld\n",k,c,r,simsteps); for(int j=0;j<=k;j++) printf(" b%d=%s\n",j,REC[j].n?REC[j].s:"."); }
static void cmd_cmp(const char*fn){ FILE*f=fopen(fn,"r"); if(!f){ printf("no file\n"); exit(2);} static char line[1<<24]; long ok=0,bad=0,nb=0;
  while(fgets(line,sizeof line,f)){ char*p=strtok(line," \n"); if(!p) continue; int k=atoi(p); u64 c=strtoull(strtok(NULL," \n"),0,10); int r=sim(k,c,1L<<40);
    int good=(r==0); for(int j=0;j<=k;j++){ char*t=strtok(NULL," \n"); if(!t){ good=0; break; } const char*m=REC[j].n?REC[j].s:"."; nb++; if(strcmp(t,m)){ good=0; if(bad<5) printf("MISMATCH k=%d c=%llu boundary %d: real %.80s model %.80s\n",k,c,j,t,m); } }
    if(!good&&r&&bad<5) printf("MODEL res=%d k=%d c=%llu\n",r,k,c); if(good) ok++; else bad++; }
  printf("CMP eats %ld agree, %ld disagree (%ld boundary records)\n",ok,bad,nb); }
/* ---------- letter substitution over {B,C,E} ---------- */
static char*subst_T(const char*w,int b){ size_t n=strlen(w); char*o=malloc(2*n+4); size_t k=0; int s=b?1:0; if(!b) o[k++]='E';
  for(size_t i=0;i<n;i++){ char x=w[i]; if(s==0){ if(x=='C'){ o[k++]='B'; if(PLANT!=2) s=1; } else o[k++]='C'; } else { if(x=='C') s=0; else { o[k++]='E'; o[k++]='B'; } } }
  o[k]=0; return o; }
static void cmd_subst(int KM){ long ok=0,bad=0;
  for(int k=0;k<=KM;k++) for(u64 c=0;c<(1ULL<<k);c++){ int r=sim(k,c,1L<<40); if(r){ bad++; if(bad<5) printf("sim res %d k=%d c=%llu\n",r,k,c); continue; }
    char*w=strdup(""); int g=1; for(int j=0;j<=k&&g;j++){ if(j>0){ char*v=subst_T(w,(c>>(k-j))&1); free(w); w=v; }
      /* record j = <D? then for each letter X: >X1 <rho(X)? */ str*R=&REC[j]; if(R->n<3||R->s[0]!='<'||R->s[1]!='D'){ g=0; break; }
      size_t L=strlen(w); if((long)(3+6*L)!=R->n){ g=0; break; }
      for(size_t i=0;i<L;i++){ const char*e=R->s+3+6*i; int X=strchr(SN,w[i])-SN; if(e[0]!='>'||e[1]!=w[i]||e[2]!='1'||e[3]!='<'||e[4]!=SN[RHO(X)]) { g=0; break; } } }
    if(g) ok++; else { bad++; if(bad<5) printf("SUBST mismatch k=%d c=%llu\n",k,c); } free(w); }
  printf("SUBST k<=%d: %ld agree, %ld disagree\n",KM,ok,bad); }
/* ---------- {a,c} run-length words ---------- */
#define MRC 256
typedef struct { int n; char l[MRC]; u64 c[MRC]; } W;
static void wpush(W*o,char l,u64 c){ if(!c) return; if(o->n&&o->l[o->n-1]==l) o->c[o->n-1]+=c; else { if(o->n>=MRC){ fprintf(stderr,"MRC\n"); exit(1);} o->l[o->n]=l; o->c[o->n]=c; o->n++; } }
static void wT(const W*w,int b,W*o){ o->n=0; int s; if(b) s=1; else { wpush(o,'a',1); s=0; }
  for(int i=0;i<w->n;i++){ u64 m=w->c[i]; if(w->l[i]=='a'){ if(s==0) wpush(o,'c',m); else wpush(o,'a',2*m); }
    else { if(s==0){ wpush(o,'a',(m+1)/2); if(m&1) s=1; } else { wpush(o,'a',m/2); if(m&1) s=0; } } } }
static int RL; static int best[80]; static char barg[80][80]; static char path[80];
static void dfs(const W*w,int d){ if(w->n>best[d]){ best[d]=w->n; memcpy(barg[d],path,d); barg[d][d]=0; } if(d==RL) return;
  for(int b=0;b<2;b++){ W o; wT(w,b,&o); path[d]='0'+b; dfs(&o,d+1); } }
/* ---------- abstract closure ---------- */
static u64 b2[80]; static char b2arg[80][80];
static void dfs2(const W*w,int d){ u64 m1=0,m2=0; for(int i=0;i<w->n;i++){ u64 x=w->c[i]; if(x>m1){ m2=m1; m1=x; } else if(x>m2) m2=x; }
  if(m2>b2[d]){ b2[d]=m2; memcpy(b2arg[d],path,d); b2arg[d][d]=0; } if(d==RL) return; for(int b=0;b<2;b++){ W o; wT(w,b,&o); path[d]='0'+b; dfs2(&o,d+1); } }

/* ---------- full-letter modes: words as runs of pieces over {E, Y=EB, B, C}; a mode = the piece letters and all counts
   but the last (AGIB's notion).  Output pieces: prefix E; s1: a^n -> Y^n; s0: a^n -> C^n; c^m -> B^(ceil or floor). */
typedef struct { int n; char l[64]; u64 c[64]; } P;
static void ppush(P*o,char l,u64 c){ if(!c) return; if(o->n&&o->l[o->n-1]==l){ o->c[o->n-1]+=c; return; }
  if(l=='B'&&o->n&&o->l[o->n-1]=='E'){ /* E + B = Y */ o->l[o->n-1]='Y'; if(c>1){ ppush(o,'B',c-1); } else { /* merge Y with a Y before it */ if(o->n>1&&o->l[o->n-2]=='Y'){ o->c[o->n-2]+=o->c[o->n-1]; o->n--; } } return; }
  if(o->n>=64){ fprintf(stderr,"P64\n"); exit(1);} o->l[o->n]=l; o->c[o->n]=c; o->n++; }
static void pT(const P*w,int b,P*o){ o->n=0; int s; if(b) s=1; else { ppush(o,'E',1); s=0; }
  for(int i=0;i<w->n;i++){ u64 m=w->c[i]; char l=w->l[i]; u64 na= l=='Y'?2*m:m; /* number of a-letters */
    if(l!='C'){ if(s==0) ppush(o,'C',na); else ppush(o,'Y',na); }
    else { if(s==0){ ppush(o,'B',(m+1)/2); if(m&1) s=1; } else { ppush(o,'B',m/2); if(m&1) s=0; } } } }
#define MH (1<<20)
static char*mkeys[MH]; static long nmk=0; static long mkuse[MH]; static int mkd[MH]; static int curd;
static void mode_add(const P*w){ char key[800]; int L=0; for(int i=0;i<w->n;i++){ char lt=w->l[i]=='E'?'X':w->l[i]; if(i<w->n-1) L+=sprintf(key+L,"%c%llu ",lt,w->c[i]); else L+=sprintf(key+L,"%c^n",lt); } key[L]=0;
  unsigned long h=5381; for(int i=0;i<L;i++) h=h*33+key[i]; h&=MH-1; while(mkeys[h]){ if(!strcmp(mkeys[h],key)){ mkuse[h]++; if(curd<mkd[h]) mkd[h]=curd; return; } h=(h+1)&(MH-1); } mkeys[h]=strdup(key); mkuse[h]=1; mkd[h]=curd; nmk++; }
static long mdepth_new[80];
static void mdfs(const P*w,int d){ curd=d; mode_add(w); if(d==RL) return; for(int b=0;b<2;b++){ P o; pT(w,b,&o); mdfs(&o,d+1); } }
static void cmd_modes(int L,int vb){ RL=L; P w; w.n=0; mdfs(&w,0); for(long i=0;i<MH;i++) if(mkeys[i]) mdepth_new[mkd[i]]++; printf("MODES depth<=%d: %ld distinct modes\n",L,nmk); for(int d=0;d<=L;d++) if(mdepth_new[d]) printf("  least depth %d: %ld\n",d,mdepth_new[d]);
  if(vb) for(long i=0;i<MH;i++) if(mkeys[i]) printf("  MODE %-24s least depth %d, %ld bit strings\n",mkeys[i],mkd[i],mkuse[i]); }
static int K,J,M;
#define BIG 1000
#define MR 40
typedef struct { int n; char l[MR]; int c[MR]; } A;
static int cls(long v){ return v<K? (int)v : BIG+(int)(v%M); }
static int isbig(int c){return c>=BIG;}
static long rep(int c,int t){ if(!isbig(c)) return t==0?c:-1; long r=c-BIG; long base=K+((r-K)%M+M)%M; return base+(long)M*t; }
static int csum(int x,int y){ if(!isbig(x)&&!isbig(y)) return cls(x+y); if(isbig(x)&&isbig(y)) return BIG+((x-BIG)+(y-BIG))%M; int s=isbig(x)?y:x,b=isbig(x)?x:y; return BIG+((b-BIG)+s)%M; }
static int cdbl(int x){ if(!isbig(x)) return cls(2L*x); return BIG+(2*(x-BIG))%M; }
/* all classes of (n+up)/2 for n in class x: n = base + M t, t = 0..2K+3 (the image residues repeat with period 2 in t, and
   the image is >= K from t = 2 on, so these t give every class the image meets) */
static int img(int x,int up,int*out){ int k=0; int T=isbig(x)&&PLANT!=3?2*K+4:1; for(int t=0;t<T;t++){ long n=rep(x,t); long v=(n+up)/2; int c=cls(v); int d=0; for(int i=0;i<k;i++) if(out[i]==c) d=1; if(!d) out[k++]=c; } return k; }
static int par(int x){ return isbig(x)?((x-BIG)%2):x%2; }
#define HS (1<<22)
static A*tab; static char*used; static long nst=0; static int maxruns=0,RUNCAP,overflow=0; static long*queue; static long qh=0,qt=0;
static unsigned long hsh(const A*a){ unsigned long h=1469598103934665603UL; for(int i=0;i<a->n;i++){ h=(h^a->l[i])*1099511628211UL; h=(h^a->c[i])*1099511628211UL; } return h^a->n; }
static int eq(const A*x,const A*y){ if(x->n!=y->n) return 0; for(int i=0;i<x->n;i++) if(x->l[i]!=y->l[i]||x->c[i]!=y->c[i]) return 0; return 1; }
static long find(const A*a){ unsigned long h=hsh(a)&(HS-1); while(used[h]){ if(eq(&tab[h],a)) return h; h=(h+1)&(HS-1); } return -1-(long)h; }
static void add(const A*a){ if(a->n>maxruns) maxruns=a->n; if(a->n>RUNCAP){ overflow=1; return; } long h=find(a); if(h>=0) return; h=-1-h; used[h]=1; tab[h]=*a; queue[qt++]=h; nst++; if(nst>HS/2){ printf("ABS too many states (not closed at this resolution)\n"); exit(1);} }
static void apush(A*o,char l,int c){ if(c==0) return; if(o->n&&o->l[o->n-1]==l) o->c[o->n-1]=csum(o->c[o->n-1],c); else { if(o->n>=MR){ overflow=1; return; } o->l[o->n]=l; o->c[o->n]=c; o->n++; } }
static const A*src;
static void arec(int i,int s,A o){ if(overflow) return; if(i==src->n){ add(&o); return; } char l=src->l[i]; int m=src->c[i];
  if(l=='a'){ A p=o; if(s==0) apush(&p,'c',m); else apush(&p,'a',cdbl(m)); arec(i+1,s,p); return; }
  int out[64]; int k=img(m,s==0?1:0,out); int ns=par(m)?1-s:s; for(int q=0;q<k;q++){ A p=o; apush(&p,'a',out[q]); arec(i+1,ns,p); } }
static void pra(const A*w){ for(int i=0;i<w->n;i++){ printf("%c",w->l[i]); if(!isbig(w->c[i])) printf("%d ",w->c[i]); else printf("[%d+%dN] ",K+((w->c[i]-BIG-K)%M+M)%M,M); } }
static int absrun(int vb){ tab=malloc(sizeof(A)*(long)HS); used=calloc(HS,1); queue=malloc(sizeof(long)*HS); A e; e.n=0; add(&e);
  while(qh<qt){ A w=tab[queue[qh++]]; for(int b=0;b<2;b++){ A o; o.n=0; int s; if(b) s=1; else { apush(&o,'a',1); s=0; } src=&w; arec(0,s,o);
      if(overflow){ printf("ABS run cap %d exceeded from ",RUNCAP); pra(&w); printf(" bit %d\n",b); return 1; } } }
  printf("ABS CLOSED K=%d J=%d: %ld abstract words, max runs %d\n",K,J,nst,maxruns);
  if(vb){ long hist[MR+1]={0}; for(long i=0;i<HS;i++) if(used[i]) hist[tab[i].n]++; for(int r=0;r<=maxruns;r++) printf("  runs %d: %ld abstract words\n",r,hist[r]);
    if(vb>1) for(long i=0;i<HS;i++) if(used[i]){ printf("  W "); pra(&tab[i]); printf("\n"); } } return 0; }
static long ckn=0,ckbad=0; static int CKD;
static void ckdfs(const W*w,int d){ A a; a.n=w->n; for(int i=0;i<w->n;i++){ a.l[i]=w->l[i]; a.c[i]=cls((long)w->c[i]); } ckn++; if(find(&a)<0){ ckbad++; }
  if(d==CKD) return; for(int b=0;b<2;b++){ W o; wT(w,b,&o); ckdfs(&o,d+1); } }

/* all full-letter modes, from the closed abstract set: every reachable word at depth d+1 is pT(b, w_d) where w_d's {a,c}
   abstraction is in the closed set; non-last counts of the closed set are all exact (checked), the last is enumerated
   through its class representatives t = 0..2K+3 (enough: the mode key depends on the last count only via the piece
   counts n, 2n, ceil/floor(n/2) being 0, 1 or more, and via the merges, all decided for n >= 4 by the class) */
static void cmd_fullmodes(void){ long nonlastbig=0;
  { P e; e.n=0; curd=0; mode_add(&e); }
  for(long h=0;h<HS;h++) if(used[h]){ A*a=&tab[h]; for(int i=0;i+1<a->n;i++) if(isbig(a->c[i])) nonlastbig++;
    int T= a->n&&isbig(a->c[a->n-1]) ? 2*K+4 : 1;
    for(int t=0;t<T;t++){ P w; w.n=0; for(int i=0;i<a->n;i++){ long v= i==a->n-1? rep(a->c[i],t) : a->c[i]; if(!isbig(a->c[i])) v=a->c[i]; w.l[w.n]= a->l[i]=='a'?'B':'C'; w.c[w.n]=v; w.n++; }
      for(int b=0;b<2;b++){ P o; pT(&w,b,&o); curd=1; mode_add(&o); } } }
  printf("FULLMODES from the closed set K=%d J=%d: %ld modes (non-last big counts in the closed set: %ld)\n",K,J,nmk,nonlastbig);
  for(long i=0;i<MH;i++) if(mkeys[i]) printf("  FMODE %s\n",mkeys[i]); }

/* the tile table of the full modes: for every mode (from the closed set) and bit, the output mode and last count for the
   last count n = 1..NMAX of the input (printed; affine fits are made from these rows) */
static void keyP(const char*key,u64 n,P*w){ w->n=0; const char*p=key; while(*p){ while(*p==' ') p++; if(!*p) break; char l=*p++; if(l=='X') l='E'; u64 c;
    if(*p=='^'){ c=n; p+=2; } else { c=strtoull(p,(char**)&p,10); } w->l[w->n]=l; w->c[w->n]=c; w->n++; } }
static void cmd_tiles(int NMAX){ char*keys[200]; int nk=0; for(long i=0;i<MH;i++) if(mkeys[i]) keys[nk++]=mkeys[i];
  for(int i=0;i<nk;i++) for(int b=0;b<2;b++) for(int n=1;n<=NMAX;n++){ P w; keyP(keys[i],n,&w); if(!strchr(keys[i],'^')&&n>1) break; P o; pT(&w,b,&o);
      char key[800]; int L=0; for(int j=0;j<o.n;j++){ char lt=o.l[j]=='E'?'X':o.l[j]; if(j<o.n-1) L+=sprintf(key+L,"%c%llu ",lt,o.c[j]); else L+=sprintf(key+L,"%c^n",lt); } key[L]=0;
      printf("TROW %d | %s | %d | %s | %llu\n",b,keys[i],n,key,o.n?o.c[o.n-1]:0ULL); } }
int main(int argc,char**argv){ setvbuf(stdout,0,_IONBF,0); if(getenv("PLANT")) PLANT=atoi(getenv("PLANT")); if(argc<2) return 2;
  if(!strcmp(argv[1],"sim")) cmd_sim(atoi(argv[2]),strtoull(argv[3],0,10));
  else if(!strcmp(argv[1],"cmp")) cmd_cmp(argv[2]);
  else if(!strcmp(argv[1],"subst")) cmd_subst(atoi(argv[2]));
  else if(!strcmp(argv[1],"runs")){ RL=atoi(argv[2]); W w; w.n=0; dfs(&w,0); for(int d=0;d<=RL;d++) printf("RUNS depth %d max %d e.g. %s\n",d,best[d],barg[d]); }
  else if(!strcmp(argv[1],"cnt2")){ RL=atoi(argv[2]); W w; w.n=0; dfs2(&w,0); for(int d=0;d<=RL;d++) printf("CNT2 depth %d max second-largest count %llu e.g. %s\n",d,b2[d],b2arg[d]); }
  else if(!strcmp(argv[1],"modes")) cmd_modes(atoi(argv[2]),argc>3);
  else if(!strcmp(argv[1],"fullmodes")){ K=atoi(argv[2]); J=atoi(argv[3]); M=1<<J; RUNCAP=MR-1; if(absrun(0)) return 1; cmd_fullmodes(); }
  else if(!strcmp(argv[1],"tiles")){ K=atoi(argv[2]); J=atoi(argv[3]); M=1<<J; RUNCAP=MR-1; if(absrun(0)) return 1; cmd_fullmodes(); cmd_tiles(atoi(argv[4])); }
  else if(!strcmp(argv[1],"abs")){ K=atoi(argv[2]); J=atoi(argv[3]); M=1<<J; RUNCAP=atoi(argv[4]); return absrun(argc>5?atoi(argv[5]):0); }
  else if(!strcmp(argv[1],"absck")){ K=atoi(argv[2]); J=atoi(argv[3]); M=1<<J; RUNCAP=MR-1; if(absrun(0)) return 1; CKD=atoi(argv[4]); W w; w.n=0; ckdfs(&w,0); printf("ABSCK depth<=%d: %ld concrete words, %ld outside the closed set\n",CKD,ckn,ckbad); }
  else return 2; return 0; }
