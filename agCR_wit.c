/* agCR_wit.c (agent CR, 2026-12-20): copy of agCK_wit3.c with (i) env BAD=q: left DFA state q counts as a halting control
 * (to get witnesses that LEAVE a learned language), (ii) a concrete left tape tracked along the path: every left move compares the
 * guessed cell with the real cell; the first mismatch is printed ("MISMATCH"), i.e. where the abstraction forgets.
 * Original header: agCK_wit3 SPEC LEFTDFA : pre*(halting) by saturation with a justification per transition; if the initial configuration
 * is in pre*, unfold the justifications into a concrete halting path of the abstraction and print it
 * (step, left DFA state, machine state, right stack top first).  Every transition is justified only by earlier ones,
 * so the unfolding terminates. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64;
static int Wm[6][2],Mv[6][2],Nx[6][2],Hl[6][2]; static int n,*d0,*d1,*pst,*pq,*py;
static int NC,NA,SANY,SFIN,NW; static u64 *T[3];
#define BS(a,p) (T[a]+(size_t)(p)*NW)
#define HAS(a,p,q) ((BS(a,p)[(q)/64]>>((q)%64))&1)
static unsigned char *jt; static long long *jq; /* per (a,p,q) */
#define JI(a,p,q) (((size_t)(a)*NA+(p))*NA+(q))
static void setj(int a,int p,int q,int type,long long q1){BS(a,p)[q/64]|=1ULL<<(q%64); jt[JI(a,p,q)]=type; jq[JI(a,p,q)]=q1;}
int main(int argc,char**argv){const char*s=argv[1];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){Hl[f][b]=1;continue;}Wm[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 FILE*F=fopen(argv[2],"r");if(fscanf(F,"%d",&n)!=1)return 2;d0=malloc(4*n);d1=malloc(4*n);for(int i=0;i<n;i++)if(fscanf(F,"%d %d",&d0[i],&d1[i])!=2)return 2;
 char*rc=calloc(n,1);int*st=malloc(4*n),sp=0;rc[0]=1;st[sp++]=0;while(sp){int q=st[--sp];int a=d0[q],b=d1[q];if(!rc[a]){rc[a]=1;st[sp++]=a;}if(!rc[b]){rc[b]=1;st[sp++]=b;}}
 pst=calloc(n+1,4);for(int q=0;q<n;q++)if(rc[q]){pst[d0[q]+1]++;pst[d1[q]+1]++;}for(int q=0;q<n;q++)pst[q+1]+=pst[q];pq=malloc(4*pst[n]);py=malloc(4*pst[n]);int*fl=calloc(n,4);
 for(int q=0;q<n;q++)if(rc[q]){int a=d0[q];pq[pst[a]+fl[a]]=q;py[pst[a]+fl[a]]=0;fl[a]++;a=d1[q];pq[pst[a]+fl[a]]=q;py[pst[a]+fl[a]]=1;fl[a]++;}
 NC=6*n;SANY=NC;SFIN=NC+1;NA=NC+2;NW=(NA+63)/64;
 for(int a=0;a<3;a++)T[a]=calloc((size_t)NA*NW,8);
 jt=calloc((size_t)3*NA*NA,1); jq=malloc(sizeof(long long)*(size_t)3*NA*NA); if(!jq){printf("mem\n");return 3;}
 setj(0,SANY,SANY,9,0);setj(1,SANY,SANY,9,0);setj(2,SANY,SFIN,9,0);
 int BAD=getenv("BAD")?atoi(getenv("BAD")):-1;
 for(int q=0;q<n;q++)for(int f=0;f<6;f++)for(int b=0;b<2;b++)if(Hl[f][b]||q==BAD)setj(b,q*6+f,SANY,1,0);
 for(int ch=1;ch;){ch=0;
  for(int p=0;p<NC;p++){int q=p/6,f=p%6; if(!rc[q])continue;
   for(int b=0;b<3;b++){
    if(b==2){ for(int q1=0;q1<NA;q1++) if(HAS(0,p,q1)) for(int q2=0;q2<NA;q2++) if(HAS(2,q1,q2)&&!HAS(2,p,q2)){setj(2,p,q2,4,q1);ch=1;} continue;}
    if(Hl[f][b])continue; int c=Wm[f][b],g=Nx[f][b];
    if(Mv[f][b]>0){int pn=((c?d1:d0)[q])*6+g; if(!HAS(b,p,pn)){setj(b,p,pn,2,0);ch=1;}}
    else for(int i=pst[q];i<pst[q+1];i++){int pp=pq[i]*6+g,y=py[i]; u64*r=BS(y,pp);
      for(int w=0;w<NW;w++){u64 m=r[w];while(m){int k=__builtin_ctzll(m);m&=m-1;int q1=w*64+k; u64*r2=BS(c,q1);
        for(int z=0;z<NW;z++){u64 nw=r2[z]&~BS(b,p)[z]; while(nw){int kk=__builtin_ctzll(nw);nw&=nw-1; setj(b,p,z*64+kk,3,((long long)i<<24)|q1); ch=1;}}}}}
   }}}
 int cap=1<<22; int *sym=malloc(4*cap),*tg=malloc(4*cap); int len=0; int ctl=0; long step=0;
 long long startT=getenv("START")?atoll(getenv("START")):0;
 if(!startT){ if(!HAS(2,0,SFIN)){printf("initial configuration not in pre*(halt): NOHALT\n");return 0;} sym[0]=2; tg[0]=SFIN; len=1; }
 else { long S=1L<<24; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S; int stt=0;
   for(long long i=0;i<startT;i++){int b=tp[p]; tp[p]=Wm[stt][b];p+=Mv[stt][b];stt=Nx[stt][b];if(p<lo)lo=p;if(p>hi)hi=p;}
   long a=lo,b=hi; while(a<p&&!tp[a])a++; while(b>p&&!tp[b])b--; int q=0; for(long u=a;u<p;u++) q=(tp[u]?d1:d0)[q];
   ctl=q*6+stt; long m=b-p+1; int *w=malloc(4*(m+1)); for(long u=0;u<m;u++) w[u]=tp[p+u]; w[m]=2;
   /* layered reachability with back pointers */
   int *bp=malloc(sizeof(int)*(size_t)(m+2)*NA); memset(bp,-1,sizeof(int)*(size_t)(m+2)*NA); bp[ctl]=ctl;
   for(long i=0;i<=m;i++) for(int x=0;x<NA;x++) if(bp[(size_t)i*NA+x]>=0) for(int y=0;y<NA;y++) if(HAS(w[i],x,y)&&bp[(size_t)(i+1)*NA+y]<0) bp[(size_t)(i+1)*NA+y]=x;
   if(bp[(size_t)(m+1)*NA+SFIN]<0){printf("START configuration not in pre*(halt): NOHALT\n");return 0;}
   int y=SFIN; len=m+1; for(long i=m+1;i>=1;i--){ /* transition i-1: reading w[i-1] into y */ sym[m+1-i]=w[i-1]; tg[m+1-i]=y; y=bp[(size_t)i*NA+y]; }
   step=startT; }
 int verbose=argc>3?atoi(argv[3]):1;
 static unsigned char LT[1<<24]; long ln=0; int mism=0; /* concrete left part, far end first */
 if(startT){ long S=1L<<24; unsigned char*tp=calloc(2*S,1); long p=S,lo=S; int stt=0; for(long long i=0;i<startT;i++){int b=tp[p]; tp[p]=Wm[stt][b];p+=Mv[stt][b];stt=Nx[stt][b];if(p<lo)lo=p;} long a=lo; while(a<p&&!tp[a])a++; for(long u=a;u<p;u++) LT[ln++]=tp[u]; free(tp);}
 if(getenv("LEFTLEN")) printf("initial left length %ld\n",ln);
 int sdiv=0;
 for(;;){int a=sym[len-1],t=tg[len-1];int type=jt[JI(a,ctl,t)]; long long q1=jq[JI(a,ctl,t)];
  if(sdiv<(getenv("NDIV")?atoi(getenv("NDIV")):3)){ int qq=0; for(long u=0;u<ln;u++) qq=(LT[u]?d1:d0)[qq]; if(qq!=ctl/6){ sdiv++; printf("STATEDIV step %ld: DFA state %d but delta(concrete left)=%d; concrete left (last 70): ",step,ctl/6,qq); for(long u=ln>70?ln-70:0;u<ln;u++)putchar('0'+LT[u]); printf(" |\n"); } }
  if(verbose||type==1){printf("%6ld q=%-5d %c ",step,ctl/6,'A'+ctl%6); if(len<=300||getenv("FULL")){for(int i=len-1;i>=0;i--)putchar(sym[i]==2?'$':'0'+sym[i]);} else {for(int i=len-1;i>=len-150;i--)putchar('0'+sym[i]); printf("..%d..",len-200); for(int i=49;i>=0;i--)putchar(sym[i]==2?'$':'0'+sym[i]);} putchar('\n');}
  if(type==1){printf("HALT reached after %ld steps\n",step);return 0;}
  if(type==4){ /* pad */ sym[len-1]=2;tg[len-1]=t; sym[len]=0;tg[len]=q1;len++; continue;}
  if(type==2){ LT[ln++]=Wm[ctl%6][a]; len--; ctl=t; step++; continue;}
  if(type==3){int i=(int)(q1>>24),qq1=(int)(q1&((1<<24)-1)); { int real=ln>0?LT[ln-1]:0; if(ln>0)ln--; if(real!=py[i]){ mism++; if(mism<=(getenv("NMIS")?atoi(getenv("NMIS")):3)){ printf("MISMATCH step %ld state %c: real cell %d guessed %d; real left (last 60): ",step,'A'+ctl%6,real,py[i]); for(long u=ln>60?ln-60:0;u<ln;u++)putchar('0'+LT[u]); printf(" |\n");} LT[ln<0?0:ln]=0; } } int f=ctl%6; int c=Wm[f][a]; ctl=pq[i]*6+Nx[f][a]; sym[len-1]=c;tg[len-1]=t; sym[len]=py[i];tg[len]=qq1;len++; step++; if(len>=cap){printf("cap\n");return 1;} continue;}
  printf("bad type %d\n",type);return 1;}
}
