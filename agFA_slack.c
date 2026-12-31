/* agFA_slack.c (agent FA): agFA_g.c plus MODE 16 = collision slack per power-of-two window (gap below a forming "1 0", gaps next to a C0 pair, neighbours of a gap 1). */
/* agFA_g.c (agent FA): G in gap-vector form, own implementation.  State: k[0..m], d[1..m] (d[i] in {0,1}).
 * One visit = the rule table of AGFA §1 (V / A / C0 / R / RZZ), computed by displacements delta_i of each defect.
 * Exits with ERR if the state leaves the domain where the table was proved (11, 000 or Z1-below-ZZ below the bounce,
 * R with the top two segments Z of gap 1).
 * usage: agFA_g VISITS MODE [S]   MODE 2: list per visit; 9: statistics */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MX 4096
static long k[MX], k2[MX]; static int d[MX], d2[MX], m; static long visit;
static void err(const char*w,int i){ printf("ERR %s at visit %ld index %d m=%d\n",w,visit,i,m); fflush(stdout); exit(2);}
static long del[MX]; static int rm[MX];
/* stats */
static long nV,nA,nC0,nR,nRZZ,nVA; static long pk[MX]; static int pd[MX], pm;
static long minmax2=1L<<60, minmax2v; static long hist[64][64];
static long oddhist[16];
static long tenmin=1L<<60, pairbelowmin=1L<<60, pairabovemin=1L<<60, transmin=1L<<60;
int main(int argc,char**argv){
  long V=atol(argv[1]); int mode=atoi(argv[2]);
  m=0; k[0]=2;               /* INIT: (01)^2 */
  for(visit=1; visit<=V; visit++){
    for(int i=1;i<m;i++) if(k[i]==0&&d[i]==1&&d[i+1]==1) err("11",i);
    pm=m; memcpy(pk,k,sizeof(long)*(m+1)); memcpy(pd,d,sizeof(int)*(m+1));
    int j=1; while(j<=m&&d[j]==0) j++;
    /* segments below j */
    static int st[MX],sk[MX]; int ns=0,a=1;
    while(a<j){ if(k[a]==0){ if(a+1>m||d[a+1]!=0) err("nf",a); if(a+1==m||k[a+1]==0) { if(a+1==m && k[a+1]==0) err("nf top",a); if(a+1<m) err("000",a);} st[ns]=a;sk[ns]=2;ns++;a+=2;} else {st[ns]=a;sk[ns]=1;ns++;a++;} }
    for(int s=0;s+1<ns;s++) if(sk[s]==1&&k[st[s]]==1&&sk[s+1]==2) err("Z1ZZ",st[s]);
    int R = (j>m);
    if(R && ns>=2 && sk[ns-1]==1&&k[st[ns-1]]==1&&sk[ns-2]==1&&k[st[ns-2]]==1) err("RZ1Z1",st[ns-1]);
    int md = R?1:0;  /* 0 = SL, 1 = DL */
    int npair=0;
    for(int i=1;i<=m;i++){ del[i]=0; rm[i]=0; }
    for(int s=ns-1;s>=0;s--){ int b=st[s];
      if(sk[s]==1){ del[b]= md?2:4; d[b]=1; }
      else { npair++; if(!md){ del[b]=0; d[b]=1; del[b+1]=2; d[b+1]=0; md=1; } else { rm[b]=rm[b+1]=1; md=0; } } }
    if(!R) d[j]=0;
    if(R){ if(npair) nRZZ++; else nR++; } else if(npair) nC0++; else nV++;
    /* new positions relative to new lo.  old pos p_i = lo + 2k0 + sum_{l<i}(2k_l+1).  new lo = lo - 2 (SL end) or -3 (DL end) */
    long shift = md?3:2;
    /* build list of (relpos, bit) */
    static long pos[MX]; static int bit[MX]; int n=0;
    if(md){ pos[n]=2; bit[n]=0; n++; }
    long p=2*k[0];
    long Eold;
    for(int i=1;i<=m;i++){ if(!rm[i]){ pos[n]=p+del[i]+shift; bit[n]=d[i]; n++; } p+=1+2*k[i]; }
    Eold = p-1;  /* last 1-cell, relative to old lo */
    long E = Eold+shift;
    if(R){ pos[n]=Eold+3+shift; bit[n]=1; n++; E=Eold+3+shift; }
    /* normal form: sort check & annihilation */
    for(int t=1;t<n;t++) if(pos[t]<pos[t-1]){ if(pos[t]==pos[t-1]-1 && bit[t]==0 && bit[t-1]==1){ long tp=pos[t]; pos[t]=pos[t-1]; pos[t-1]=tp; bit[t]=1; bit[t-1]=0; } else err("order",t); }
    int n2=0; static long q[MX]; static int qb[MX];
    for(int t=0;t<n;t++){ if(t+1<n && bit[t]==0 && bit[t+1]==1 && pos[t+1]==pos[t]+1){ t++; nA++; continue; } q[n2]=pos[t]; qb[n2]=bit[t]; n2++; }
    while(n2>0 && qb[n2-1]==0 && q[n2-1]>=E){ if(q[n2-1]==E) E--; n2--; }
    /* back to gaps */
    m=n2; if(m==0){ k[0]=(E+1)/2; if((E+1)&1) err("parity0",0); }
    else { if(q[0]&1) err("parity",1); k[0]=q[0]/2;
      for(int i=1;i<m;i++){ long g=q[i]-q[i-1]-1; if(g<0||(g&1)) err("parity",i+1); k[i]=g/2; }
      long g=E-q[m-1]; if(g<0||(g&1)) err("end parity",m); k[m]=g/2; }
    for(int i=1;i<=m;i++) d[i]=qb[i-1];
    if(mode==16){ static long f10=1L<<60,f10n,c0b=1L<<60,c0a=1L<<60,c0n,mk=1L<<60,mkn, f10i, c0bi, c0ai;
      int jj=1; while(jj<=pm&&pd[jj]==0) jj++;
      /* pairs below jj in pre-state */
      int pp=-1; for(int a=1;a+1<jj && a<pm;a++) if(pk[a]==0){ pp=a; break; }
      if(jj<=pm && pp<0 && jj>=3 && pk[jj-1]==2){ /* '1 0' formation at (jj-1,jj): gap below = pk[jj-2] */ f10n++; long g=pk[jj-2]; if(g<f10){f10=g;f10i=visit;} }
      if(pp>=1){ c0n++; long gb = pp>=2? pk[pp-1] : 1L<<50; long ga = pk[pp+1]; if(gb<c0b){c0b=gb;c0bi=visit;} if(ga<c0a){c0a=ga;c0ai=visit;} }
      for(int L=1;L<=pm;L++) if(pk[L]==1){ mkn++; long g1 = L>=2? pk[L-1]:1L<<50; long g2 = L<pm ? pk[L+1] : 1L<<50; if(L+1==pm && pd[pm]==1 && pk[pm]==0) g2=1L<<50; long g=g1<g2?g1:g2; if(g<mk){mk=g;} }
      if(((visit+1)&visit)==0||visit==V){ printf("WIN %ld | '1 0' formations %ld: min gap below=%ld (visit %ld) | C0 %ld: min gap below pair=%ld (v %ld), min gap above pair=%ld (v %ld) | mark-visits %ld: min neighbour gap=%ld\n",visit+1,f10n,f10,f10i,c0n,c0b,c0bi,c0a,c0ai,mkn,mk); fflush(stdout); f10=c0b=c0a=mk=1L<<60; } }
    if(m>MX-8) err("MX",m);
    if(mode==2){ printf("%ld %ld",visit+1,k[0]); for(int i=1;i<=m;i++) printf(" %d:%ld",d[i],k[i]); printf("\n"); }
    if(mode==9){
      int no=0; for(int i=1;i<m;i++) if(k[i]&1) no++; oddhist[no<15?no:15]++;
      for(int i=1;i<m;i++){ long a1=k[i],b1=k[i+1]; long mn=a1<b1?a1:b1, mx=a1<b1?b1:a1; if(mx<minmax2){minmax2=mx;minmax2v=visit+1;} if(mn<64&&mx<64) hist[mn][mx]++; }
      if((visit&(visit-1))==0||visit==V){ printf("STAT visit=%ld m=%d V=%ld A=%ld C0=%ld R=%ld RZZ=%ld  min over consecutive gap pairs of the larger=%ld (visit %ld)  odd-gap-count hist:",visit+1,m,nV,nA,nC0,nR,nRZZ,minmax2,minmax2v); for(int t=0;t<16;t++) if(oddhist[t]) printf(" %d:%ld",t,oddhist[t]); printf("\n"); fflush(stdout); }
    }
  }
  if(mode==9) for(int x=0;x<64;x++) for(int y=0;y<64;y++) if(hist[x][y]) printf("PAIR min=%d max=%d n=%ld\n",x,y,hist[x][y]);
  return 0;
}
