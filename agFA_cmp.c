/* agFA_cmp.c (agent FA): one Ms visit (cells) vs one G visit on every small E record; PRED-DISAGREE lists states where the domain predicate predbad disagrees with "G = Ms". usage: agFA_cmp MMAX KMAX [x] */
/* fa_cmp.c: one visit of Ms (cell level, rules of agEX_rules.rule Part 1, logic copied from agEX_mc.c) vs one visit of G
 * (logic copied from agEX_gc.c), on every small E record.  Prints mismatches / stuck classes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 4096
static unsigned char tp[N]; static long lo,hi,h;
static inline int c(long x){ return (x<0||x>=N)?0:tp[x]; }
static inline void wr(long x,int v){ tp[x]=v; if(x<lo)lo=x; if(x>hi)hi=x; }
static void put(long p,const char*q){ for(int i=0;q[i];i++) wr(p+i,q[i]-'0'); }
static long last1(void){ long x=hi; while(x>=lo&&!tp[x])x--; return x; }
static long sr(void){ long n=0; while(c(h)==0&&c(h+1)==1){ wr(h,1); wr(h+1,0); h+=2; n++; } return n; }
static char why[64];
/* returns 0 ok, 1 stuck; tape in tp, lo..last1 */
static int msvisit(void){
  long e1=last1(); int steps=0;
  for(;;){ if(++steps>100000){strcpy(why,"loop");return 1;}
    if(c(h)==0){
      if(h>e1){
        if(c(h-2)==1&&c(h-1)==0){ put(h-1,"10110"); h=h-1; e1=last1(); continue; }
        if(c(h-4)==0&&c(h-3)==1&&c(h-2)==1&&c(h-1)==1&&h-4>=lo){ put(h-4,"10110110"); h=h-4; e1=last1(); continue; }
        strcpy(why,"right end"); return 1; }
      if(c(h+1)==1){ sr(); continue; }
      if(c(h+1)==0&&c(h+2)==1){ put(h,"111"); h+=3; sr(); continue; }
      if(c(h+1)==0&&c(h+2)==0&&c(h+3)==1){ put(h,"1110"); h+=4; sr(); continue; }
      if(c(h+1)==0&&c(h+2)==0&&c(h+3)==0&&c(h+4)==1){ strcpy(why,"HALT 00001"); return 1; }
      strcpy(why,"E reads 0"); return 1;
    } else {
      int leftblank=(h-1<lo)||(h-1==lo&&c(lo)==0);
      if(leftblank){ put(h-2,"010"); h-=2; break; }
      if(h-1==lo&&c(lo)==1){ put(h-4,"01001"); h-=4; break; }
      if(c(h-1)==0&&c(h-2)==1&&h-2>=lo){ long n=0; while(c(h-2*n-1)==0&&c(h-2*n-2)==1&&h-2*n-2>=lo) n++;
        long b=h-2*n; wr(b,1); for(long i=0;i<n;i++){ wr(b+2*i+1,1); wr(b+2*i+2,0);} h=b; continue; }
      if(c(h-1)==1&&c(h-2)==0&&h-2>=lo){ long n=0; while(c(h-2*n-1)==1&&c(h-2*n-2)==0&&h-2*n-2>=lo) n++;
        long b=h-2*n; wr(b,1); for(long i=0;i<n;i++){ wr(b+2*i+1,0); wr(b+2*i+2,1);} h=b; continue; }
      if(c(h-1)==1&&c(h-2)==1&&c(h-3)==1&&h-3>=lo){ put(h-3,"1101"); h-=3; continue; }
      if(c(h-1)==1&&c(h-2)==1&&c(h-3)==0&&c(h+1)==1&&h-3>=lo){ put(h-3,"11010"); h-=3; continue; }
      strcpy(why,"E reads 1"); return 1;
    }
  }
  if(h!=lo||c(h)!=0){ strcpy(why,"not E record"); return 1; }
  return 0;
}
/* G (from agEX_gc.c) */
static long P[64],P2[64]; static int D[64],D2[64]; static int m; static long glo,E;
static int gvisit(void){
  int i=1;
  while(i<=m && D[i]==0){ int adj=(i<m && P[i+1]==P[i]+1); if(!adj){ i++; continue; }
    if(D[i+1]!=0){strcpy(why,"G nf01");return 1;}
    if(i+1<m && P[i+2]==P[i+1]+1){strcpy(why,"G 000");return 1;}
    i+=2; }
  int top=i-1; int md; long newd=-1;
  if(i>m){ md=1; newd=E+3; } else { md=0; D[i]=0; }
  { int nseg=0; int st[64],sk[64]; int a=1;
    while(a<=top){ int adj=(a<m && P[a+1]==P[a]+1); if(adj && a+1<=top){ st[nseg]=a; sk[nseg]=2; nseg++; a+=2; } else { st[nseg]=a; sk[nseg]=1; nseg++; a++; } }
    for(int s=nseg-1;s>=0;s--){ int a2=st[s];
      if(sk[s]==1){ D[a2]=1; P[a2]+= md==0?4:2; }
      else if(md==0){ D[a2]=1; D[a2+1]=0; P[a2+1]+=2; md=1; }
      else { D[a2]=-1; D[a2+1]=-1; md=0; } } }
  if(md==0) glo-=2; else glo-=3;
  int n2=0; if(md==1){ P2[++n2]=glo+2; D2[n2]=0; }
  for(int a=1;a<=m;a++) if(D[a]>=0){ P2[++n2]=P[a]; D2[n2]=D[a]; }
  if(newd>=0){ P2[++n2]=newd; D2[n2]=1; E=newd; }
  for(int a=2;a<=n2;a++){ long p=P2[a]; int dd=D2[a]; int b=a-1; while(b>=1&&P2[b]>p){P2[b+1]=P2[b];D2[b+1]=D2[b];b--;} P2[b+1]=p; D2[b+1]=dd; }
  m=0; for(int a=1;a<=n2;a++){ if(a<n2 && D2[a]==0 && D2[a+1]==1 && P2[a+1]==P2[a]+1){ a++; continue; } P[++m]=P2[a]; D[m]=D2[a]; }
  for(int a=1;a<=m;a++) if(D[a]==1&&P[a]>E) E=P[a];
  while(m>0 && D[m]==0 && P[m]>=E){ if(P[m]==E){ E=P[m]-1; } m--; }
  for(int a=1;a<=m;a++){ long off=P[a]-glo-(a-1); if(off<0||(off&1)){strcpy(why,"G parity");return 1;} if(a>1 && P[a]<=P[a-1]){strcpy(why,"G order");return 1;} }
  return 0;
}
static void gtape(char*s){ long x=glo; int n=0; for(int i=1;i<=m;i++){ for(;x<P[i];x+=2){s[n++]='0';s[n++]='1';} s[n++]='0'+D[i]; x=P[i]+1; } for(;x<=E;x+=2){s[n++]='0';s[n++]='1';} s[n]=0; }

static int predbad(int mm,int*kk,int*dd,char*cls){
  for(int i=1;i<mm;i++) if(kk[i]==0&&dd[i]==1&&dd[i+1]==1){strcpy(cls,"11");return 1;}
  int j=1; while(j<=mm&&dd[j]==0) j++;
  /* segments below j */
  int st[64],sk[64],ns=0; int a=1;
  while(a<j){ if(a+1<j && kk[a]==0){ if(a+2<=mm && kk[a+1]==0 && a+2<j+1 && dd[a+2]==0){strcpy(cls,"000");return 1;} st[ns]=a;sk[ns]=2;ns++;a+=2;} else {st[ns]=a;sk[ns]=1;ns++;a++;} }
  for(int s=0;s+1<ns;s++) if(sk[s]==1&&kk[st[s]]==1&&sk[s+1]==2){strcpy(cls,"Z1ZZ");return 1;}
  if(j>mm && ns>=2 && sk[ns-1]==1 && kk[st[ns-1]]==1 && sk[ns-2]==1 && kk[st[ns-2]]==1){strcpy(cls,"RZ1Z1");return 1;}
  cls[0]=0; return 0;
}
int main(int argc,char**argv){
  int MM=atoi(argv[1]), KM=atoi(argv[2]);
  long tot=0,okk=0,mism=0,both=0,msst=0,gst=0;
  int kk[16],dd[16];
  for(int mm=0;mm<=MM;mm++){
    long ncomb=1; for(int i=0;i<=mm;i++) ncomb*=KM+1; ncomb<<=mm;
    for(long code=0;code<ncomb;code++){
      long x=code; for(int i=0;i<=mm;i++){ kk[i]=x%(KM+1); x/=KM+1; } for(int i=1;i<=mm;i++){ dd[i]=x&1; x>>=1; }
      if(kk[0]<1) continue;
      int bad=0; if(mm>0 && dd[mm]==0 && kk[mm]==0) bad=1;
      for(int i=1;i<mm;i++) if(kk[i]==0 && dd[i]==0 && dd[i+1]==1) bad=1;  /* not greedy parse */
      if(bad) continue;
      int has11=0; for(int i=1;i<mm;i++) if(kk[i]==0&&dd[i]==1&&dd[i+1]==1) has11=1;
      /* build tape */
      char s[2048]; int n=0; for(int t=0;t<kk[0];t++){s[n++]='0';s[n++]='1';}
      for(int i=1;i<=mm;i++){ s[n++]='0'+dd[i]; for(int t=0;t<kk[i];t++){s[n++]='0';s[n++]='1';} } s[n]=0;
      memset(tp,0,N); lo=hi=1000; h=1000; put(1000,s); lo=1000;
      /* G state */
      m=mm; glo=1000; long px=1000+2*kk[0]; for(int i=1;i<=mm;i++){ P[i]=px; D[i]=dd[i]; px+=1+2*kk[i]; } E=1000+n-1;
      tot++;
      char w1[64]; int r1=msvisit(); strcpy(w1,why);
      char w2[64]; int r2=gvisit(); strcpy(w2,why);
      char a[4096],b[4096];
      if(!r1){ long e=last1(); int q=0; for(long y=lo;y<=e;y++) a[q++]='0'+tp[y]; a[q]=0; }
      if(!r2) gtape(b);
      int same = (!r1&&!r2&&strcmp(a,b)==0&&lo==glo);
      { char cls[16]; int pb=predbad(mm,kk,dd,cls); static long tab[2][2]; tab[pb][!same]++;
        if(pb!=!same){ printf("PRED-DISAGREE pb=%d same=%d cls=%s : k0=%d",pb,same,cls,kk[0]); for(int i=1;i<=mm;i++) printf(" %d:%d",dd[i],kk[i]); printf("\n"); }
        if(code==ncomb-1&&mm==MM) printf("TAB good&same %ld good&diff %ld bad&same %ld bad&diff %ld\n",tab[0][0],tab[0][1],tab[1][0],tab[1][1]); }
      if(same){okk++; continue;}
      if(r1&&r2){ both++; if(argc>3) printf("BOTHSTUCK %s | %s : %s\n",w1,w2,s); continue; }
      if(r1){ msst++; printf("MSSTUCK(%s) has11=%d : k0=%d",w1,has11,kk[0]); for(int i=1;i<=mm;i++) printf(" %d:%d",dd[i],kk[i]); printf("  G=%s\n", r2?w2:"ok"); continue; }
      if(r2){ gst++; printf("GSTUCK(%s) has11=%d : k0=%d",w2,has11,kk[0]); for(int i=1;i<=mm;i++) printf(" %d:%d",dd[i],kk[i]); printf("\n"); continue; }
      mism++; printf("MISMATCH has11=%d : k0=%d",has11,kk[0]); for(int i=1;i<=mm;i++) printf(" %d:%d",dd[i],kk[i]); printf("\n   ms=%s lo=%ld\n   g =%s lo=%ld\n",a,lo,b,glo);
    }
  }
  printf("total %ld same %ld bothstuck %ld msstuck_only %ld gstuck_only %ld mismatch %ld\n",tot,okk,both,msst,gst,mism);
}
