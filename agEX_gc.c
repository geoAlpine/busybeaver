/* agEX_gc.c (agent EX, 2026-12-31): the gap-counter system G for #13 (defect positions).  No TM table, no cells.
 * State at an E record: lo, the end E (last 1-cell), and the defects (pos_i, d_i), i=1..m, in a (01) background:
 *   tape = $ [E-head at lo] (01)^k0 d1 (01)^k1 ... dm (01)^km $,  k_i = (pos_{i+1}-pos_i-1)/2, km = (E-pos_m)/2.
 * One step of G = one visit:
 *   right pass: segments from the bottom: Z = a 0-defect followed by a pair (k_i>=1); ZZ = two adjacent 0-defects followed by a
 *     pair; stop at the lowest 1-defect j ("bounce", start mode SL) or at the right end (RB: a new 1-defect at E+3, mode DL).
 *     Three adjacent 0-defects: STUCK (the E reads 0 0 0 0: R4 or the halting E|00001).
 *   left pass, segments from the top down:  SL: Z -> 1, pos+4 ;  ZZ -> (1 at pos, 0 at pos+3), mode DL
 *                                           DL: Z -> 1, pos+2 ;  ZZ -> removed (background), mode SL
 *     the bounce bit j -> 0 (pos unchanged);  left end: SL: lo-=2 ;  DL: lo-=3 and a new 0-defect at lo+2.
 *   normal form: a 0-defect at x directly followed by a 1-defect at x+1 is background "01": both removed; 0-defects beyond the
 *     last 1-cell are blank.  Any inconsistency (parity, overlap): STUCK.
 * usage: agEX_gc VISITS MODE [S]  MODE 1: tape per visit; 2: (k,d) list; 4: hash every S visits; 0: summary */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MD 4000000
static long *P,*P2; static int *D,*D2; static int m; static long lo,E; static long visit;
static long cnt[8];
static void stuckx(const char*w,int i){ printf("STUCK %s at visit %ld index %d m=%d\n",w,visit,i,m); fflush(stdout); exit(2);}
static long K(int i){ if(i==0) return m? (P[1]-lo)/2 : (E-lo+1)/2; if(i<m) return (P[i+1]-P[i]-1)/2; return (E-P[m])/2; }
static void prtape(void){ long x=lo; for(int i=1;i<=m;i++){ for(;x<P[i];x+=2)fputs("01",stdout); putchar('0'+D[i]); x=P[i]+1; } for(;x<=E;x+=2)fputs("01",stdout); putchar('\n'); }
int main(int argc,char**argv){
  long V=atol(argv[1]); int mode=atoi(argv[2]); long S=argc>3?atol(argv[3]):1;
  P=malloc(sizeof(long)*(MD+8)); P2=malloc(sizeof(long)*(MD+8)); D=malloc(sizeof(int)*(MD+8)); D2=malloc(sizeof(int)*(MD+8));
  lo=0; E=3; m=0;  /* INIT: E $ | 0 1 0 1 $ */
  for(visit=1; visit<=V; visit++){
    if(m>MD-8) { printf("MD\n"); return 1; }
    int i=1;
    /* right pass: find the stop */
    int npair=0;
    while(i<=m && D[i]==0){
      int adj = (i<m && P[i+1]==P[i]+1);
      if(!adj){ i++; continue; }                         /* Z (k_i>=1, or the last 0 before the blank end) */
      if(D[i+1]!=0) stuckx("normal form 01",i);
      if(i+1<m && P[i+2]==P[i+1]+1) stuckx("three adjacent 0-defects (E reads 0000)",i);
      npair++; i+=2;                                       /* ZZ */
    }
    int top=i-1; int md; long newd=-1;
    if(i>m){ md=1; newd=E+3; cnt[3]++; if(mode==6){ printf("R visit=%ld m=%d len=%ld npair=%d\n",visit,m,E-lo,npair); fflush(stdout);} } else { md=0; D[i]=0; }   /* bounce: bit j=i -> 0, pos unchanged */
    if(npair) cnt[2]++; else if(i<=m) cnt[0]++;
    /* left pass: segments top..1 */
    { int nseg=0; static int st[1<<22], sk[1<<22]; int a=1;
      while(a<=top){ int adj=(a<m && P[a+1]==P[a]+1); if(adj && a+1<=top){ st[nseg]=a; sk[nseg]=2; nseg++; a+=2; } else { st[nseg]=a; sk[nseg]=1; nseg++; a++; } }
      for(int s=nseg-1;s>=0;s--){ int a2=st[s];
        if(sk[s]==1){ D[a2]=1; P[a2]+= md==0?4:2; }
        else if(md==0){ D[a2]=1; D[a2+1]=0; P[a2+1]+=2; md=1; }
        else { D[a2]=-1; D[a2+1]=-1; md=0; }   /* removed */
      }
    }
    if(md==0) lo-=2; else lo-=3;
    /* rebuild list: new left defect (DL end), existing (minus removed), new right defect (RB) */
    int n2=0; if(md==1){ P2[++n2]=lo+2; D2[n2]=0; }
    for(int a=1;a<=m;a++) if(D[a]>=0){ P2[++n2]=P[a]; D2[n2]=D[a]; }
    if(newd>=0){ P2[++n2]=newd; D2[n2]=1; E=newd; }
    /* sort check (insertion, nearly sorted) */
    for(int a=2;a<=n2;a++){ long p=P2[a]; int dd=D2[a]; int b=a-1; while(b>=1&&P2[b]>p){P2[b+1]=P2[b];D2[b+1]=D2[b];b--;} P2[b+1]=p; D2[b+1]=dd; }
    /* remove 0 at x followed by 1 at x+1 (background 01) */
    m=0; for(int a=1;a<=n2;a++){ if(a<n2 && D2[a]==0 && D2[a+1]==1 && P2[a+1]==P2[a]+1){ a++; cnt[4]++; continue; } P[++m]=P2[a]; D[m]=D2[a]; }
    /* E = max(E, remaining 1-defects) */
    for(int a=1;a<=m;a++) if(D[a]==1&&P[a]>E) E=P[a];
    /* trailing zeros beyond the last 1 */
    while(m>0 && D[m]==0 && P[m]>=E){ if(P[m]==E){ E=P[m]-1; } m--; }
    /* consistency: parity and gaps */
    for(int a=1;a<=m;a++){ long off=P[a]-lo-(a-1); if(off<0||(off&1)) stuckx("parity/overlap",a); if(a>1 && P[a]<=P[a-1]) stuckx("order",a); }
    if(m && D[m]==0 && ((E-P[m])&1)) stuckx("end parity",m);
    if(m && D[m]==1 && ((E-P[m])&1)) stuckx("end parity1",m);
    if(mode==5){ /* shapes at this E record, scanning adjacent / near defects */
      static long sh[16]; static long first[16];
      for(int a=1;a<m;a++){ long g=P[a+1]-P[a];  /* g==1: adjacent */
        int x=-1;
        if(g==1 && D[a]==1 && D[a+1]==0) x=0;                                   /* "1 0" */
        if(g==1 && D[a]==0 && D[a+1]==0) x=1;                                   /* "0 0" pair */
        if(g==1 && D[a]==0 && D[a+1]==0 && a+2<=m && P[a+2]==P[a+1]+1) x=2;     /* triple 0 0 0 */
        if(g==1 && D[a]==1 && D[a+1]==0 && a+2<=m && P[a+2]==P[a+1]+1 && D[a+2]==0) x=3; /* "1 0 0" (0110001) */
        if(x>=0){ sh[x]++; if(!first[x]) first[x]=visit+1; }
        if(g==1 && D[a]==0 && D[a+1]==0 && a+2<=m && P[a+2]==P[a+1]+3 && D[a+2]==1){ sh[4]++; if(!first[4]) first[4]=visit+1; } /* 0 0 (01) 1 = 00011 */
        if(D[a]==0 && g==5 && D[a+1]==1 && a+2<=m && P[a+2]==P[a+1]+1 && D[a+2]==0){ sh[5]++; if(!first[5]) first[5]=visit+1; } /* 0 (01)^2 1 0 = 001011001.. */
      }
      if((visit&(visit-1))==0 || visit==V){ printf("SHAPES visit=%ld m=%d len=%ld  10:%ld 00:%ld 000:%ld 100:%ld 00(01)1:%ld 0(01)^2 10:%ld  first:",visit+1,m,E-lo,sh[0],sh[1],sh[2],sh[3],sh[4],sh[5]); for(int q=0;q<6;q++)printf(" %ld",first[q]); printf("\n"); fflush(stdout);} }
    if(mode==1){ printf("%ld ",visit+1); prtape(); }
    else if(mode==2){ printf("%ld %ld",visit+1,K(0)); for(int a=1;a<=m;a++) printf(" %d:%ld",D[a],K(a)); printf("\n"); }
    else if(mode==4 && (visit+1)%S==0){ unsigned long long H=1469598103934665603ULL; long x=lo;
      #define HC(b) do{ H^=(b)+1; H*=1099511628211ULL; }while(0)
      for(int a=1;a<=m;a++){ for(;x<P[a];x+=2){HC(0);HC(1);} HC(D[a]); x=P[a]+1; } for(;x<=E;x+=2){HC(0);HC(1);}
      printf("%ld %ld %016llx\n",visit+1,E-lo,H); }
    else if(mode==0 && (visit&(visit-1))==0) printf("visit=%ld m=%d len=%ld V=%ld C0=%ld R=%ld annih=%ld\n",visit,m,E-lo,cnt[0],cnt[2],cnt[3],cnt[4]);
  }
  fprintf(stderr,"END visits=%ld m=%d len=%ld V=%ld C0=%ld R=%ld annih=%ld\n",V,m,E-lo,cnt[0],cnt[2],cnt[3],cnt[4]);
  return 0;
}
