/* agEX_mc.c (agent EX, 2026-12-31): the rule machine Ms for #13.  NO Turing-machine table and no TM step inside.
 * Ms holds a cell array and the head (always in state E).  At each step it picks the first rule of agEX_rules.rule whose
 * left-hand side P matches the cells around the head (variables = the maximal match) and replaces the window by Q.
 *   E reads 0:  RB / RB0 (everything right of the head blank), SR0/SR1 (E | 01^n x), ZR0/ZR1 (E | 0 0 1 01^n x),
 *               ZZR0/ZZR1 (E | 0 0 0 1 01^n x)
 *   E reads 1:  LEND (everything left blank), DLEND (E $ 1 | 1), SL (E 10^n | 1, n>=1 maximal), DL (E 01^n | 1, n>=1 maximal),
 *               ZL0 (E 1 1 1 | 1), ZG (E 0 1 1 | 1 1)
 * Nothing else.  If no rule matches, Ms is STUCK (prints the window and exits 2).  A visit ends with LEND or DLEND:
 * the head is then E on a new leftmost cell reading 0 (an E record).  It starts from INIT's Q (E $ | 0 1 0 1 $).
 * usage: agEX_mc VISITS MODE   MODE 0: hash per record, 1: tape per record, 2: rule word per visit, 3: nothing (counts only) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N (1L<<27)
static unsigned char *tp; static long lo, hi, h;
static char word[1<<20]; static int wl;
enum {SR0,SR1,ZR0,ZR1,ZZR0,ZZR1,RB,RB0,LEND,DLEND,SL,DL,ZL0,ZG,NR};
static const char*nm[NR]={"SR0","SR1","ZR0","ZR1","ZZR0","ZZR1","RB","RB0","LEND","DLEND","SL","DL","ZL0","ZG"};
static long st[NR]; static int wmode;
static void rec(int r, long n){ st[r]++; if(wmode&&wl<(1<<20)-40) wl+=sprintf(word+wl," %s%ld",nm[r],n); }
static inline int c(long x){ return tp[x]; }
static inline void wr(long x,int v){ tp[x]=v; if(x<lo)lo=x; if(x>hi)hi=x; }
static void put(long p,const char*q){ for(int i=0;q[i];i++) wr(p+i,q[i]-'0'); }
static long last1(void){ long x=hi; while(x>=lo&&!tp[x])x--; return x; }
static long visit;
static void stuck(const char*why){ printf("STUCK %s at visit %ld h-lo=%ld: ",why,visit,h-lo); for(long x=h-40;x<=h+40;x++){ if(x==h)putchar('['); putchar(x<lo||x>hi?'.':'0'+tp[x]); if(x==h)putchar(']'); } putchar('\n');
  fprintf(stderr,"rule counts:"); for(int i=0;i<NR;i++) fprintf(stderr," %s=%ld",nm[i],st[i]); fprintf(stderr,"\n"); exit(2); }
static long sr(void){ long n=0; while(c(h)==0&&c(h+1)==1){ wr(h,1); wr(h+1,0); h+=2; n++; } return n; }  /* E | 01^n -> E 10^n | */
int main(int argc,char**argv){
  long V=atol(argv[1]); int mode=atoi(argv[2]); long S=argc>3?atol(argv[3]):1; wmode=(mode==2);
  tp=calloc(N,1); long o=N/2; lo=hi=o; h=o; put(o,"0101");          /* INIT: Q = E $ | 0 1 0 1 $ */
  long e1=last1();
  for(visit=1; visit<=V; visit++){
    wl=0; word[0]=0;
    for(;;){
      if(h<(1L<<20)||h>N-(1L<<20)){ printf("tape full\n"); return 1; }
      if(c(h)==0){
        if(h>e1){                                                    /* everything right of the head is blank */
          if(c(h-2)==1&&c(h-1)==0){ put(h-1,"10110"); h=h-1; rec(RB,0); e1=last1(); continue; }            /* E 1 0 | $ -> E 1 | 1 0 1 1 0 $ */
          if(c(h-4)==0&&c(h-3)==1&&c(h-2)==1&&c(h-1)==1&&h-4>=lo){ put(h-4,"10110110"); h=h-4; rec(RB0,0); e1=last1(); continue; } /* E 0 1 1 1 | $ -> E | 1 0 1 1 0 1 1 0 $ */
          stuck("right end");
        }
        if(c(h+1)==1){ long n=sr(); rec(c(h)?SR1:SR0,n); continue; }                           /* E | 01^n x -> E 10^n | x */
        if(c(h+1)==0&&c(h+2)==1){ put(h,"111"); h+=3; long n=sr(); rec(c(h)?ZR1:ZR0,n); continue; }   /* E | 0 0 1 01^n x -> E 1 1 1 10^n | x */
        if(c(h+1)==0&&c(h+2)==0&&c(h+3)==1){ put(h,"1110"); h+=4; long n=sr(); rec(c(h)?ZZR1:ZZR0,n); continue; } /* E | 0 0 0 1 01^n x -> E 1 1 1 0 10^n | x */
        if(c(h+1)==0&&c(h+2)==0&&c(h+3)==0&&c(h+4)==1) stuck("HALT pattern E | 0 0 0 0 1");
        stuck("E reads 0");
      } else {
        int leftblank = (h-1<lo) || (h-1==lo && c(lo)==0);
        if(leftblank){ put(h-2,"010"); h-=2; rec(LEND,0); break; }                             /* E $ | 1 -> E $ | 0 1 0 */
        if(h-1==lo && c(lo)==1){ put(h-4,"01001"); h-=4; rec(DLEND,0); break; }                 /* E $ 1 | 1 -> E $ | 0 1 0 0 1 */
        if(c(h-1)==0&&c(h-2)==1&&h-2>=lo){ long n=0; while(c(h-2*n-1)==0&&c(h-2*n-2)==1&&h-2*n-2>=lo) n++;   /* E 10^n | 1 -> E | 1 10^n */
          long b=h-2*n; wr(b,1); for(long i=0;i<n;i++){ wr(b+2*i+1,1); wr(b+2*i+2,0);} h=b; rec(SL,n); continue; }
        if(c(h-1)==1&&c(h-2)==0&&h-2>=lo){ long n=0; while(c(h-2*n-1)==1&&c(h-2*n-2)==0&&h-2*n-2>=lo) n++;   /* E 01^n | 1 -> E | 1 01^n */
          long b=h-2*n; wr(b,1); for(long i=0;i<n;i++){ wr(b+2*i+1,0); wr(b+2*i+2,1);} h=b; rec(DL,n); continue; }
        if(c(h-1)==1&&c(h-2)==1&&c(h-3)==1&&h-3>=lo){ put(h-3,"1101"); h-=3; rec(ZL0,0); continue; }       /* E 1 1 1 | 1 -> E | 1 1 0 1 */
        if(c(h-1)==1&&c(h-2)==1&&c(h-3)==0&&c(h+1)==1&&h-3>=lo){ put(h-3,"11010"); h-=3; rec(ZG,0); continue; } /* E 0 1 1 | 1 1 -> E | 1 1 0 1 0 */
        stuck("E reads 1");
      }
    }
    if(h!=lo||c(h)!=0) stuck("not an E record");
    long e=last1(); e1=e;
    if(mode==4 && (visit+1)%S!=0) continue;
    if(mode==0||mode==4){ unsigned long long H=1469598103934665603ULL; for(long x=lo;x<=e;x++){H^=tp[x]+1;H*=1099511628211ULL;} printf("%ld %ld %016llx\n",visit+1,e-lo,H); }
    else if(mode==1){ printf("%ld ",visit+1); for(long x=lo;x<=e;x++)putchar('0'+tp[x]); putchar('\n'); }
    else if(mode==2) printf("%ld%s\n",visit+1,word);
  }
  fprintf(stderr,"visits %ld lo..last1 %ld rule counts:",V,e1-lo); for(int i=0;i<NR;i++) fprintf(stderr," %s=%ld",nm[i],st[i]); fprintf(stderr,"\n");
  return 0;
}
