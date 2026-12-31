/* agFD_cm.c (agent FD): agFA_acc128.c (unchanged algorithm, 128-bit) plus the closed-form charge map pred() of AGFD §1,
 * compared with the exact G visit at every event.  Prints "CHARGEMAP checked N events, mismatches 0, unhandled 0".
 * usage: agFD_cm LOG2_MAXVISITS   (original header of agFA_acc128.c follows) */
/* fa_acc128.c (agent FA): fa_acc.c with 128-bit integers (counter c, gaps, visit count).  Same algorithm:
 * jump over plain V visits (kappa_i constant), one exact G visit at each event (gvisit = the table of agFA_g.c / agFA_inv.c).
 * usage: fa_acc128 LOG2_MAXVISITS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef __int128 I;
#define MX 160
static I k[MX]; static int d[MX], m; static const char*why;
static void pr(I x){ char b[64]; int n=0; int neg=x<0; if(neg)x=-x; if(x==0)b[n++]='0'; while(x>0){ b[n++]='0'+(int)(x%10); x/=10; } if(neg)putchar('-'); while(n) putchar(b[--n]); }
static int gvisit(void){
  static I del[MX]; static int rm[MX];
  for(int i=1;i<m;i++) if(k[i]==0&&d[i]==1&&d[i+1]==1){ why="11"; return 1; }
  int j=1; while(j<=m&&d[j]==0) j++;
  int st[MX],sk[MX]; int ns=0,a=1;
  while(a<j){ if(k[a]==0){ if(a+1>m||d[a+1]!=0){why="nf";return 1;} if(a+1<m && k[a+1]==0){why="000";return 1;} if(a+1==m&&k[a+1]==0){why="nftop";return 1;} st[ns]=a;sk[ns]=2;ns++;a+=2;} else {st[ns]=a;sk[ns]=1;ns++;a++;} }
  for(int s=0;s+1<ns;s++) if(sk[s]==1&&k[st[s]]==1&&sk[s+1]==2){why="Z1ZZ";return 1;}
  int R=(j>m);
  if(R && ns>=2 && sk[ns-1]==1&&k[st[ns-1]]==1&&sk[ns-2]==1&&k[st[ns-2]]==1){why="RZ1Z1";return 1;}
  int md=R?1:0;
  for(int i=1;i<=m;i++){ del[i]=0; rm[i]=0; }
  for(int s=ns-1;s>=0;s--){ int b=st[s];
    if(sk[s]==1){ del[b]=md?2:4; d[b]=1; }
    else { if(!md){ del[b]=0; d[b]=1; del[b+1]=2; d[b+1]=0; md=1; } else { rm[b]=rm[b+1]=1; md=0; } } }
  if(!R) d[j]=0;
  I shift=md?3:2;
  I pos[MX]; int bit[MX]; int n=0;
  if(md){ pos[n]=2; bit[n]=0; n++; }
  I p=2*k[0];
  for(int i=1;i<=m;i++){ if(!rm[i]){ pos[n]=p+del[i]+shift; bit[n]=d[i]; n++; } p+=1+2*k[i]; }
  I Eold=p-1, E=Eold+shift;
  if(R){ pos[n]=Eold+3+shift; bit[n]=1; n++; E=Eold+3+shift; }
  for(int t=1;t<n;t++) if(pos[t]<pos[t-1]){ if(pos[t]==pos[t-1]-1&&bit[t]==0&&bit[t-1]==1){ I tq=pos[t]; pos[t]=pos[t-1]; pos[t-1]=tq; bit[t]=1; bit[t-1]=0; } else { why="order"; return 1; } }
  int n2=0; I q[MX]; int qb[MX];
  for(int t=0;t<n;t++){ if(t+1<n&&bit[t]==0&&bit[t+1]==1&&pos[t+1]==pos[t]+1){ t++; continue; } q[n2]=pos[t]; qb[n2]=bit[t]; n2++; }
  while(n2>0&&qb[n2-1]==0&&q[n2-1]>=E){ if(q[n2-1]==E) E--; n2--; }
  m=n2; if(m==0){ if((E+1)&1){why="parity0";return 1;} k[0]=(E+1)/2; }
  else { if(q[0]&1){why="parity";return 1;} k[0]=q[0]/2;
    for(int i=1;i<m;i++){ I g=q[i]-q[i-1]-1; if(g<0||(g&1)){why="parity";return 1;} k[i]=g/2; }
    I g=E-q[m-1]; if(g<0||(g&1)){why="end parity";return 1;} k[m]=g/2; }
  for(int i=1;i<=m;i++) d[i]=qb[i-1];
  return 0;
}

/* closed-form charge map (agent FD).  Input: state at event (k,d,m), output predicted kappa', x', k0', m'. */
static I PK[MX]; static I px, pk0; static int pm; static const char*ptyp;
static I Fq(I c,int i){ return (c+((I)1<<i))>>(i+1); }
static int pred(void){
  I x=0; for(int i=m;i>=1;i--) x=2*x+d[i];
  I ka[MX]; for(int i=1;i<=m;i++) ka[i]=k[i]-2*Fq(x,i);
  int j=1; while(j<=m&&d[j]==0) j++;
  int np=0,pp=0; for(int i=1;i<j && i<m;i++) if(k[i]==0 && d[i]==0 && d[i+1]==0){ np++; pp=i; }
  if(x==0){ if(np>1 || (np==1 && pp+1!=m)){ ptyp="RZZgen"; return 1; }
    if(np==1){ int p=pp; pm=m-1; px=((I)1<<pm)-1; pk0=k[0]+3;
      for(int i=1;i<=p-2;i++) PK[i]=ka[i]-((I)1<<(pm-i));
      PK[p-1]=ka[p-1]+ka[p+1]-((I)1<<(pm-p+1)); PK[pm]=0; ptyp="RZZ"; return 0; }
    int M=m+2; pm=M; px=((I)1<<M)-2; pk0=1; PK[1]=k[0]+1-((I)1<<(M-1));
    for(int i=1;i<=m;i++) PK[i+1]=ka[i]-((I)1<<(M-1-i)); PK[M]=0; ptyp="R"; return 0; }
  if(np>1){ ptyp="C0multi"; return 1; }
  if(np==1){ int p=pp; if(j<p+2){ ptyp="C0j"; return 1; }
    pm=m+1; px=2*x-((I)1<<(p+1))-2; pk0=1;
    PK[1]= (p>=2)? k[0]+1-x+((I)1<<p) : k[0]-x+2;
    for(int l=1;l<=p-2;l++) PK[l+1]=ka[l]+((I)1<<(p-l));
    if(p>=2) PK[p]=ka[p-1]+1;
    PK[p+1]=ka[p]+3; PK[p+2]=ka[p+1]+1;
    for(int l=p+2;l<=m;l++) PK[l+1]=ka[l];
    ptyp= (p==1)?"C0b":"C0";
    if(j==m && k[m]==0 && d[m]==1){ pm=m; ptyp="C0T"; }
    return 0; }
  if(j>=2 && j<=m && k[j-1]==1){ /* annihilation at gap i=j-1 */
    I od=-ka[j-1]; if(od<=0 || !(od&1)){ ptyp="Abad"; return 1; } I q=(od-1)/2;
    pm=m-2;
    if(j>=3){ px=(q+1)*((I)1<<(j-2))-1; pk0=k[0]+3;
      for(int l=1;l<=j-3;l++) PK[l]=ka[l]+((I)1<<(j-2-l))*(3*q+1);
      PK[j-2]=ka[j-2]-2*ka[j-1]+(j<=m?ka[j]:0);
    } else { px=q; pk0=k[0]+3+k[2]; }
    for(int l=j-1;l<=m-2;l++) PK[l]=ka[l+2];
    ptyp="A"; return 0; }
  if(j==m && k[m]==0 && d[m]==1){ pm=m-1; px=x-1; pk0=k[0]+((x&1)?1:3); for(int l=1;l<=m-1;l++) PK[l]=ka[l]; ptyp="T"; return 0; }
  /* plain visit (formation or other harmless candidate) */
  pm=m; px=x-1; pk0=k[0]+((x&1)?1:3); for(int l=1;l<=m;l++) PK[l]=ka[l]; ptyp="V"; return 0;
}
static long ntyp[16]; static const char*tn[]={"RZZ","R","C0","C0b","C0T","A","T","V"};
static long nchk=0,nbad=0,nun=0; static long tcount[8];
static void cmp(I v){
  I x=0; for(int i=m;i>=1;i--) x=2*x+d[i];
  int bad=0; if(m!=pm||x!=px||k[0]!=pk0) bad=1;
  else for(int i=1;i<=m;i++) if(k[i]-2*Fq(x,i)!=PK[i]) bad=1;
  for(int t=0;t<8;t++) if(!strcmp(ptyp,tn[t])) ntyp[t]++;
  nchk++; if(bad){ nbad++; if(nbad<10){ printf("MISMATCH %s at visit ",ptyp); pr(v); printf(" m %d/%d\n",m,pm);} }
}
static I F(I c,int i){ return (c+((I)1<<i))>>(i+1); }
int main(int argc,char**argv){
  int LV=atoi(argv[1]); I V=(I)1<<LV;
  m=0; k[0]=2; I v=1; long nev=0, nviol=0; I lastviol=0;
  I minpair=(I)1<<120, mink0p1=(I)1<<120; I mincoll=(I)1<<120, mincollv=0, minDelta=(I)1<<120, minDv=0; int minDi=0; I nextp=2;
  long nA=0,nC0=0,nR=0,nTop=0;
  while(v<V){
    if(m>118){ printf("m too large\n"); return 1; }
    I c=0; for(int i=m;i>=1;i--) c=2*c+d[i];
    I ka[MX]; for(int i=1;i<=m;i++) ka[i]=k[i]-2*F(c,i);
    I xs=0;
    for(int i=1;i<=m-1;i++){ I kp=ka[i]; if(kp>0) continue; I lim=c>>i; /* need multiplier <= lim */
      if(kp&1){ if(-kp<=lim){ I x=((I)1<<i)*(-kp); if(x>xs) xs=x; } }
      else { if(1-kp<=lim){ I x1=((I)1<<i)*(1-kp); if(x1>xs) xs=x1; } if(-kp<=lim){ I x2=((I)1<<i)*(-kp); if(x2>xs) xs=x2; } } }
    if(m>=1 && d[m]==1 && k[m]==0){ I x=(I)1<<(m-1); if(x<=c&&x>xs) xs=x; }
    I t=c-xs;
    I k0start=k[0];
    if(t>0){ I odd=((c+1)>>1)-((xs+1)>>1); k[0]+=3*t-2*odd; for(int i=1;i<=m;i++){ k[i]=ka[i]+2*F(xs,i); d[i]=(int)((xs>>(i-1))&1); } v+=t; }
    { int ok=(m==0||k[0]>=1); for(int i=1;i<=m-1;i++){ if(i+1==m&&d[m]==1&&k[m]==0) continue; if(k[i]<2&&k[i+1]<2) ok=0; }
      if(!ok){ nviol++; lastviol=v; }
      if(v>65536) for(int i=1;i<=m;i++) if(k[i]<=1){ if(i==m && d[m]==1 && k[m]==0) continue;
        if(i>=2 && k[i-1]<mincoll){ mincoll=k[i-1]; mincollv=v; } if(i+1<=m && !(i+1==m&&d[m]==1&&k[m]==0) && k[i+1]<mincoll){ mincoll=k[i+1]; mincollv=v; } }
      if(v>65536) for(int i=1;i<=m-1;i++){ if(i+1==m&&d[m]==1&&k[m]==0) continue; I a1=k[i], b1=k[i+1]; if(i==0){ a1=k0start; } I mn=a1<b1?a1:b1, mx=a1<b1?b1:a1; if(mn<=3 && mx<minpair){ minpair=mx; } }
      I cc=0; for(int i=m;i>=1;i--) cc=2*cc+d[i];
      if(v>65536) for(int i=2;i<=m-1;i++){ I a1=k[i-1]-2*F(cc,i-1), b1=k[i]-2*F(cc,i); if(b1<=0||a1<=0){ I D=a1-2*b1; if(D<0)D=-D; if(D<minDelta){minDelta=D;minDv=v;minDi=i;} } } }
    if(v>65536 && m>=2 && k[1]==0 && d[1]==0 && d[2]==0){ /* a pair at the bottom: C0 with p=1 makes k1'=k0 */ int jj=1; while(jj<=m&&d[jj]==0) jj++; if(jj>2 && k[0]<mink0p1) mink0p1=k[0]; }
    int m0=m; I c0=0; for(int i=m;i>=1;i--) c0=2*c0+d[i];
    int un=pred(); if(un){ nun++; printf("UNHANDLED %s at visit ",ptyp); pr(v); printf("\n"); }
    if(gvisit()){ printf("ERR %s at visit ",why); pr(v); printf("\n"); return 1; }
    I c1=0; for(int i=m;i>=1;i--) c1=2*c1+d[i];
    if(c0==0) nR++; else if(m==m0-2) nA++; else if(m==m0+1) nC0++; else if(m==m0-1) nTop++;
    if(!un) cmp(v);
    v++; nev++;
    if(v>=nextp||v>=V){ { int lb=0; I vv=v; while(vv>1){ vv>>=1; lb++; } printf("v~2^%d (",lb); } pr(v); printf(") events=%ld [R %ld A %ld C0 %ld top %ld] m=%d DFA-viol=%ld | min nbr gap of gap<=1 = ",nev,nR,nA,nC0,nTop,m,nviol); pr(mincoll); printf(" ; interior consecutive pairs with min<=3: min of max = "); pr(minpair); printf(" ; min k0 at a bottom-pair C0 = "); pr(mink0p1); printf(" ; min|Delta| closing = "); pr(minDelta); printf(" (i=%d)\n",minDi); fflush(stdout); while(nextp<=v) nextp*=2; }
  }
  for(int t=0;t<8;t++) printf("%s:%ld ",tn[t],ntyp[t]);
  printf("CHARGEMAP checked %ld events, mismatches %ld, unhandled %ld\n",nchk,nbad,nun); return 0;
}
