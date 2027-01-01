/* agFX_check.c (agent FX, 2027-01-01): independent checker for a set written by agFX_solve (format "AGFX 3").
 *
 * It does NOT use the M08 rules or any code of agFX_solve.  It parses the TM string and runs plain TM steps.
 * gamma(item) is implemented again here from its definition (note AGFX §1.2):
 *   side = near blocks e_0..e_{n-1} (outward), then either the blank (BLANK) or a tail:
 *     t middle blocks m_1..m_t, t = mc exactly (mc < MC) or t >= MC, each m_i a code of the present set P,
 *     every code e not in the "many" set W used at most once (codes not in P never), alternation
 *     (start bit of m_1 = tb, start of m_{i+1} = next-start(m_i), start of f_0 = next-start(m_t) or tb if t = 0),
 *     then the far blocks f_0..f_{nf-1}, then the blank.
 *   block RUN(b,c) = b^v, REP(b,c) = (b,1-b)^v, v in class c (c < N: v = c; c = N + r: v >= N, v = r mod M).
 * The matcher is exact (a DFS over parses with a memo on (position, bit, t, used bound-1 codes)).
 *
 * For every claimed item I and SAMPLES random concrete configurations X in gamma(I), the TM is run from X; it must
 * run >= 1 step without halting and reach (within STEPMAX steps) a configuration in state A, B, C or F that lies in
 * gamma(I') for some item I' of the file.  Also (C0): the blank tape reaches gamma(set).
 * This is evidence (finitely many samples), not a proof.
 *
 *   agFX_check FILE [SAMPLES] [STEPMAX] [FIRST LAST] [TMSTRING]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef unsigned char u8; typedef uint64_t u64;
static const char *TMS="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
static int tw[6][2], tmv[6][2], tns[6][2];
static int N,M,K,FK,Q,MC;
static int blkbit(u8 e){ return e&1; } static int blkrep(u8 e){ return (e>>1)&1; } static int blkc(u8 e){ return e>>2; }
static int nextstart(u8 e){ return blkrep(e)? blkbit(e) : 1-blkbit(e); }
static int inclass(long v,int c){ if(c<N) return v==c; return v>=N && (v%M)==c-N; }
static int fv(int c){ int r=c-N; return N+((r-N%M)%M+M)%M; }

typedef struct { int n; u8 e[64]; int tail, tb, nf, mc; u8 far[8]; u64 P[2], Wm[2]; int nb1; u8 b1[64]; } SD;
typedef struct { int q, h, claimed; SD s[2]; } Item;
static Item *it; static long nit;
static int sinS(const u64*S,int e){ return (S[e>>6]>>(e&63))&1; }

/* ---------- exact matcher ---------- */
static const u8 *W; static long WL;
static int cellat(long p){ return p<WL? W[p] : 0; }
static int match_blk(u8 e,long p,long*ends,int maxe){ /* all end positions after one copy of e starting at p */
  int b=blkbit(e), c=blkc(e), ne=0;
  if(!blkrep(e)){ long q=p; while(q<WL && W[q]==b) q++; long l=q-p; if(b==0 && q>=WL) l=1000000;
    if(c<N){ if(c<=l && ne<maxe) ends[ne++]=p+c; }
    else { for(long v=fv(c); v<=l && v<=WL+2 && ne<maxe; v+=M) ends[ne++]=p+v; }
    return ne; }
  for(long v=1;;v++){ long q=p+2*(v-1); if(q>WL+2) break; if(cellat(q)!=b || cellat(q+1)!=1-b) break; if(inclass(v,c) && ne<maxe) ends[ne++]=p+2*v; }
  return ne; }
static int match_far(const SD*d,int j,long p){
  if(j==d->nf){ for(long q=p;q<WL;q++) if(W[q]) return 0; return 1; }
  long ends[64]; int ne=match_blk(d->far[j],p,ends,64); for(int i=0;i<ne;i++) if(match_far(d,j+1,ends[i])) return 1; return 0; }
/* memo: open hash on (p, bit, t, mask) */
#define MH (1<<16)
static u64 mkey[MH]; static u8 mval[MH]; static int mstamp[MH], stamp;
static int memo_get(u64 k,int*v){ unsigned h=(unsigned)((k*0x9E3779B97F4A7C15ull)>>48); for(int i=0;i<64;i++){ unsigned j=(h+i)&(MH-1); if(mstamp[j]!=stamp) return 0; if(mkey[j]==k){ *v=mval[j]; return 1; } } return 0; }
static void memo_put(u64 k,int v){ unsigned h=(unsigned)((k*0x9E3779B97F4A7C15ull)>>48); for(int i=0;i<64;i++){ unsigned j=(h+i)&(MH-1); if(mstamp[j]!=stamp || mkey[j]==k){ mstamp[j]=stamp; mkey[j]=k; mval[j]=(u8)v; return; } } }
static int match_mid(const SD*d,int bit,long p,int t,u64 used){
  if(p>WL+4) return 0;
  int tc= t<MC? t : MC; u64 k=(((u64)p*2+bit)*64+tc)*0x100000001ull ^ used*0x2545F4914F6CDD1Dull; int v;
  if(memo_get(k,&v)) return v;
  int ok=0;
  int tok = d->mc<MC? (t==d->mc) : (t>=MC);
  if(tok && d->nf>0 && blkbit(d->far[0])==bit && match_far(d,0,p)) ok=1;
  if(tok && d->nf==0){ for(long q=p;q<WL;q++) if(W[q]) goto nofar; ok=1; nofar:; }
  if(!ok && (d->mc==MC || t<d->mc))
    for(int e=0;e<128 && !ok;e++) if(sinS(d->P,e) && blkbit((u8)e)==bit){
      u64 nu=used; if(!sinS(d->Wm,e)){ int idx=-1; for(int z=0;z<d->nb1;z++) if(d->b1[z]==e) idx=z; if(idx<0) continue; if(used>>idx&1) continue; nu|=1ull<<idx; }
      long ends[64]; int ne=match_blk((u8)e,p,ends,64);
      for(int i=0;i<ne && !ok;i++) if(ends[i]>p && match_mid(d,nextstart((u8)e),ends[i],t+1>MC+70? MC+70 : t+1,nu)) ok=1; }
  memo_put(k,ok); return ok; }
static int match_near(const SD*d,int i,long p){
  if(i==d->n){ if(!d->tail){ for(long q=p;q<WL;q++) if(W[q]) return 0; return 1; }
    stamp++; return match_mid(d,d->tb,p,0,0); }
  long ends[64]; int ne=match_blk(d->e[i],p,ends,64); for(int j=0;j<ne;j++) if(match_near(d,i+1,ends[j])) return 1; return 0; }
static int side_in(const SD*d,const u8*w,long len){ W=w; WL=len; while(WL>0 && !W[WL-1]) WL--; return match_near(d,0,0); }

/* ---------- index: bucket by (q, h, first-run descriptor of each side) ---------- */
static int desc_item(const SD*d){ if(d->n==0) return d->tail? 255 : 254; u8 e=d->e[0]; return blkrep(e)? (blkbit(e)<<6)|1 : (blkbit(e)<<6)|blkc(e); }
static int desc_word(const u8*w,long len){ while(len>0&&!w[len-1]) len--; if(len==0) return 254; int b=w[0]; long l=0; while(l<len&&w[l]==b) l++;
  int c= l<N? (int)l : N+(int)(l%M); return (b<<6)|c; }
#define HB (1<<20)
static long *bhead, *bnext;
static unsigned bh(int q,int h,int a,int b){ return (unsigned)((((q*2+h)*256+a)*256+b)*2654435761u)>>12 & (HB-1); }
static int bmatch(long i,int q,int h,int a,int b){ Item*x=&it[i]; return x->q==q && x->h==h && desc_item(&x->s[0])==a && desc_item(&x->s[1])==b; }
static long ntests;
static int in_set(int q,int h,const u8*wl,long ll,const u8*wr,long lr){
  int a=desc_word(wl,ll), b=desc_word(wr,lr); int A[3]={a,255,(a&64)|1}, B[3]={b,255,(b&64)|1};
  for(int x=0;x<3;x++) for(int y=0;y<3;y++){ if((x==2&&A[2]==A[0])||(y==2&&B[2]==B[0])) continue; unsigned k=bh(q,h,A[x],B[y]);
    for(long i=bhead[k]; i>=0; i=bnext[i]) if(bmatch(i,q,h,A[x],B[y])){ ntests++; if(side_in(&it[i].s[0],wl,ll) && side_in(&it[i].s[1],wr,lr)) return 1; } }
  return 0; }

/* ---------- concrete sampling from gamma ---------- */
static u64 rs=88172645463325252ull; static u64 rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return rs; }
static int KS=3;
static long sval(int c){ if(c<N) return c; return fv(c)+M*(long)(rnd()%KS); }
static long emit(u8 e,u8*o,long p,long cap){ long v=sval(blkc(e)); int b=blkbit(e);
  if(!blkrep(e)){ for(long i=0;i<v && p<cap;i++) o[p++]=(u8)b; } else for(long i=0;i<v && p+1<cap;i++){ o[p++]=(u8)b; o[p++]=(u8)(1-b);} return p; }
static long sample_side(const SD*d,u8*o,long cap){
  long p=0; for(int i=0;i<d->n;i++) p=emit(d->e[i],o,p,cap);
  if(!d->tail) return p;
  for(int tries=0;tries<50;tries++){
    int t= d->mc<MC? d->mc : MC+(int)(rnd()%3); u8 seq[80]; int bit=d->tb, ok=1; u64 used=0;
    for(int k=0;k<t && ok;k++){ int opts[128], no=0;
      for(int e=0;e<128;e++) if(sinS(d->P,e) && blkbit((u8)e)==bit){ if(!sinS(d->Wm,e)){ int idx=-1; for(int z=0;z<d->nb1;z++) if(d->b1[z]==e) idx=z; if(idx<0||(used>>idx&1)) continue; } opts[no++]=e; }
      if(!no){ ok=0; break; } u8 e=(u8)opts[rnd()%no]; seq[k]=e; bit=nextstart(e);
      if(!sinS(d->Wm,e)) for(int z=0;z<d->nb1;z++) if(d->b1[z]==e) used|=1ull<<z; }
    if(!ok) continue; if(d->nf>0 && bit!=blkbit(d->far[0])) continue;
    for(int k=0;k<t;k++) p=emit(seq[k],o,p,cap);
    for(int j=0;j<d->nf;j++) p=emit(d->far[j],o,p,cap);
    return p; }
  return -1; }

#define TW 400000
static u8 T[TW];
int main(int argc,char**argv){
  if(argc<2){ fprintf(stderr,"usage: agFX_check FILE [SAMPLES] [STEPMAX] [FIRST LAST] [TMSTRING]\n"); return 1; }
  setvbuf(stdout,0,_IOLBF,0);
  int SAMPLES=argc>2? atoi(argv[2]):8; long STEPMAX=argc>3? atol(argv[3]):20000; long FIRST=argc>4? atol(argv[4]):0, LAST=argc>5? atol(argv[5]):-1; if(argc>6) TMS=argv[6];
  for(int s=0;s<6;s++) for(int r=0;r<2;r++){ const char*p=TMS+7*s+3*r; if(p[0]=='-'){ tns[s][r]=-1; continue; } tw[s][r]=p[0]-'0'; tmv[s][r]= p[1]=='R'?1:-1; tns[s][r]=p[2]-'A'; }
  FILE*f=fopen(argv[1],"r"); if(!f){ perror("open"); return 1; }
  if(fscanf(f,"AGFX 3 %d %d %d %d %d %d ITEMS %ld",&N,&M,&K,&FK,&Q,&MC,&nit)!=7){ fprintf(stderr,"bad header\n"); return 1; }
  it=calloc(nit,sizeof(Item)); bhead=malloc(sizeof(long)*HB); for(long i=0;i<HB;i++) bhead[i]=-1; bnext=malloc(sizeof(long)*nit);
  for(long i=0;i<nit;i++){ int cl,kn; if(fscanf(f,"%d %d",&cl,&kn)!=2){ fprintf(stderr,"bad item %ld\n",i); return 1; } int k[600]; for(int j=0;j<kn;j++) if(fscanf(f,"%d",&k[j])!=1) return 1;
    u64 S[8]; for(int j=0;j<8;j++) if(fscanf(f,"%llx",(unsigned long long*)&S[j])!=1) return 1;
    Item*x=&it[i]; x->claimed=cl; x->q=k[0]; x->h=k[1]; int p=2;
    for(int s=0;s<2;s++){ SD*d=&x->s[s]; d->n=k[p++]; for(int j=0;j<d->n;j++) d->e[j]=(u8)k[p++]; int t=k[p++]; d->tail= t?1:0; d->tb= t? ((t-1)>>1)&1 : 0; d->mc= t? (t-1)>>2 : 0; d->nf=0;
      if(d->tail){ d->nf=k[p++]; for(int j=0;j<d->nf;j++) d->far[j]=(u8)k[p++]; }
      d->P[0]=S[4*s]; d->P[1]=S[4*s+1]; d->Wm[0]=S[4*s+2]; d->Wm[1]=S[4*s+3]; d->nb1=0;
      for(int e=0;e<128;e++) if(sinS(d->P,e) && !sinS(d->Wm,e)){ if(d->nb1>=64){ fprintf(stderr,"too many bound-1 codes\n"); return 1; } d->b1[d->nb1++]=(u8)e; } }
    unsigned b=bh(x->q,x->h,desc_item(&x->s[0]),desc_item(&x->s[1])); bnext[i]=bhead[b]; bhead[b]=i; }
  fclose(f);
  static const int ev[6]={0,1,2,-1,-1,3};   /* TM state -> item state code (A0 B1 C2 F3) */
  static u8 wl[TW], wr[TW];
  /* (C0) */
  { memset(T,0,TW); long h=TW/2; int s=0, ok=0; long t;
    for(t=0;t<100000;t++){ if(t>0 && ev[s]>=0){ long ll=0, lr=0; for(long i=h-1;i>=h-300;i--) wl[ll++]=T[i]; for(long i=h+1;i<=h+300;i++) wr[lr++]=T[i];
        if(in_set(ev[s],T[h],wl,ll,wr,lr)){ ok=1; break; } }
      int c=T[h]; if(tns[s][c]<0) break; int w=tw[s][c], m=tmv[s][c], n=tns[s][c]; T[h]=(u8)w; h+=m; s=n; }
    printf("C0 %s (t=%ld)\n", ok?"OK":"FAIL", t); }
  long claimed=0, rejected=0, paths=0, badpaths=0, halts=0, timeouts=0, skipped=0;
  if(LAST<0||LAST>=nit) LAST=nit-1;
  for(long i=FIRST;i<=LAST;i++){ if(!it[i].claimed) continue; claimed++; int bad=0; if((claimed&1023)==0) fprintf(stderr,"item %ld claimed %ld rejected %ld tests %ld\n",i,claimed,rejected,ntests);
    for(int smp=0;smp<SAMPLES;smp++){
      static u8 L[50000], R[50000]; long nl=sample_side(&it[i].s[0],L,50000), nr=sample_side(&it[i].s[1],R,50000);
      if(nl<0||nr<0){ skipped++; continue; }
      memset(T,0,TW); long h=TW/2; for(long j=0;j<nl;j++) T[h-1-j]=L[j]; T[h]=(u8)it[i].h; for(long j=0;j<nr;j++) T[h+1+j]=R[j];
      long lo=h-nl-2, hi=h+nr+2; int s= it[i].q==3? 5 : it[i].q; paths++;
      int res=0; /* 1 hit, 2 halt, 3 no hit */
      for(long t=0;t<STEPMAX;t++){
        int c=T[h]; if(tns[s][c]<0){ res=2; break; } int w=tw[s][c], m=tmv[s][c], n=tns[s][c]; T[h]=(u8)w; h+=m; s=n; if(h<lo) lo=h; if(h>hi) hi=h;
        if(h<10||h>TW-10){ res=3; break; }
        if(ev[s]>=0){ long ll=0, lr=0; for(long j=h-1;j>=lo;j--) wl[ll++]=T[j]; for(long j=h+1;j<=hi;j++) wr[lr++]=T[j];
          if(in_set(ev[s],T[h],wl,ll,wr,lr)){ res=1; break; } } }
      if(res==0) res=3;
      if(res!=1){ badpaths++; if(res==2) halts++; else timeouts++; if(!bad){ bad=1; rejected++; if(rejected<=5) printf("REJECT item %ld (%s) sample %d\n",i,res==2?"halt":"no hit",smp); } } } }
  printf("claimed=%ld rejected=%ld paths=%ld badpaths=%ld (halt %ld, no hit %ld) skipped=%ld tests=%ld\n",claimed,rejected,paths,badpaths,halts,timeouts,skipped,ntests);
  return 0; }
