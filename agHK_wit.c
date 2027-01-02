/* agHK_wit.c (agent HK, 2027-01-02): explicit BFS over the same abstraction as agHK_pds.c, written independently.
 * Abstract configuration = (TM state, left summary, right stack as an explicit string, top = head cell; empty = blank).
 * Left summary = the last K left cells (blank-padded) + flag (the left word contains a 1).  A left move pops the last cell
 * and guesses every predecessor summary consistent with Lemma L ("00 after a 1" never occurs left of the head).
 * The right stack is bounded by WMAX cells (configurations that would exceed it are dropped: so this explores a subset).
 * Output: the number of configurations found, the first halting configuration (D reading 0) with its full path, and
 * (with DUMP=file) every configuration found, for the membership test of agHK_pds (mode M).
 * env TGT=1: stop at the first BCH2 start (B entered by A0, reading 1, its 1-run even and inside the window);
 * TGT=2: at the first A reading 0 1101 entered by F with the left window ending 1 0 1 0 1 (AGFM's R1A shape: a >= 2-pair AFP end).
 *   agHK_wit K WMAX [MAXCONF]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static const char*TAB="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
static int W[6][2],M[6][2],N[6][2];
static int K,WMAX,TGT;
typedef struct { uint8_t q, flag; uint16_t win; uint8_t len; uint8_t s[64]; int par; } Cf;
static Cf *cf; static long ncf=0, cap;
#define HS (1<<24)
static long *hs;
static uint64_t hcf(Cf*c){ uint64_t x=1469598103934665603ull; x^=c->q; x*=1099511628211ull; x^=c->flag; x*=1099511628211ull; x^=c->win; x*=1099511628211ull; x^=c->len; x*=1099511628211ull;
  for(int i=0;i<c->len;i++){ x^=c->s[i]; x*=1099511628211ull; } return x; }
static int eq(Cf*a,Cf*b){ return a->q==b->q&&a->flag==b->flag&&a->win==b->win&&a->len==b->len&&!memcmp(a->s,b->s,a->len); }
static long add(Cf*c){ /* normalise: drop trailing zeros of the stack (blank) */
  while(c->len && c->s[c->len-1]==0) c->len--;
  uint64_t h=hcf(c)&(HS-1); while(hs[h]>=0){ if(eq(&cf[hs[h]],c)) return -1; h=(h+1)&(HS-1); }
  if(ncf==cap) return -2; cf[ncf]=*c; hs[h]=ncf; return ncf++; }
/* valid(w,f): some left word without "00 after a 1" has last K cells w (blank padded) and contains a 1 iff f */
static int valid(int w,int f){ if(!f) return w==0; if(w==0) return K==1;
  int top=K-1; while(!((w>>top)&1)) top--; for(int j=top-1;j>=1;j--) if(!((w>>j)&1)&&!((w>>(j-1))&1)) return 0; return 1; }
static void show(long i){ Cf*c=&cf[i]; printf("  %c left=",'A'+c->q); if(!c->flag) printf("$"); else printf("..."); for(int j=K-1;j>=0;j--) putchar('0'+((c->win>>j)&1));
  printf(" |"); if(!c->len) printf(" $"); else { printf(" "); for(int j=0;j<c->len;j++) putchar('0'+c->s[j]); printf(" $"); } printf("\n"); }
static void path(long i){ if(i<0) return; path(cf[i].par); show(i); }
int main(int argc,char**argv){
  for(int q=0;q<6;q++) for(int a=0;a<2;a++){ const char*t=TAB+q*7+a*3; if(t[0]=='-'){ W[q][a]=-1; continue; } W[q][a]=t[0]-'0'; M[q][a]= t[1]=='R'?1:-1; N[q][a]=t[2]-'A'; }
  TGT= getenv("TGT")? atoi(getenv("TGT")) : 0;
  K=atoi(argv[1]); WMAX=atoi(argv[2]); cap= argc>3? atol(argv[3]) : 20000000; if(WMAX>64) WMAX=64;
  cf=malloc(sizeof(Cf)*cap); hs=malloc(sizeof(long)*HS); memset(hs,-1,sizeof(long)*HS);
  const char*dump=getenv("DUMP"); FILE*df= dump? fopen(dump,"w"):0;
  Cf c0; memset(&c0,0,sizeof c0); c0.q=0; c0.par=-1; add(&c0);
  long halt=-1, drop=0;
  for(long i=0;i<ncf && halt<0;i++){ Cf c=cf[i];
    if(df){ fprintf(df,"%d %d %d ",c.q,c.flag,c.win); for(int j=0;j<c.len;j++) fputc('0'+c.s[j],df); fputc('\n',df); }
    int a = c.len? c.s[0] : 0;
    if(W[c.q][a]<0){ if(!TGT){ halt=i; break; } }
    if(TGT==1 && c.q==1 && a==1 && c.par>=0 && cf[c.par].q==0){ /* BCH2 start: B entered by A0, reads 1, 1-run through the head even */
      int r=0; while(r<K && ((c.win>>r)&1)) r++; if(r<K && (r&1)){ halt=i; break; } }
    if(TGT==2 && c.q==0 && a==0 && K>=5 && (c.win&31)==21 && c.par>=0 && cf[c.par].q==5 && c.len>=5 && c.s[1]&&c.s[2]&&!c.s[3]&&c.s[4]){ halt=i; break; } /* A at a >=2-pair AFP end reading 0 1101 (R1A) */
    if(W[c.q][a]<0) continue;
    int w=W[c.q][a], mv=M[c.q][a], q2=N[c.q][a];
    if(mv>0){ /* pop the head cell, append w to the left word */
      if(!(c.win&1) && c.flag && !w) continue;          /* "00 after a 1" would appear: Lemma L, never reachable */
      Cf d=c; d.par=i; d.q=q2; if(d.len){ memmove(d.s,d.s+1,d.len-1); d.len--; }
      d.win=((c.win<<1)|w)&((1<<K)-1); d.flag=c.flag|w;
      if(add(&d)==-2){ printf("CAP\n"); break; }
    } else { /* write w, move left: the last left cell b goes on the stack; guess the predecessor summary */
      int b=c.win&1; if(c.len+1>WMAX){ drop++; continue; }
      for(int g=0;g<2;g++) for(int f=0;f<2;f++){
        int w2=(c.win>>1)|(g<<(K-1)); if((f|b)!=c.flag) continue; if(!valid(w2,f)) continue;
        if(!(w2&1) && f && !b) continue;                 /* appending b to it must not be dead */
        Cf d=c; d.par=i; d.q=q2; d.win=w2; d.flag=f;
        uint8_t ns[66]; ns[0]=b; ns[1]=w; int L=2; if(c.len){ memcpy(ns+2,c.s+1,c.len-1); L=c.len+1; }
        memcpy(d.s,ns,L); d.len=L;
        if(add(&d)==-2){ printf("CAP\n"); goto out; } } }
  }
  out:
  printf("K=%d WMAX=%d configurations %ld dropped(left moves at WMAX) %ld\n",K,WMAX,ncf,drop);
  if(halt>=0){ /* replay against the real TM from the blank tape: the first index where the abstract path leaves the real run */
    long idx[100000]; int n=0; for(long i=halt;i>=0 && n<100000;i=cf[i].par) idx[n++]=i;
    static unsigned char tp[1<<14]; long hh=1<<13; int q=0; long first=-1;
    for(int k=n-1;k>=0;k--){ Cf*c=&cf[idx[k]]; int win=0; for(int j=K;j>=1;j--) win=(win<<1)|tp[hh-j]; int f=0; for(long j=0;j<hh;j++) if(tp[j]){ f=1; break; }
      int ok = (c->q==q) && (c->win==win) && (c->flag==f); for(int j=0;j<c->len && ok;j++) if(c->s[j]!=tp[hh+j]) ok=0;
      for(long j=hh+c->len;j<(1<<14) && ok;j++) if(tp[j]) ok=0;
      if(!ok){ first=n-1-k; break; }
      int a=tp[hh]; if(W[q][a]<0) break; tp[hh]=W[q][a]; hh+=M[q][a]; q=N[q][a]; }
    if(first<0) printf("REPLAY: the path IS the real run (%d configurations)\n",n);
    else { printf("REPLAY: the path leaves the real run at configuration %ld of %d (0 = start); real left window then: ",first,n);
      for(int j=K;j>=1;j--) putchar('0'+tp[hh-j]); printf("\n"); } printf("%s witness:\n", TGT==0?"HALT":TGT==1?"BCH2":"R1A"); path(halt); }
  else printf("no halting configuration found within the bound\n");
  if(df) fclose(df);
  return 0;
}
