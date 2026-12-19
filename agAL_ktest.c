/* agAL_ktest.c (agent AL, 2026-12-19): least K-testable over-approximation of the reachable set of the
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
#define HS (1<<22)
static char *tab[HS]; static int ntab=0; static char *list[1<<21]; static int nlist=0;
static unsigned hsh(const char*s){ unsigned h=2166136261u; for(int i=0;i<K;i++){ h^=(unsigned char)s[i]; h*=16777619u; } return h; }
static int find(const char*s){ unsigned h=hsh(s)&(HS-1); while(tab[h]){ if(!memcmp(tab[h],s,K)) return 1; h=(h+1)&(HS-1);} return 0; }
static int add(const char*s){ unsigned h=hsh(s)&(HS-1); while(tab[h]){ if(!memcmp(tab[h],s,K)) return 0; h=(h+1)&(HS-1);} char*c=malloc(K+1); memcpy(c,s,K); c[K]=0; tab[h]=c; list[nlist++]=c; return 1; }
static int ismode(char c){ return c>='A'&&c<='E'; }
static int added;
static void addword(const char*w,int n){ for(int i=0;i+1<n;i++) if(w[i]=='+'&&w[i+1]=='+'){ fprintf(stderr,"++ bug\n"); exit(3);} for(int i=0;i+K<=n;i++){ if(add(w+i)) added++; } }
/* ---- window and rules ---- */
#define MW 64
typedef struct { char l[MW]; int nl; char r[MW]; int nr; int m; } Win;  /* l[0]=l1 nearest */
static long halts=0; static long overflow=0;
static void emit(const Win*w){ if(w->m<0) return;
  char buf[3*MW]; int p=0; for(int i=w->nl-1;i>=0;i--) buf[p++]=w->l[i]; buf[p++]='A'+w->m; for(int i=0;i<w->nr;i++) buf[p++]=w->r[i];
  addword(buf,p);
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
static char bumpn(char c,int m){ int v; if(c=='^') v=m-1; else { int base= c=='z'?0: c=='P'?3: c=='a'?1:2; v=base+m; }
  if(v==0) return 'z'; return v%3==0?'P':v%3==1?'a':'b'; }
static void lbumpn(Win*w,int m){ if(lempty(w)) lpush(w,bumpn('^',m)); else w->l[0]=bumpn(w->l[0],m); }
static void out(Win w,int mode){ w.m=mode; emit(&w); }
/* set R top digit to d (d may be 1 -> unit, merged) */
static void rsetdigit(Win*w,int d){ if(d>DMAX){ overflow++; w->m=-1; return; } if(d==1){ rpop(w); rpush(w,'+'); return; } w->r[0]='0'+d; }
/* rbump: returns number of variants written into v[] */
static int rbump(Win w, Win*v){
  if(rempty(&w)){ rpush0(&w,'0'); v[0]=w; return 1; }
  if(w.r[0]=='+'){ Win x=w; x.r[0]='2'; Win y=w; rpush0(&y,'2'); v[0]=x; v[1]=y; return 2; } /* 1^1 -> 2 ; 1^(n>=2) -> 2 1^(n-1) */
  int d=w.r[0]-'0'; rsetdigit(&w,d+1); if(w.m<0) return 0; v[0]=w; return 1; }
static void halt(const Win*w){ halts++; if(halts<20) showwin(w,"HALT-WINDOW"); }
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
    d=w.r[0]-'0'; rsetdigit(&w,d-2); if(w.m<0) return; lpush(&w,'z'); out(w,1); return;
  case 2: /* C */
    if(lempty(&w)){ n=rbump(w,v); for(i=0;i<n;i++) out(v[i],3); return; }
    { char a=w.l[0];
      if(a=='a'){ halt(&w); return; }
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
      if(a=='P'){ w.l[0]='b'; out(w,2); return; }
      if(a=='b'){ w.l[0]='a'; out(w,2); return; }
      { Win x=w; x.l[0]='z'; out(x,2); x=w; x.l[0]='P'; out(x,2); return; }
    }
    if(lempty(&w)){ lpush(&w,'z'); out(w,0); return; }
    { char a=w.l[0];
      if(a=='b'){ halt(&w); return; }
      lpop(&w); rpush(&w,'0');
      if(a=='z'){ out(w,3); return; }
      if(a=='P'){ rpush(&w,'+'); out(w,3); return; }
      lbumpn(&w,1); { Win x=w; out(x,1); } rpush(&w,'+'); out(w,1); return; }
  case 4: /* E */
    if(rempty(&w)){ lbumpn(&w,1); out(w,0); return; }
    if(lempty(&w)){ n=rbump(w,v); for(i=0;i<n;i++) out(v[i],3); return; }
    { char a=w.l[0];
      if(a=='a'){ halt(&w); return; }
      lpop(&w); n=rbump(w,v);
      for(i=0;i<n;i++){ Win x=v[i];
        if(a=='z'){ lbumpn(&x,1); out(x,1); }
        else if(a=='P'){ lbumpn(&x,1); rpush(&x,'+'); out(x,1); }
        else { rpush(&x,'+'); out(x,3); } }
      return; }
  }
}
/* enumerate windows: word of length 2*H+1 with mode at center, all K-factors in S */
static int H; static char cur[3*MW]; static long nwin;
static void dfs(int pos){
  int n=2*H+1;
  if(pos==n){ /* build window */
    Win w; w.m=cur[H]-'A'; w.nl=H; w.nr=H; for(int i=0;i<H;i++){ w.l[i]=cur[H-1-i]; w.r[i]=cur[H+1+i]; }
    nwin++; apply(&w); return; }
  static const char *alph="^zPab+0234567:;<=>?@$ABCDE";
  for(const char*c=alph;*c;c++){
    char ch=*c;
    if(pos==H){ if(!ismode(ch)) continue; } else if(ismode(ch)) continue;
    if(pos<H && !(ch=='^'||ch=='z'||ch=='P'||ch=='a'||ch=='b')) continue;
    if(pos>H && !(ch=='+'||(ch>='0'&&ch<='0'+DMAX&&ch!='1')||ch=='$')) continue;
    cur[pos]=ch;
    if(pos+1>=K && !find(cur+pos+1-K)) continue;
    dfs(pos+1);
  }
}
int main(int c,char**v){
  K=atoi(v[1]); MACH=atoi(v[2]); if(c>3) DMAX=atoi(v[3]); if(c>4) PRINT=atoi(v[4]);
  H=K+2;
  char init[3*MW]; int p=0; for(int i=0;i<K+2;i++) init[p++]='^'; init[p++]='z'; init[p++]=(MACH==6)?'B':'A'; for(int i=0;i<K+2;i++) init[p++]='$';
  addword(init,p);
  for(int it=0;;it++){ added=0; nwin=0; dfs(0); fprintf(stderr,"iter %d: |S|=%d windows=%ld added=%d halts=%ld overflow=%ld\n",it,nlist,nwin,added,halts,overflow); if(halts||!added) break; if(nlist>1900000) { printf("TOO BIG\n"); return 1;} }
  printf("K=%d MACH=%d DMAX=%d |S|=%d halts=%ld overflow=%ld\n",K,MACH,DMAX,nlist,halts,overflow);
  if(PRINT) for(int i=0;i<nlist;i++) puts(list[i]);
  return halts?1:0;
}
