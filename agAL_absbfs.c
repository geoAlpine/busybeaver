/* agAL_absbfs.c (agent AL, 2026-12-19): EXACT BFS of the abstract token system (no K-factor approximation), words bounded by LMAX/RMAX.
 * Derived from agAL_ktest.c (same apply()).  Original header of agAL_ktest.c:
 * least K-testable over-approximation of the reachable set of the
 * stack system of #6/#7 (see agAL_b4.c), with L digits abstracted to the classes
 *   z (=0), P (>=3, =0 mod 3), 1 (=1 mod 3), 2 (=2 mod 3)  and R digits kept exactly (0..DMAX).
 * Word of a configuration:  ^^^ l_m .. l_1  M  r_1 .. r_n  $$$  (K-1 markers of padding each side).
 * S = set of allowed K-factors.  Fixpoint: for every window (K+3 letters each side of M) whose K-factors are
 * all in S, apply every stack rule that can fire (nondeterministic in the abstraction), add the K-factors of
 * the result.  Reports a halting window if one is reachable in the abstraction.
 *   ./_build/agAL_ktest K MACH [DMAX] [print]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int K, MACH, DMAX=12, PRINT=0;
/* letters: L side: 'z','P','1','2' -> we use 'z','P','a','b' to avoid clash with R digits; marker '^'
 * R side: '0'..'9',':',';'.. (digit d -> '0'+d) ; marker '$' ; modes 'A'..'E' */
#define HS (1<<24)
static char *q[1<<23]; static long qh=0,qt=0; static int PRIO=0; static long *bk[64]; static long bn[64], bcap[64]; static int prio_of(const char*w){ int m=0; const char*x=w; while(*x && !(*x>='A'&&*x<='E')) x++; if(*x) x++; for(;*x;x++){ if(*x>='0'&&*x<='0'+16&&*x!='+'){ int d=*x-'0'; if(d>m) m=d; } } return m; } static long par[1<<23]; static long curidx=-1;
static char *tab[HS]; static int ntab=0; static char *list[1<<21]; static int nlist=0;
static unsigned hsh(const char*s){ unsigned h=2166136261u; for(int i=0;s[i];i++){ h^=(unsigned char)s[i]; h*=16777619u; } return h; }

static int addw(const char*s,int n);
static void halt_target(long idx);
static int addw(const char*s,int n){ if(getenv("TARGET") && !strcmp(s,getenv("TARGET"))){ halt_target(curidx); } unsigned h=hsh(s)&(HS-1); while(tab[h]){ if(!strcmp(tab[h],s)) return 0; h=(h+1)&(HS-1);} char*c=strdup(s); tab[h]=c; if(qt>=(1<<23)){fprintf(stderr,"queue full\n"); exit(4);} par[qt]=curidx; q[qt]=c; if(PRIO){ int b=prio_of(c); if(bn[b]==bcap[b]){ bcap[b]=bcap[b]?2*bcap[b]:1024; bk[b]=realloc(bk[b],bcap[b]*sizeof(long)); } bk[b][bn[b]++]=qt; } qt++; return 1; }
static int ismode(char c){ return c>='A'&&c<='E'; }
static int added;
static void addword_unused(const char*w,int n){ (void)w;(void)n; } static void addword_x(const char*w,int n){ for(int i=0;i+1<n;i++) if(w[i]=='+'&&w[i+1]=='+'){ fprintf(stderr,"++ bug\n"); exit(3);} for(int i=0;i+K<=n;i++){ (void)w; } }
/* ---- window and rules ---- */
#define MW 96
typedef struct { char l[MW]; int nl; char r[MW]; int nr; int m; } Win;  /* l[0]=l1 nearest */
static long halts=0; static long overflow=0;
static int LMAX=10,RMAX=14; static long dropped=0;
static int addw(const char*buf,int p);
static void emit(const Win*w){ if(w->m<0) return;
  char buf[3*MW]; int p=0; for(int i=w->nl-1;i>=0;i--) buf[p++]=w->l[i]; buf[p++]='A'+w->m; for(int i=0;i<w->nr;i++) buf[p++]=w->r[i]; buf[p]=0;
  /* strip markers then re-add one each */
  int a=0; while(buf[a]=='^') a++; int b=p-1; while(buf[b]=='$') b--;
  char nb[3*MW]; int np=0; nb[np++]='^'; for(int i=a;i<=b;i++) nb[np++]=buf[i]; nb[np++]='$'; nb[np]=0;
  int nl=0,nr=0,side=0; for(int i=1;i<np-1;i++){ if(nb[i]>='A'&&nb[i]<='E'){side=1;continue;} if(side) nr++; else nl++; }
  if(nl>LMAX||nr>RMAX){ dropped++; return; }
  addw(nb,np);
}
static void showwin(const Win*w,const char*tag){ char buf[3*MW]; int p=0; for(int i=w->nl-1;i>=0;i--) buf[p++]=w->l[i]; buf[p++]='A'+w->m; for(int i=0;i<w->nr;i++) buf[p++]=w->r[i]; buf[p]=0; printf("%s %s\n",tag,buf); }
static int lempty(const Win*w){ return w->l[0]=='^'; }
static int rempty(const Win*w){ return w->r[0]=='$'; }
static void lpush(Win*w,char c){ memmove(w->l+1,w->l,w->nl); w->l[0]=c; w->nl++; }
static void rpush0(Win*w,char c){ memmove(w->r+1,w->r,w->nr); w->r[0]=c; w->nr++; }
static void rpush(Win*w,char c){ if(c=='+' && w->r[0]=='+') return; rpush0(w,c); }
static void lpop(Win*w){ memmove(w->l,w->l+1,w->nl-1); w->nl--; }
static void rpop(Win*w){ memmove(w->r,w->r+1,w->nr-1); w->nr--; }
/* class of a value after m>=1 bumps, from class c ('^' = empty stack: value m-1) */
static void halt_target(long i){ halts++; printf("TARGET reached\n"); int d=0; while(i>=0 && d<2000){ printf("   <- %s\n",q[i]); i=par[i]; d++; } }
/* refined classes: z=0, a=1, b=2 (exact); P>=3 =0, c>=4 =1, d>=5 =2 (mod 3) */
static char bumpn(char c,int m){ int v; if(c=='^') v=m-1; else { int base= c=='z'?0: c=='a'?1: c=='b'?2: c=='P'?3: c=='c'?4:5; v=base+m; }
  if(v==0) return 'z'; if(v==1) return 'a'; if(v==2) return 'b'; return v%3==0?'P':v%3==1?'c':'d'; }
static int is1(char c){ return c=='a'||c=='c'; } static int is2(char c){ return c=='b'||c=='d'; }
static void lbumpn(Win*w,int m){ if(lempty(w)) lpush(w,bumpn('^',m)); else w->l[0]=bumpn(w->l[0],m); }
static void out(Win w,int mode){ w.m=mode; emit(&w); }
/* set R top digit to d (d may be 1 -> unit, merged) */
static int BIGMODE=0;
static int isbig(char c){ return c>='U'&&c<='Z'; }
static void rsetdigit(Win*w,int d){ if(d>DMAX){ if(BIGMODE){ w->r[0]='U'+(d%6); return; } overflow++; w->m=-1; return; } if(d==1){ rpop(w); rpush(w,'+'); return; } w->r[0]='0'+d; }
/* rbump: returns number of variants written into v[] */
static int rbump(Win w, Win*v){
  if(rempty(&w)){ rpush0(&w,'0'); v[0]=w; return 1; }
  if(w.r[0]=='+'){ Win x=w; x.r[0]='2'; Win y=w; rpush0(&y,'2'); v[0]=x; v[1]=y; return 2; } /* 1^1 -> 2 ; 1^(n>=2) -> 2 1^(n-1) */
  if(isbig(w.r[0])){ w.r[0]='U'+((w.r[0]-'U'+1)%6); v[0]=w; return 1; }
  int d=w.r[0]-'0'; rsetdigit(&w,d+1); if(w.m<0) return 0; v[0]=w; return 1; }
static void halt(const Win*w){ halts++; if(halts<=3){ showwin(w,"HALT"); long i=curidx; int d=0; while(i>=0 && d<400){ printf("   <- %s\n",q[i]); i=par[i]; d++; } } }
static void apply(const Win*w0){
  Win w=*w0, v[2]; int d,n,i;
  switch(w.m){
  case 0: /* A */
    if(rempty(&w)){ lbumpn(&w,1); out(w,1); return; }
    if(w.r[0]=='0'){ rpop(&w); lbumpn(&w,2); out(w,2); return; }
    if(w.r[0]=='+'){
      if(w.r[1]=='$'){ rpop(&w); lbumpn(&w,2); out(w,4); /* n=1 */
        /* n>=2: n-1 A_one_cons (bump 3 each) then A_one_nil (bump 2) */ Win x=*w0; rpop(&x); lbumpn(&x,5); out(x,4); return; }
      rpop(&w); lbumpn(&w,3); out(w,0); return; }   /* whole run: 3n bumps, class as 3 bumps */
    d=w.r[0]-'0';
    if(d==2 && w.r[1]=='$'){ rpop(&w); lbumpn(&w,2); out(w,0); return; }
    if(d==2){ rpop(&w); n=rbump(w,v); for(i=0;i<n;i++){ lbumpn(&v[i],3); out(v[i],3);} return; }
    if(isbig(w.r[0])){ int r=w.r[0]-'U'; for(int e=DMAX-2;e<=DMAX+6;e++){ if(((e+3)%6)!=r) continue; if(e<=DMAX){ Win x=w; rsetdigit(&x,e); lbumpn(&x,3); out(x,1);} } { Win x=w; x.r[0]='U'+((r+3)%6); lbumpn(&x,3); out(x,1);} return; }
    rsetdigit(&w,d-3); if(w.m<0) return; lbumpn(&w,3); out(w,1); return;
  case 1: /* B */
    if(rempty(&w) && lempty(&w)){ out(w,2); return; }
    if(rempty(&w)){ rpush(&w,'0'); out(w,3); return; }
    if(w.r[0]=='0'){ rpop(&w); if(lempty(&w)){ out(w,3); return; } lpush(&w,'z'); out(w,0); return; }
    if(w.r[0]=='+'){
      /* n=1 */
      { Win x=w; rpop(&x);
        if(x.r[0]=='$'){ if(lempty(&x)) out(x,0); else { lpush(&x,'z'); out(x,1);} }
        else { n=rbump(x,v); for(i=0;i<n;i++){ lpush(&v[i],'z'); out(v[i],3);} } }
      /* n=2: 1::1::R -> D(z::L, 2::R) */
      { Win x=w; rpop(&x); rpush0(&x,'2'); lpush(&x,'z'); out(x,3); }
      /* n>=3 */
      { Win x=w; rpush0(&x,'2'); lpush(&x,'z'); out(x,3); }
      return; }
    if(isbig(w.r[0])){ int r=w.r[0]-'U'; for(int e=DMAX-1;e<=DMAX;e++){ if(((e+2)%6)!=r) continue; Win x=w; rsetdigit(&x,e); lpush(&x,'z'); out(x,1);} { Win x=w; x.r[0]='U'+((r+4)%6); lpush(&x,'z'); out(x,1);} return; }
    d=w.r[0]-'0'; rsetdigit(&w,d-2); if(w.m<0) return; lpush(&w,'z'); out(w,1); return;
  case 2: /* C */
    if(lempty(&w)){ n=rbump(w,v); for(i=0;i<n;i++) out(v[i],3); return; }
    { char a=w.l[0];
      if(is1(a)){ halt(&w); return; }
      lpop(&w); n=rbump(w,v);
      for(i=0;i<n;i++){ Win x=v[i];
        if(a=='z'){ lbumpn(&x,1); out(x,1); }
        else if(a=='P'){ lbumpn(&x,1); rpush(&x,'+'); out(x,1); }
        else { rpush(&x,'+'); out(x,3); } }
      return; }
  case 3: /* D */
    if(rempty(&w) && lempty(&w)){ out(w,4); return; }
    if(rempty(&w) && MACH==6){
      char a=w.l[0];
      if(a=='z'){ lpop(&w); out(w,1); return; }
      if(a=='P'){ Win x=w; x.l[0]='b'; out(x,2); x=w; x.l[0]='d'; out(x,2); return; }
      if(a=='b'){ w.l[0]='a'; out(w,2); return; }
      if(a=='d'){ w.l[0]='c'; out(w,2); return; }
      if(a=='a'){ w.l[0]='z'; out(w,2); return; }
      w.l[0]='P'; out(w,2); return;
    }
    if(lempty(&w)){ lpush(&w,'z'); out(w,0); return; }
    { char a=w.l[0];
      if(is2(a)){ halt(&w); return; }
      lpop(&w); rpush(&w,'0');
      if(a=='z'){ out(w,3); return; }
      if(a=='P'){ rpush(&w,'+'); out(w,3); return; }
      lbumpn(&w,1); if(a=='c') rpush(&w,'+'); out(w,1); return; }
  case 4: /* E */
    if(rempty(&w)){ lbumpn(&w,1); out(w,0); return; }
    if(lempty(&w)){ n=rbump(w,v); for(i=0;i<n;i++) out(v[i],3); return; }
    { char a=w.l[0];
      if(is1(a)){ halt(&w); return; }
      lpop(&w); n=rbump(w,v);
      for(i=0;i<n;i++){ Win x=v[i];
        if(a=='z'){ lbumpn(&x,1); out(x,1); }
        else if(a=='P'){ lbumpn(&x,1); rpush(&x,'+'); out(x,1); }
        else { rpush(&x,'+'); out(x,3); } }
      return; }
  }
}
int main(int c,char**v){
  MACH=atoi(v[1]); LMAX=atoi(v[2]); RMAX=atoi(v[3]); if(c>4) DMAX=atoi(v[4]); if(DMAX<0){ DMAX=-DMAX; BIGMODE=1; } K=1;
  if(getenv("START")) addw(getenv("START"),strlen(getenv("START"))); else addw(MACH==6?"^zB$":"^zA$",4);
  PRIO=getenv("PRIO")!=NULL;
  if(PRIO){ /* re-bucket the start */ bn[prio_of(q[0])]=0; int b=prio_of(q[0]); if(!bcap[b]){bcap[b]=1024; bk[b]=malloc(1024*sizeof(long));} bk[b][bn[b]++]=0; }
  long processed=0;
  while(halts<3){ long idx; if(PRIO){ int b=63; while(b>=0&&bn[b]==0) b--; if(b<0) break; idx=bk[b][--bn[b]]; } else { if(qh>=qt) break; idx=qh++; } processed++; if(processed>6000000) break; curidx=idx; char*w=q[idx]; Win x; int n=strlen(w); int mpos=0; while(!(w[mpos]>='A'&&w[mpos]<='E')) mpos++;
    x.m=w[mpos]-'A'; x.nl=0; for(int i=mpos-1;i>=0;i--) x.l[x.nl++]=w[i]; x.nr=0; for(int i=mpos+1;i<n;i++) x.r[x.nr++]=w[i];
    /* pad markers */ for(int t=0;t<4;t++){ x.l[x.nl++]='^'; x.r[x.nr++]='$'; }
    apply(&x); }
  printf("MACH=%d LMAX=%d RMAX=%d DMAX=%d states=%ld dropped=%ld halts=%ld overflow=%ld %s\n",MACH,LMAX,RMAX,DMAX,qt,dropped,halts,overflow, qh>=qt?"(exhausted)":"");
  if(c>5) for(long i=0;i<qt;i++) puts(q[i]);
  return 0; }
