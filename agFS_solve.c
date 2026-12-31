/* agFS_solve.c (agent FS, 2027-01-01): closed-set (abstract-interpretation) search on the EVENT configurations of
 * M08 (AGFC), with the tape written as a word of counted run blocks.
 *
 * Machine F08 1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB.  Rules: those of agFC_m08.rule, as implemented in agFC_m08.c
 * (FLAGS 17: base rules + CK + CKM single steps), ported line by line to a cell accessor (see rule() below).
 *
 * Abstract configuration ("item"):  q in {A,B,C,F}, the head cell h, and on each side an outward list of at most K
 * ELEMENTS followed by a tail flag (BLANK: nothing but 0 beyond; OPEN: a continuation constrained by the gram set).
 *   element RUN(b,c)  = b^v               (a maximal run of the bit b)
 *   element REP(b,c)  = (b (1-b))^v       (v alternating pairs, read outward, starting with b)
 *   count code c: 1..N-1 exact (v = c);  N+r: v >= N and v = r (mod M).
 *   Elements on one side alternate: after RUN(b) the next element starts with 1-b, after REP(b) with b.
 * Gram set G_s (s = L, R): windows of GL consecutive abstract elements (END-padded).  Concretisation of an OPEN side
 * e_1..e_j: any outward sequence e_1..e_j e_{j+1}..e_m (then blank) whose windows starting at index >= j-GL+2 are all in G_s.
 *
 * One abstract step = for every concrete choice (count samples, tail pops) run ONE M08 rule on the materialised cells
 * (lazily: only as many elements as the rule touches), then cut back into elements, abstract the counts, and truncate
 * to K elements (pushing windows into G_s).  Elements never materialised are copied unchanged; the last GL-1 explicit
 * elements of an OPEN side are never materialised (so the windows stay true).
 * Count samples of a BIG class: every v = r (mod M) with N <= v < VMAX (VMAX = 3N+4M+8 by default; hand lemma S1 of the note).
 *
 *   agFS_solve N M K GL Q CK OUT [MAXITEMS]
 *     Q: alternating stretches of >= 2Q single-cell runs are written as one REP;  CK: 1 = use CK/CKM where they match
 *     OUT: file with the final set (items and grams) for agFS_check;  "-" for none.
 * Prints the number of items/grams, X08 hits (with the derivation chain of the first), and BCH2 (R1) hits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <stdint.h>
typedef unsigned char u8; typedef uint64_t u64; typedef uint32_t u32;

static int N=8, M=8, K=6, GL=2, Q=2, CKON=1, VMAX, MCAP=48, CKCAP=12, AFPCAP=6;
#define END 0xFF
#define EB(e) ((e)&1)
#define ET(e) (((e)>>1)&1)
#define EC(e) ((e)>>2)
static u8 mk(int b,int t,int c){ return (u8)((c<<2)|(t<<1)|b); }
static int alpha(long v){ return v<N? (int)v : N + (int)(v%M); }
static int firstv(int c){ int r=c-N; return N + ((r - N%M) % M + M) % M; }
static int nsb(u8 e){ return ET(e)? EB(e) : 1-EB(e); }   /* start bit of the next element */

/* ---------------- byte-string hash set ---------------- */
typedef struct { u8 *pool; u64 used, cap; u64 *off; u32 cnt, ocap; u32 *tab; u64 tcap; } BSet;
static u64 hsh(const u8*k,int n){ u64 h=1469598103934665603ull; for(int i=0;i<n;i++){ h^=k[i]; h*=1099511628211ull; } return h^(h>>29); }
static void bs_init(BSet*s){ memset(s,0,sizeof *s); s->cap=1<<20; s->pool=malloc(s->cap); s->ocap=1<<16; s->off=malloc(8*(u64)s->ocap); s->tcap=1<<17; s->tab=calloc(s->tcap,4); }
static int bs_eq(BSet*s,u32 id,const u8*k,int n){ u8*p=s->pool+s->off[id]; return p[0]==n && !memcmp(p+1,k,n); }
static void bs_grow(BSet*s){ u64 nc=s->tcap*2; u32*nt=calloc(nc,4); for(u64 i=0;i<s->tcap;i++) if(s->tab[i]){ u32 id=s->tab[i]-1; u8*p=s->pool+s->off[id]; u64 h=hsh(p+1,p[0])&(nc-1); while(nt[h]) h=(h+1)&(nc-1); nt[h]=id+1; } free(s->tab); s->tab=nt; s->tcap=nc; }
/* returns id; *isnew set */
static u32 bs_add(BSet*s,const u8*k,int n,int*isnew){
  u64 h=hsh(k,n)&(s->tcap-1);
  while(s->tab[h]){ u32 id=s->tab[h]-1; if(bs_eq(s,id,k,n)){ if(isnew)*isnew=0; return id; } h=(h+1)&(s->tcap-1); }
  if(s->used+n+1 > s->cap){ while(s->used+n+1 > s->cap) s->cap*=2; s->pool=realloc(s->pool,s->cap); if(!s->pool){fprintf(stderr,"oom\n");exit(9);} }
  if(s->cnt>=s->ocap){ s->ocap*=2; s->off=realloc(s->off,8*(u64)s->ocap); }
  u32 id=s->cnt++; s->off[id]=s->used; s->pool[s->used]=(u8)n; memcpy(s->pool+s->used+1,k,n); s->used+=n+1; s->tab[h]=id+1;
  if(isnew)*isnew=1; if((u64)s->cnt*2 > s->tcap) bs_grow(s); return id; }
static long bs_find(BSet*s,const u8*k,int n){ u64 h=hsh(k,n)&(s->tcap-1); while(s->tab[h]){ u32 id=s->tab[h]-1; if(bs_eq(s,id,k,n)) return id; h=(h+1)&(s->tcap-1);} return -1; }
static u8* bs_key(BSet*s,u32 id,int*n){ u8*p=s->pool+s->off[id]; *n=p[0]; return p+1; }

/* ---------------- dynamic int arrays ---------------- */
typedef struct { u32 *a; u32 n, cap; } Vec;
static void vpush(Vec*v,u32 x){ if(v->n>=v->cap){ v->cap=v->cap? v->cap*2:4; v->a=realloc(v->a,4*(u64)v->cap); } v->a[v->n++]=x; }

/* ---------------- global sets ---------------- */
static BSet items, grams[2], pref[2];
static Vec *pnext[2], *pdep[2]; static u32 pcap[2];
static u32 *parent; static u8 *prule; static u8 *inq; static u8 *xfl; static u32 icap;
static Vec work;
static u32 curitem;
enum { SA=0, SB=1, SC=2, SF=3 };
static const char *QN="ABCF";
enum { R_INIT, R_CWALK, R_ES, R_K, R_CDE, R_F0, R_FCH1, R_FCH2, R_AFP, R_A1, R_A0, R_B0Z, R_B0O, R_BCH1, R_BCH2, R_CK, R_CKM, R_X08, NR };
static const char *RN[NR]={"INIT","CWALK","ES","K","CDE","F0","FCH1","FCH2","AFP","A1","A0","B0Z","B0O","BCH1","BCH2","CK","CKM","X08"};
static u64 rcount[NR], npaths, ndead, ncap, nckabort;

static u32 prefix_id(int s,const u8*p){ int nw; u32 id=bs_add(&pref[s],p,GL-1,&nw);
  if(id>=pcap[s]){ u32 nc=pcap[s]? pcap[s]*2:1024; while(nc<=id) nc*=2; pnext[s]=realloc(pnext[s],sizeof(Vec)*nc); pdep[s]=realloc(pdep[s],sizeof(Vec)*nc);
    memset(pnext[s]+pcap[s],0,sizeof(Vec)*(nc-pcap[s])); memset(pdep[s]+pcap[s],0,sizeof(Vec)*(nc-pcap[s])); pcap[s]=nc; }
  return id; }
static void enqueue(u32 id){ if(!inq[id]){ inq[id]=1; vpush(&work,id); } }
/* pending grams (added after an item is fully enumerated, so that the oracle sees fixed option counts) */
static u8 (*pend)[9]; static int npend, pendcap;
static void addgram_pending(int s,const u8*w){ if(npend>=pendcap){ pendcap=pendcap? pendcap*2:65536; pend=realloc(pend,9*(size_t)pendcap); } pend[npend][0]=(u8)s; memcpy(pend[npend]+1,w,GL); npend++; }
static u64 newgrams;
static void flush_grams(void){
  for(int i=0;i<npend;i++){ int s=pend[i][0]; u8*w=pend[i]+1; int nw; bs_add(&grams[s],w,GL,&nw);
    if(nw){ newgrams++; u32 pid=prefix_id(s,w); vpush(&pnext[s][pid],w[GL-1]); Vec*d=&pdep[s][pid]; for(u32 j=0;j<d->n;j++) enqueue(d->a[j]); } }
  npend=0; }

/* ---------------- choice oracle ---------------- */
static int ovec[1024], onopt[1024], on, opos;
static jmp_buf jb;
enum { J_NEED0=1, J_NEED1=2, J_DEAD=3, J_CAP=4, J_CKAB=5 };
static int choose(int k){
  if(k<=0) longjmp(jb,J_DEAD);
  if(opos<on){ if(onopt[opos]!=k){ fprintf(stderr,"oracle mismatch at %d: %d vs %d\n",opos,onopt[opos],k); exit(3);} return ovec[opos++]; }
  if(on>=1024){ fprintf(stderr,"too many choices\n"); exit(4); }
  ovec[on]=0; onopt[on]=k; on++; opos++; return 0; }
static int onext(void){ while(on>0 && ovec[on-1]+1>=onopt[on-1]) on--; if(on==0) return 0; ovec[on-1]++; return 1; }

/* ---------------- step state ---------------- */
#define EMAX 256
#define CELLMAX 16384
static u8 el[2][EMAX]; static int ne[2], tl[2];   /* tl: 0 BLANK, 1 OPEN */
static int mm[2], val[2][EMAX], fullb[2];
static u8 cells[2][CELLMAX]; static int lenc[2], maxw[2];
static int hc, inck, ckoff;
static u8 Iq, Ih; static u8 IL[EMAX], IR[EMAX]; static int Iln, Irn, Ilt, Irt;

static void pop(int s){
  u8 pre[8]; for(int i=0;i<GL-1;i++) pre[i]=el[s][ne[s]-(GL-1)+i];
  u32 pid=prefix_id(s,pre); Vec*d=&pdep[s][pid]; if(!(d->n && d->a[d->n-1]==curitem)) vpush(d,curitem);
  Vec*nx=&pnext[s][pid]; int c=choose((int)nx->n); u8 x=(u8)nx->a[c];
  if(x==END) tl[s]=0; else { if(ne[s]>=EMAX-2) longjmp(jb,J_CAP); el[s][ne[s]++]=x; } }
static void matmore(int s){
  if(mm[s]>=MCAP) longjmp(jb,J_CAP);
  while(tl[s]==1 && ne[s] < mm[s]+GL) pop(s);
  if(mm[s] < ne[s]){ u8 e=el[s][mm[s]]; int c=EC(e); int v; if(c<N) v=c; else { int f=firstv(c); int ns=(VMAX-f+M-1)/M; v=f+M*choose(ns); }
    val[s][mm[s]]=v; mm[s]++; }
  else fullb[s]=1; }
static void build(int s){ int p=0;
  for(int i=0;i<mm[s];i++){ u8 e=el[s][i]; int b=EB(e), v=val[s][i];
    if(ET(e)==0){ if(p+v>=CELLMAX-4) longjmp(jb,J_CAP); for(int j=0;j<v;j++) cells[s][p++]=(u8)b; }
    else { if(p+2*v>=CELLMAX-4) longjmp(jb,J_CAP); for(int j=0;j<v;j++){ cells[s][p++]=(u8)b; cells[s][p++]=(u8)(1-b);} } }
  lenc[s]=p; maxw[s]=p; if(fullb[s]) memset(cells[s]+p,0,CELLMAX-p); }
static int get(long d){ if(d==0) return hc; int s=d<0?0:1; long i=d<0? -d-1 : d-1;
  if(i>=CELLMAX-4) longjmp(jb,J_CAP);
  if(fullb[s]){ if(i+1>maxw[s]) maxw[s]=(int)i+1; return cells[s][i]; }
  if(i<lenc[s]) return cells[s][i];
  longjmp(jb, s? J_NEED1:J_NEED0); }
static void set(long d,int v){ if(d==0){ hc=v; return; } int s=d<0?0:1; long i=d<0? -d-1 : d-1;
  if(i>=CELLMAX-4) longjmp(jb,J_CAP);
  if(fullb[s]){ cells[s][i]=(u8)v; if(i+1>maxw[s]) maxw[s]=(int)i+1; return; }
  if(i<lenc[s]-1 || (i==lenc[s]-1 && cells[s][i]==v)){ cells[s][i]=(u8)v; return; }
  longjmp(jb, s? J_NEED1:J_NEED0); }

/* one M08 rule (agFC_m08.c, FLAGS 17), on the accessor; returns rule id, sets *nst, *nh */
static int rule(int st,long*nh,int*nst){
  long h=0;
  switch(st){
  case SC:
    if(get(h)){ long k=h; while(get(k)) k--; *nh=k; *nst=SC; return R_CWALK; }
    if(CKON && !ckoff && get(h+1)&&get(h+2)&&get(h+3)&&get(h+4)){
      inck=1;
      long p=h-1; int n=0; while(get(p)&&get(p-1)&&get(p-2)&&get(p-3)){ n++; p-=4; }
      int Lok = (!get(p-3)&&get(p-2)&&!get(p-1)&&get(p));
      long q=h+5; int m=0; while(get(q)&&get(q+1)&&!get(q+2)&&get(q+3)){ m++; q+=4; }
      int Rok = (get(q)&&get(q+1)&&get(q+2)&&get(q+3));
      int Mok=0; long mp=0; int pk=0;
      if(!Lok && get(p)&&!get(p-1)&&get(p-2)&&get(p-3)&&!get(p-4)){ mp=p-5; while(get(mp)&&get(mp-1)&&get(mp-2)&&get(mp-3)){ pk++; mp-=4; }
        Mok = (!get(mp-3)&&get(mp-2)&&!get(mp-1)&&get(mp)); }
      inck=0;
      if(Mok&&Rok){
        long pp=h-1; for(int i=0;i<n;i++){ set(pp-1,0); set(pp-3,0); pp-=4; }
        pp=p-5; for(int i=0;i<pk;i++){ set(pp-1,0); set(pp-3,0); pp-=4; }
        set(pp-1,1); set(pp-3,1);
        long qq=h+5; for(int i=0;i<m;i++){ set(qq+2,1); qq+=4; } set(qq+2,0);
        *nh=h; *nst=SC; return R_CKM; }
      if(Lok&&Rok){
        long pp=h-1; for(int i=0;i<n;i++){ set(pp-1,0); set(pp-3,0); pp-=4; }
        set(pp-1,1); set(pp-3,1);
        long qq=h+5; for(int i=0;i<m;i++){ set(qq+2,1); qq+=4; } set(qq+2,0);
        *nh=h; *nst=SC; return R_CK; }
    }
    if(!get(h+1)) return R_X08;
    if(get(h+2)){ set(h,1); *nh=h+3; *nst=SF; return R_CDE; }
    if(get(h+3)){ set(h,1); *nh=h+2; *nst=SC; return R_ES; }
    set(h,1); *nh=h+3; *nst=SC; return R_K;
  case SF:
    if(!get(h)){ set(h,1); *nh=h+1; *nst=SA; return R_F0; }
    { long k=h; while(get(k)) k--; long L=h-k; for(long i=h;i>k;i-=2) set(i,0); *nh=k;
      if(L&1){ *nst=SB; return R_FCH1; } *nst=SF; return R_FCH2; }
  case SA:
    if(get(h)&&!get(h+1)){ while(get(h)&&!get(h+1)){ set(h,0); set(h+1,1); h+=2;
        /* partial sweep: stop at the A-event (a real TM configuration, AFP with fewer pairs) rather than pop the tail without end */
        if(!fullb[1] && h > lenc[1]-1 && mm[1]>=AFPCAP) break; }
      *nh=h; *nst=SA; return R_AFP; }
    if(get(h)){ set(h,0); *nh=h+1; *nst=SF; return R_A1; }
    set(h,1); *nh=h+1; *nst=SB; return R_A0;
  case SB:
    if(!get(h)){ int z=!get(h-1); set(h,1); *nh=h-1; *nst=SC; return z? R_B0Z:R_B0O; }
    { long k=h; while(get(k)) k--; long L=h-k; for(long i=h-1;i>k;i-=2) set(i,0); *nh=k;
      if(L&1){ *nst=SF; return R_BCH1; } *nst=SB; return R_BCH2; }
  }
  return -1; }

/* compress outward concrete cells c[0..len-1] into elements (appended to out) */
static int compress(const u8*c,int len,int strip,u8*out){
  if(strip) while(len>0 && c[len-1]==0) len--;
  int rb[CELLMAX], rv[CELLMAX], nr=0;
  for(int i=0;i<len;){ int j=i; while(j<len && c[j]==c[i]) j++; rb[nr]=c[i]; rv[nr]=j-i; nr++; i=j; }
  int no=0;
  for(int i=0;i<nr;){
    if(rv[i]==1){ int j=i; while(j<nr && rv[j]==1) j++; int s=j-i;
      if(s>=2*Q){ out[no++]=mk(rb[i],1,alpha(s/2)); if(s&1) out[no++]=mk(rb[j-1],0,1); }
      else for(int t=i;t<j;t++) out[no++]=mk(rb[t],0,1);
      i=j; }
    else { out[no++]=mk(rb[i],0,alpha(rv[i])); i++; }
    if(no>=EMAX-8) return -1; }
  return no; }


/* canonical form: maximal alternating stretches of single cells (RUN(.,1)) and REP elements are written as one REP
   (+ one single cell if odd), when they contain >= 2Q cells.  Counts: exact sums stay exact; a sum with one BIG part
   v >= N is BIG with the shifted residue (exact as a set); with two or more BIG parts it is over-approximated by BIG.
   The last `prot` elements are left untouched. */
static int canon(u8*E,int n,int prot){
  u8 out[EMAX+16]; int no=0; int lim=n-prot; if(lim<0) lim=0;
  for(int i=0;i<lim;){
    u8 e=E[i];
    if(!(ET(e)==1 || EC(e)==1)){ out[no++]=e; i++; continue; }
    int j=i; long ex=0; int nbig=0, rsum=0; long singles=0;
    while(j<lim && (ET(E[j])==1 || EC(E[j])==1)){ u8 f=E[j]; if(ET(f)==0) singles++; else { int c=EC(f); if(c<N) ex+=c; else { nbig++; rsum+=c-N; } } j++; }
    int b0=EB(e);
    long cells_ex = 2*ex + singles;   /* exact part of the cell count */
    if(nbig==0 && cells_ex < 2*Q){ for(int t=i;t<j;t++) out[no++]=E[t]; i=j; continue; }
    long k_ex = ex + singles/2; int odd = (int)(singles&1);
    int code = nbig==0? alpha(k_ex) : N + (int)((rsum + k_ex) % M);
    out[no++]=mk(b0,1,code);
    if(odd){ /* the last cell of the stretch: bit of the start if the cell count is odd */ out[no++]=mk(b0,0,1); }
    i=j; }
  for(int i=lim;i<n;i++) out[no++]=E[i];
  memcpy(E,out,no); return no; }
static u8 key[2*EMAX+16];
static int mkkey(int q,int h,const u8*L,int ln,int lt,const u8*R,int rn,int rt){
  int p=0; key[p++]=(u8)q; key[p++]=(u8)h; key[p++]=(u8)lt; key[p++]=(u8)ln; memcpy(key+p,L,ln); p+=ln; key[p++]=(u8)rt; key[p++]=(u8)rn; memcpy(key+p,R,rn); p+=rn; return p; }
static void decode(u32 id){ int n; u8*k=bs_key(&items,id,&n); Iq=k[0]; Ih=k[1]; Ilt=k[2]; Iln=k[3]; memcpy(IL,k+4,Iln); Irt=k[4+Iln]; Irn=k[5+Iln]; memcpy(IR,k+6+Iln,Irn); }

static u32 add_item(const u8*k,int n,u32 par,int r){
  int nw; u32 id=bs_add(&items,k,n,&nw);
  if(nw){ if(id>=icap){ u32 nc=icap*2; parent=realloc(parent,4*(u64)nc); prule=realloc(prule,nc); inq=realloc(inq,nc); memset(inq+icap,0,nc-icap); xfl=realloc(xfl,nc); memset(xfl+icap,0,nc-icap); icap=nc; }
    parent[id]=par; prule[id]=(u8)r; inq[id]=0; enqueue(id); }
  return id; }

/* truncate side list to K, adding windows; returns new length, updates *tail */
static int truncate_side(int s,u8*E,int n,int*tail){
  if(n<=K) return n;
  u8 seq[EMAX+16]; memcpy(seq,E,n); int blank=(*tail==0); int tot=n; if(blank) for(int i=0;i<GL-1;i++) seq[tot++]=END;
  int lastStart = blank? n-1 : n-GL;
  for(int i=K-GL+1;i<=lastStart;i++){ if(i<0) continue; addgram_pending(s,seq+i); }
  *tail=1; return K; }

static void print_side(FILE*f,const u8*E,int n,int tail,int left){
  /* print in tape order */
  if(left){ fprintf(f,"%s",tail?"..":"$"); for(int i=n-1;i>=0;i--){ u8 e=E[i]; int c=EC(e); char cs[40]; if(c<N) sprintf(cs,"%d",c); else sprintf(cs,">=%d~%d",N,c-N);
      if(ET(e)==0) fprintf(f," %d^%s",EB(e),cs); else fprintf(f," (%d%d)^%s",1-EB(e),EB(e),cs); } }
  else { for(int i=0;i<n;i++){ u8 e=E[i]; int c=EC(e); char cs[40]; if(c<N) sprintf(cs,"%d",c); else sprintf(cs,">=%d~%d",N,c-N);
      if(ET(e)==0) fprintf(f," %d^%s",EB(e),cs); else fprintf(f," (%d%d)^%s",EB(e),1-EB(e),cs); } fprintf(f," %s",tail?"..":"$"); } }
static void print_item(FILE*f,u32 id){ decode(id); fprintf(f,"#%u %c ",id,QN[Iq]); print_side(f,IL,Iln,Ilt,1); fprintf(f," [%d]",Ih); print_side(f,IR,Irn,Irt,0); fprintf(f,"\n"); }

static u32 firstX08=0xFFFFFFFF, firstBCH2=0xFFFFFFFF; static u64 nX08items, nBCH2items; static int STOPB;

static void process(u32 id){
  decode(id); curitem=id; u64 p0=npaths;
  on=0; int more=1;
  int sawX=0, sawB=0;
  while(more){
    opos=0; npaths++;
    memcpy(el[0],IL,Iln); ne[0]=Iln; tl[0]=Ilt; memcpy(el[1],IR,Irn); ne[1]=Irn; tl[1]=Irt;
    mm[0]=mm[1]=0; fullb[0]=fullb[1]=0; ckoff=0;
    int r=-1, nst=0; long nh=0; int ok=0;
    for(;;){
      build(0); build(1); hc=Ih; inck=0;
      int j=setjmp(jb);
      if(j==0){ r=rule(Iq,&nh,&nst); if(r!=R_X08) (void)get(nh);
        /* the old head cell joins side s' list: if side s' was not materialised, its front element must be (so the runs merge right) */
        int need=-1; if(r!=R_X08){ if(nh>0 && !fullb[0] && mm[0]==0) need=0; if(nh<0 && !fullb[1] && mm[1]==0) need=1; }
        if(need<0){ ok=1; break; }
        int jj=setjmp(jb); if(jj==0){ matmore(need); continue; } if(jj==J_DEAD){ ndead++; break; } ncap++; break; }
      if(j==J_DEAD){ ndead++; break; }
      if(j==J_CAP){ ncap++; fprintf(stderr,"CAP at item %u\n",id); print_item(stderr,id); break; }
      int s=(j==J_NEED1);
      if(inck && mm[s]>=CKCAP){ ckoff=1; nckabort++; continue; }
      int jj=setjmp(jb);
      if(jj==0){ matmore(s); continue; }
      if(jj==J_DEAD){ ndead++; break; }
      ncap++; fprintf(stderr,"CAP(mat) at item %u side %d mm %d ne %d\n",id,s,mm[s],ne[s]); print_item(stderr,id); exit(7);
    }
    if(ok){
      rcount[r]++;
      if(r==R_X08){ xfl[id]=1; if(!sawX){ sawX=1; nX08items++; if(firstX08==0xFFFFFFFF) firstX08=id; } }
      else {
        if(r==R_BCH2 && !sawB){ sawB=1; nBCH2items++; if(firstBCH2==0xFFFFFFFF) firstBCH2=id; }
        /* assemble the new configuration */
        int lenL = fullb[0]? maxw[0] : lenc[0], lenR = fullb[1]? maxw[1] : lenc[1];
        static u8 T[2*CELLMAX+4]; long o=lenL;   /* T[o+d] = cell at offset d */
        for(int i=0;i<lenL;i++) T[o-1-i]=cells[0][i]; T[o]=(u8)hc; for(int i=0;i<lenR;i++) T[o+1+i]=cells[1][i];
        static u8 cl[2*CELLMAX], cr[2*CELLMAX]; int ncl=0,ncr=0;
        for(long d=nh-1; d>=-lenL; d--) cl[ncl++]=T[o+d];
        for(long d=nh+1; d<=lenR; d++) cr[ncr++]=T[o+d];
        u8 EL[EMAX+8], ER[EMAX+8];
        int a=compress(cl,ncl,fullb[0],EL), b=compress(cr,ncr,fullb[1],ER);
        if(a<0||b<0){ ncap++; fprintf(stderr,"CAP(compress)\n"); }
        else {
          int lt=fullb[0]?0:tl[0], rt=fullb[1]?0:tl[1];
          if(!fullb[0]){ for(int i=mm[0];i<ne[0];i++) EL[a++]=el[0][i]; }
          if(!fullb[1]){ for(int i=mm[1];i<ne[1];i++) ER[b++]=el[1][i]; }
          if(a>EMAX||b>EMAX){ ncap++; }
          else {
            a=canon(EL,a,lt?GL-1:0); b=canon(ER,b,rt?GL-1:0);
            a=truncate_side(0,EL,a,&lt); b=truncate_side(1,ER,b,&rt);
            int n=mkkey(nst,T[o+nh],EL,a,lt,ER,b,rt);
            add_item(key,n,id,r);
          }
        }
      }
    }
    more=onext();
  }
  if(npaths-p0>200000) { fprintf(stderr,"many paths %llu at ",(unsigned long long)(npaths-p0)); print_item(stderr,id); }
  flush_grams();
}


static BSet realset; static int realon;
static u8 RT[1<<20]; 
static void real_run(u64 nev){
  /* concrete M08 run from INIT on a plain array; every event abstracted with compress + truncation (no grams) */
  long W=1<<20, h=W/2-1; memset(RT,0,W); RT[h+1]=1; RT[h+2]=1; int st=SC; long lo=h, hi=h+2;
  bs_init(&realset); realon=1;
  for(u64 ev=0; ev<nev; ev++){
    /* abstract */
    static u8 cl[1<<16], cr[1<<16]; int ncl=0,ncr=0;
    for(long i=h-1;i>=lo;i--) cl[ncl++]=RT[i]; for(long i=h+1;i<=hi;i++) cr[ncr++]=RT[i];
    if(ncl>=CELLMAX-8||ncr>=CELLMAX-8){ printf("real: tape too wide at %llu\n",(unsigned long long)ev); break; }
    u8 EL[EMAX+8],ER[EMAX+8]; int a=compress(cl,ncl,1,EL), b=compress(cr,ncr,1,ER); if(a<0||b<0) break;
    for(int ka=0;ka<=K && ka<=a;ka++) for(int kb=0;kb<=K && kb<=b;kb++){ if((ka<a && ka<K-2) || (kb<b && kb<K-2)) continue; int lt=ka<a, rt=kb<b; int n=mkkey(st,RT[h],EL,ka,lt,ER,kb,rt); bs_add(&realset,key,n,0); }
    /* one rule on the concrete tape */
    memcpy(cells[0],cl,ncl); memset(cells[0]+ncl,0,CELLMAX-ncl); memcpy(cells[1],cr,ncr); memset(cells[1]+ncr,0,CELLMAX-ncr);
    lenc[0]=maxw[0]=ncl; lenc[1]=maxw[1]=ncr; fullb[0]=fullb[1]=1; hc=RT[h]; ckoff=0; inck=0;
    long nh; int nst; int r; if(setjmp(jb)==0) r=rule(st,&nh,&nst); else { printf("real: cap\n"); break; }
    if(r==R_X08){ printf("real: X08!\n"); break; }
    for(int i=0;i<maxw[0];i++) RT[h-1-i]=cells[0][i]; RT[h]=(u8)hc; for(int i=0;i<maxw[1];i++) RT[h+1+i]=cells[1][i];
    if(h-maxw[0]<lo) lo=h-maxw[0]; if(h+maxw[1]>hi) hi=h+maxw[1];
    h+=nh; st=nst; if(h<lo) lo=h; if(h>hi) hi=h;
    while(lo<h && RT[lo]==0) lo++; while(hi>h && RT[hi]==0) hi--;
    if(lo<10||hi>W-10){ printf("real: edge\n"); break; }
  }
  printf("real items: %u\n",realset.cnt);
}
static int isreal(u32 id){ if(!realon) return 0; int n; u8*k=bs_key(&items,id,&n); return bs_find(&realset,k,n)>=0; }
static void chain(u32 id,int maxlen){
  u32 st[100000]; int n=0; while(id!=0xFFFFFFFF && n<100000){ st[n++]=id; if(id==0) break; id=parent[id]; }
  int from = n>maxlen? maxlen:n;
  printf("derivation (%d items, last %d shown, oldest first):\n",n,from);
  for(int i=from-1;i>=0;i--){ printf("  %-5s %s ", i==n-1? "start": RN[prule[st[i]]], isreal(st[i])?"R":"-"); print_item(stdout,st[i]); }
}

int main(int argc,char**argv){
  if(argc<8){ fprintf(stderr,"usage: agFS_solve N M K GL Q CK OUT [MAXITEMS] [VMAX]\n"); return 1; }
  N=atoi(argv[1]); M=atoi(argv[2]); K=atoi(argv[3]); GL=atoi(argv[4]); Q=atoi(argv[5]); CKON=atoi(argv[6]);
  const char*OUT=argv[7]; u64 MAXI = argc>8? strtoull(argv[8],0,10) : 20000000ull;
  VMAX = argc>9? atoi(argv[9]) : 0; if(VMAX<=0) VMAX=2*N+3*M+2; STOPB = argc>10? atoi(argv[10]) : 0; u64 REALN = argc>11? strtoull(argv[11],0,10):0;
  if(N+M>62||GL<2||GL>8||K<GL||K>40||N<3){ fprintf(stderr,"bad params\n"); return 1; }
  bs_init(&items); for(int s=0;s<2;s++){ bs_init(&grams[s]); bs_init(&pref[s]); }
  icap=1<<16; parent=malloc(4*(u64)icap); prule=malloc(icap); inq=calloc(icap,1); xfl=calloc(icap,1);
  /* INIT: A $|$ -> C $| 0 1 1 $  : C reads 0, left blank, right 1^2 then blank */
  u8 R0[1]={mk(1,0,alpha(2))}; int n=mkkey(SC,0,0,0,0,R0,1,0); add_item(key,n,0xFFFFFFFF,R_INIT);
  u64 done=0;
  if(REALN) real_run(REALN);
  u32 whead=0;
  while(work.n>whead){
    if(whead>=work.n) break; u32 id=work.a[whead++]; inq[id]=0; if(whead>(1u<<22) && whead*2>work.n){ memmove(work.a,work.a+whead,4*(u64)(work.n-whead)); work.n-=whead; whead=0; } process(id); done++;
    if((done&0xFFF)==0){ fprintf(stderr,"processed %llu items %u grams %u/%u work %u X08 %llu BCH2 %llu\n",(unsigned long long)done,items.cnt,grams[0].cnt,grams[1].cnt,work.n,(unsigned long long)nX08items,(unsigned long long)nBCH2items); }
    if(items.cnt>MAXI){ printf("STOP: item limit\n"); break; }
    if((STOPB==1 && (nBCH2items||nX08items)) || (STOPB==2 && nX08items)){ printf("STOP: first BCH2/X08\n"); break; }
  }
  printf("PARAMS N=%d M=%d K=%d GL=%d Q=%d CK=%d VMAX=%d\n",N,M,K,GL,Q,CKON,VMAX);
  printf("%s items=%u gramsL=%u gramsR=%u processed=%llu paths=%llu dead=%llu cap=%llu ckabort=%llu\n", work.n>whead? "UNFINISHED":"FIXPOINT",
    items.cnt,grams[0].cnt,grams[1].cnt,(unsigned long long)done,(unsigned long long)npaths,(unsigned long long)ndead,(unsigned long long)ncap,(unsigned long long)nckabort);
  printf("rules:"); for(int i=0;i<NR;i++) printf(" %s=%llu",RN[i],(unsigned long long)rcount[i]); printf("\n");
  printf("X08 items=%llu  BCH2(R1) items=%llu\n",(unsigned long long)nX08items,(unsigned long long)nBCH2items);
  if(firstX08!=0xFFFFFFFF){ printf("FIRST X08 item:\n"); chain(firstX08,60); }
  if(firstBCH2!=0xFFFFFFFF){ printf("FIRST BCH2 item:\n"); chain(firstBCH2,40); }
  if(strcmp(OUT,"-")){ FILE*f=fopen(OUT,"w"); fprintf(f,"AGFS 2 %d %d %d %d %d %d %d\n",N,M,K,GL,Q,CKON,VMAX);
    fprintf(f,"ITEMS %u\n",items.cnt); for(u32 i=0;i<items.cnt;i++){ int kn; u8*k=bs_key(&items,i,&kn); fprintf(f,"%d ", (inq[i]||xfl[i])?0:1); for(int j=0;j<kn;j++) fprintf(f,"%d%c",k[j],j+1<kn?' ':'\n'); }
    for(int s=0;s<2;s++){ fprintf(f,"GRAMS %d %u\n",s,grams[s].cnt); for(u32 i=0;i<grams[s].cnt;i++){ int kn; u8*k=bs_key(&grams[s],i,&kn); for(int j=0;j<kn;j++) fprintf(f,"%d%c",k[j],j+1<kn?' ':'\n'); } }
    fclose(f); }
  return 0;
}
