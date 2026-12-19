/* agBC_wfac.c -- agent BC. Machine #1. Like agBC_wlife, but enumerates the right tapes at birth by depth-first search
 * inside a window language: every K-window of 110.w.$^K must be in the file FAC (agBC_rfac output, $ = blank tail).
 * For each such w with |w| <= LMAX (w ends in 1, or is empty), runs the life of the pair born with T[c+1..] = 110.w.0^omega
 * (Lemma C (ii): state D at c+4, T[c-1..c+3] = 11001) until the head reaches c, a cap, or a halt, and reports the returns at
 * the two (H_E0) points (E0 at c+5 with T[c+1..c+4] = 0000 / 0100), all returns to c+5, and Z/P1/P3 at the pair.
 * STDIN=1: instead, read words w = T[c+4..] from stdin, one per line (FAC not needed; give K=1 LMAX=0).
 * Env FAC, K, LMAX, CAP, PRINTBAD, PRINTPT (print every w whose life reaches an (H_E0) point). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<21)
static unsigned char tp[NT];
static unsigned char *fac; static int K, LMAX; static long cap; static int printbad, printpt;
static long long nw, ends, caps, halts, edge, danger, ret[2][6], anyret[6], bad, reach;
static int b[1<<16];
static int inw(int *s){ long code=0; for(int j=0;j<K;j++) code=code*3+s[j]; return fac[code/8]>>(code%8)&1; }
static long maxv=NT-1;
static void life(int n){ /* b[0..n-1] = 110.w */
  const long c=1000; memset(tp+c-4,0,(size_t)(maxv-(c-4)+1)); maxv=c+n+2;
  tp[c-1]=1; tp[c]=1; for(int i=0;i<n;i++) tp[c+1+i]=b[i]; tp[c+1]=0; tp[c+2]=0; tp[c+3]=1; /* after B1 D1 E0 */
  long h=c+4; int q=3; long s; int open=0,kind=0,isbad=0,ispt=0;
  for(s=0;s<cap;s++){
    if(h<=c){ ends++; break; }
    int r=tp[h]; if(Nx[q][r]<0){ halts++; break; }
    long d=h-c;
    if((q==1||q==3)&&d==2&&r==0) danger++;
    if(q==4&&d==3&&r==1) danger++;
    if((q==0||q==4)&&d==4&&r==0&&tp[c+2]==0&&tp[c+3]==0) danger++;
    int mv=M[q][r]; tp[h]=W[q][r];
    if(d==5&&mv>0){ open=1; kind=0; if(q==4&&r==0&&tp[c+1]==0&&tp[c+3]==0&&tp[c+4]==0){ kind=tp[c+2]==0?1:2; ispt=1; } }
    h+=mv; q=Nx[q][r]; if(h>maxv) maxv=h; if(h>=NT-4){ edge++; break; }
    if(mv<0&&h==c+5&&open){ open=0; anyret[q]++; if(kind){ ret[kind-1][q]++; if(q==1||q==3){ bad++; isbad=1; } } }
  }
  if(s>=cap) caps++;
  if(ispt) reach++;
  if((isbad&&printbad)||(ispt&&printpt)){ printf("%s w=",isbad?"BAD":"PT "); for(int i=3;i<n;i++) putchar('0'+b[i]); putchar('\n'); }
}
static void dfs(int n){ /* b[0..n-1] fixed, all K-windows inside b are in the language */
  if(n>3 && b[n-1]==1 || n==3){ /* terminal: append $^K and check the windows that touch the tail */
    int ok=1; for(int i=0;i<K;i++) b[n+i]=2;
    for(int st=(n-K+1>0?n-K+1:0); st<=n && ok; st++) if(!inw(b+st)) ok=0;
    if(ok){ nw++; life(n); } }
  if(n-3>=LMAX) return;
  for(int x=0;x<2;x++){ b[n]=x; if(n+1>=K && !inw(b+n+1-K)) continue; dfs(n+1); }
}
int main(void){
  K=atoi(getenv("K")); LMAX=atoi(getenv("LMAX")); cap=atol(getenv("CAP")?getenv("CAP"):"10000000");
  printbad=getenv("PRINTBAD")!=NULL; printpt=getenv("PRINTPT")!=NULL;
  long sz=1; for(int i=0;i<K;i++) sz*=3; fac=calloc(sz/8+1,1);
  FILE*ff=fopen(getenv("FAC")?getenv("FAC"):"/dev/null","r"); char ln[64]; while(fgets(ln,64,ff)){ long code=0; for(int j=0;j<K;j++) code=code*3+(ln[j]=='$'?2:ln[j]-'0'); fac[code/8]|=1<<(code%8); } fclose(ff);
  if(getenv("STDIN")){ /* one word w = T[c+4..] per line; prints the line with its outcome flags */
    static char ln[1<<16]; while(fgets(ln,sizeof ln,stdin)){ int n=0; b[n++]=1; b[n++]=1; b[n++]=0;
      for(char*p=ln;*p=='0'||*p=='1';p++) b[n++]=*p-'0';
      long long r0=reach,b0=bad,e0=ends; nw++; life(n);
      ln[strcspn(ln,"\n")]=0; printf("%s reach=%lld bad=%lld end=%lld\n",ln,reach-r0,bad-b0,ends-e0); } }
  else { b[0]=1; b[1]=1; b[2]=0; dfs(3); }
  printf("K=%d LMAX=%d words=%lld ends=%lld caps=%lld halts=%lld edge=%lld danger=%lld lives reaching an (H_E0) point=%lld\n",K,LMAX,nw,ends,caps,halts,edge,danger,reach);
  printf("returns at E0 0000: A=%lld B=%lld C=%lld D=%lld F=%lld\n",ret[0][0],ret[0][1],ret[0][2],ret[0][3],ret[0][5]);
  printf("returns at E0 0100: A=%lld B=%lld C=%lld D=%lld F=%lld\n",ret[1][0],ret[1][1],ret[1][2],ret[1][3],ret[1][5]);
  printf("all returns to c+5: A=%lld B=%lld C=%lld D=%lld F=%lld ; bad=%lld\n",anyret[0],anyret[1],anyret[2],anyret[3],anyret[5],bad);
  return 0; }
