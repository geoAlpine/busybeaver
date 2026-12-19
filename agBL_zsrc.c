/* agBL_zsrc.c -- agent BL. Machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * Where does Z come from at a (Pi) birth?
 * A (Pi) birth: Lemma C type-(ii) birth (A0 at c, T[c-1]=1, T[c+1..c+3]=110), w = T[c+4..] = (110)^m S_eff with m maximal,
 * m even and S_eff starts "10".  n = m+1 (odd).  x = c+3n is the end of S_eff's leading cells: S_eff = T[x+1..] when the
 * birth is the end of an LW chain of n blocks (types a1/c1/c2 of AGBH); in general we take x = c+3n.  Z = T[x+2..].
 * Snapshot: at every step where the head enters a cell right of the old right end in state D (a "D-record", the HOME
 * moment of agY_m1home, also G) the whole tape is copied.  At a (Pi) birth we test
 *   (CMP)  T[u] = 1 - Snap[u] for x+2 <= u <= pD-1  and T[u] = 0 for u >= pD,
 * where pD is the head cell of the last D-record (Snap[pD] = blank).  That is: Z is the cellwise complement of the
 * suffix of the last D-record tape (the HOME/G tape), with the blank end mapped to the "01" end.
 * Also: whether no cell >= x+2 was written since the end of the first left pass after the D-record (UNT), the token
 * list of Z, the HOME parse of the snapshot and which segment Z starts in.
 * Start: blank (default), HOMESPEC=a:k1,..:r, RAND=N (random HOMEs in I''' as agBJ_rob; OUT=1 outside I'''), T steps.
 * Machine-stepping is here in C.  Output is small (counts + first NPR exceptions). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT], sn[NT]; static long hi, lo, snlo, snhi, pD; static long long tD, tLP; static int haveSnap, lpDone;
static long long lw[NT]; static int snclass; /* 1 HOME, 2 G, 0 other */
static int classify(void){ long f=snlo; while(f<pD && !sn[f]) f++; long l=pD-1; while(l>=f && !sn[l]) l--; if(f>=pD || l!=pD-2) return 0;
  long q=f; int seen1=0, only2=1, n3=0; long lastg=-1; while(q<l){ long nx=q+1; while(!sn[nx]) nx++; long g=nx-q-1; if(g==1){ if(seen1||!only2) return 0; seen1=1; } else if(g==2){ } else if(g==3){ if(!seen1) only2=0; n3++; } else return 0; if(g!=2 && !seen1 && g!=3) return 0; lastg=g; q=nx; }
  if(lastg!=3) return 0; return seen1?1:2; }
 static unsigned char s2[NT]; static long s2lo, s2hi;
/* token dump of a buffer from cell a to its last 1 */
static void tdump(const unsigned char *b, long a, long last, long mark){ long p=a; int n=0; printf("   ");
  while(p<=last && n<400){ if(mark>=0 && p>=mark && p<mark+1) printf("|| "); long x=0,q=p; while(q+2<=last && b[q]==0&&b[q+1]==1&&b[q+2]==1){x++;q+=3;}
    if(q>last){ printf("E0(%ld) ",x); break; } if(b[q]==0&&b[q+1]==1&&q+1==last){ printf("E1(%ld) ",x); break; }
    if(b[q]==1){ printf("C(%ld) ",x-1); } else printf("H(%ld) ",x); if(mark>p && mark<=q) printf("|| "); p=q+1; n++; } puts(""); }
 /* last write time */
static int rq[8], rr[8]; static long rh[8]; static int rp;
#define PQ(i) rq[(rp-(i)+1)&7]
#define PR(i) rr[(rp-(i)+1)&7]
#define PH(i) rh[(rp-(i)+1)&7]
static char curname[512]; static int nprint, NPR;
static long long nU1HG[5], nViol[5], nViolC[5], nNotL_fail[5];
static long long nb[5], ncmp[5], nunt[5], nltok[5], ncmpfail[5], ninc[5], nuntinc[5], nblank[5];
/* tokens of Z from p (greedy as AGAD): print and classify membership in C(>=0)* (E1(0)|blank) and in L_tok */
static long lastone(void){ long l=hi+2; while(l>lo && !tp[l]) l--; return l; }
static int ztok(long p, char *out, int maxo, int *inC, int *inL){
  long last=lastone(); int o=0; out[0]=0; *inC=1; *inL=1; int prevHodd=0; int ntk=0;
  if(p>last){ snprintf(out,maxo,"blank"); return 0; }
  for(;;){ long x=0, q=p; while(q+2<=last && tp[q]==0&&tp[q+1]==1&&tp[q+2]==1){ x++; q+=3; }
    char tk[48];
    if(q>last){ snprintf(tk,48,"E0(%ld)",x); *inC=0; *inL=0; if(o<maxo-50) o+=sprintf(out+o,"%s",tk); return ntk; }
    if(tp[q]==0&&tp[q+1]==1&&q+1==last){ snprintf(tk,48,"E1(%ld)",x); if(x) { *inC=0; *inL=0; } if(o<maxo-50) o+=sprintf(out+o,"%s",tk); return ntk; }
    if(tp[q]==1){ snprintf(tk,48,"C(%ld)",x-1); if(x==0){ *inC=0; *inL=0; } prevHodd=0; p=q+1; }
    else { snprintf(tk,48,"H(%ld)",x); *inC=0; if(x%2==0 || prevHodd) *inL=0; prevHodd=1; p=q+1; }
    if(o<maxo-50) o+=sprintf(out+o,"%s ",tk); ntk++; } }
/* HOME parse of the snapshot: returns segment list as text and the index of the segment containing cell u */
static void homeparse(long u, char *out, int maxo){
  long f=snlo; while(f<pD && !sn[f]) f++; long l=pD-1; while(l>=f && !sn[l]) l--;
  int o=0; out[0]=0; long q=f; long a=0; int seg=0; long segstart=-1; long where=-1;
  /* gaps between 1s */
  long nx; int first=1; long run=0;
  o+=snprintf(out+o,maxo-o,"[");
  while(q<=l){ nx=q+1; while(nx<=l && !sn[nx]) nx++; if(nx>l) break; long g=nx-q-1;
    if(first){ if(g==2){ a++; } else if(g==1){ first=0; o+=snprintf(out+o,maxo-o,"a=%ld k:",a); segstart=nx; } else { o+=snprintf(out+o,maxo-o,"G? g=%ld ",g); first=0; segstart=nx; run=0; if(g==2) run=1; else if(g==3){ o+=snprintf(out+o,maxo-o," 0"); seg++; } } }
    else { if(g==2) run++; else if(g==3){ if(where<0 && u<=nx) where=seg; if(o<maxo-30) o+=snprintf(out+o,maxo-o," %ld",run); run=0; seg++; } else { o+=snprintf(out+o,maxo-o," ?%ld",g); } }
    q=nx; }
  if(o<maxo-60) o+=snprintf(out+o,maxo-o,"] last1=%ld pD=%ld Zstart in seg %ld (of %d)",l,pD,where,seg);
  (void)segstart; }

typedef struct { char key[240]; long long n; } KV2; static KV2 kv2[1<<14];
static void bump2(const char*k){ unsigned hs=5381; for(const char*q=k;*q;q++) hs=hs*33+*q; int i=hs%(1<<14); while(kv2[i].n&&strcmp(kv2[i].key,k)) i=(i+1)%(1<<14); if(!kv2[i].n) strncpy(kv2[i].key,k,239); kv2[i].n++; }
/* split Z at the last cell written after tLP: pattern of the touched tokens, then the class of the rest */
static void splitkey(long z, int typ, int n, char *key, int maxk){
  long last=lastone(); long us=-1; for(long u=z;u<=last+2;u++) if(lw[u]>tLP) us=u;
  int u1=1; for(long u=z-1;u<=last+2;u++) if(lw[u]>tLP){ u1=0; break; }
  int o=snprintf(key,maxk,"type %d n%s7 D-rec:%s x+1:%s ",typ,n<7?"<":n==7?"=":">",snclass==1?"HOME":snclass==2?"G":"other",u1?"untouched":"written"); long p=z; int ntk=0, inU=0, uC=1;
  if(us<0){ o+=snprintf(key+o,maxk-o,"(untouched) "); inU=1; }
  for(;;){ if(p>last){ o+=snprintf(key+o,maxk-o,"blank"); break; }
    long x=0,q=p; while(q+2<=last && tp[q]==0&&tp[q+1]==1&&tp[q+2]==1){x++;q+=3;}
    char tk[40]; int endt=0; long v;
    if(q>last){ v=x; snprintf(tk,40,"E0(%s)",x<=3?(char[]){'0'+x,0}:(x%2?"o":"e")); endt=1; }
    else if(tp[q]==0&&tp[q+1]==1&&q+1==last){ v=x; snprintf(tk,40,"E1(%s)",x<=3?(char[]){'0'+x,0}:(x%2?"o":"e")); endt=1; }
    else if(tp[q]==1){ v=x-1; if(v<0) strcpy(tk,"C(-1)"); else snprintf(tk,40,"C(%s)",v<=3?(char[]){'0'+v,0}:(v%2?"o":"e")); }
    else { v=x; snprintf(tk,40,"H(%s)",v<=3?(char[]){'0'+v,0}:(v%2?"o":"e")); }
    (void)v;
    if(!inU){ if(o<maxk-50) o+=snprintf(key+o,maxk-o,"%s ",tk); }
    else { if(tk[0]!='C' || !strcmp(tk,"C(-1)")) if(!endt || strcmp(tk,"E1(0)")) uC=0; }
    if(endt) break; p=q+1; ntk++;
    if(!inU && p>us){ inU=1; o+=snprintf(key+o,maxk-o,"| "); } }
  o+=snprintf(key+o,maxk-o," rest:%s",uC?"C*E1(0)":"OTHER"); }
static void run(long long T, long h, int q){
  long cn=0, cx=0; int ct=4; for(int i=0;i<8;i++){ rq[i]=-1; rh[i]=-99; }
  haveSnap=0; lpDone=0;
  if(q==3){ snlo=lo; snhi=hi; memcpy(sn+lo, tp+lo, (size_t)(hi-lo+1)); pD=h; tD=0; haveSnap=1; snclass=classify(); }
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT t=%lld start %s\n",t,curname); return; }
    if(q==0&&r==1){
      if(PQ(1)==1&&PR(1)==0&&PH(1)==h+1 && PQ(2)==2&&PR(2)==0&&PH(2)==h+2 && PQ(3)==0&&PR(3)==1&&PH(3)==h+3) cn++;
      else { cn=1; cx=h; ct=4;
        if(PQ(1)==1&&PR(1)==0&&PH(1)==h+1 && PQ(2)==0&&PR(2)==0&&PH(2)==h && PQ(3)==4&&PR(3)==1&&PH(3)==h-1) ct=1;
        else if(PQ(1)==3&&PR(1)==0&&PH(1)==h+1) ct=0;
        else if(PQ(1)==4&&PR(1)==1&&PH(1)==h-1 && PQ(2)==3&&PR(2)==1&&PH(2)==h-2){
          if(PQ(3)==4&&PR(3)==0&&PH(3)==h-3) ct=2; else if(PQ(3)==1&&PR(3)==1&&PH(3)==h-3) ct=3; } } }
    if(q==0&&r==0&&tp[h-1]==1&&tp[h+1]==1&&tp[h+2]==1&&tp[h+3]==0){ long c=h;
      int ok = PQ(1)==1&&PR(1)==0&&PH(1)==c+1 && PQ(2)==2&&PR(2)==0&&PH(2)==c+2 && PQ(3)==0&&PR(3)==1&&PH(3)==c+3 && cx-3*cn==c;
      int typ = ok ? ct : 4;
      long p=c+4; int m=0; while(tp[p]==1&&tp[p+1]==1&&tp[p+2]==0){ m++; p+=3; }
      if(m%2==0 && tp[p]==1 && tp[p+1]==0){ /* (Pi) birth; p = x+1 */
        nb[typ]++; long z=p+1; int cmp=haveSnap, unt=haveSnap&&lpDone;
        if(haveSnap){ for(long u=z; u<=hi+2; u++){ int want = (u<pD) ? (u>=snlo&&u<=snhi ? 1-sn[u] : 1) : 0; if(tp[u]!=want){ cmp=0; break; } }
          if(unt) for(long u=z; u<=hi+2; u++) if(lw[u]>tLP){ unt=0; break; } }
        char zt[600]; int inC, inL; ztok(z, zt, 560, &inC, &inL);
        if(cmp) ncmp[typ]++; else ncmpfail[typ]++; if(unt) nunt[typ]++; if(inL) nltok[typ]++; if(inC) ninc[typ]++; if(unt&&inC) nuntinc[typ]++; if(!strcmp(zt,"blank")) nblank[typ]++;
        if(lpDone){ int u1=1; for(long u=z-1;u<=hi+2;u++) if(lw[u]>tLP){ u1=0; break; } int hg=(snclass==1||snclass==2); nU1HG[typ]+= (u1&&hg); if(u1&&hg&&!inL) nViol[typ]++; if(u1&&hg&&!inC){ nViolC[typ]++; if(getenv("PRVIOL")){ char hp[3000]; homeparse(z,hp,2990); printf("VIOL [%s t=%lld] type %d n=%d tD=%lld tLP=%lld Z=%s\n  snap %s\n",curname,t,typ,m+1,tD,tLP,zt,hp); long f2=s2lo; while(!s2[f2]) f2++; long l2=s2hi+2; while(!s2[l2]) l2--; printf("  tLP tape:\n"); tdump(s2,f2,l2,z); } } if(!inL && !(u1&&hg)) nNotL_fail[typ]++; }
        if(lpDone && strcmp(zt,"blank")){ char key[240]; splitkey(z,typ,m+1,key,236); bump2(key); }
        if(getenv("ONLYOTHER") && snclass!=0) ; else if(getenv("ALL") ? nprint<NPR : ((!unt || !inC) && strcmp(zt,"blank") && nprint<NPR)){ nprint++; char hp[2000]; if(haveSnap) homeparse(z,hp,1990); else strcpy(hp,"no snapshot");
          long long mx=0; for(long u=z;u<=hi+2;u++) if(lw[u]>mx) mx=lw[u];
          if(getenv("DUMP")){ long f=lo; while(!tp[f]) f++; long l=lastone(); printf("   birth tape (|| = Z start), from first 1 at %ld:\n",f); tdump(tp,f,l,z); if(lpDone){ long f2=s2lo; while(!s2[f2]) f2++; long l2=s2hi+2; while(!s2[l2]) l2--; printf("   tape at tLP from %ld:\n",f2); tdump(s2,f2,l2,z);} }
          printf("[%s t=%lld] type %d n=%d x=%ld CMP=%d UNT=%d inC=%d inL=%d tD=%lld tLP=%lld maxw(Z)=%lld | Z=%s\n   snap %s\n",curname,t,typ,m+1,p-1,cmp,unt,inC,inL,tD,tLP,mx,zt,hp); } }
    }
    rp=(rp+1)&7; rq[rp]=q; rr[rp]=r; rh[rp]=h;
    if(tp[h]!=W[q][r] || 1){ lw[h]=t; }
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r];
    if(h>hi){ hi=h; if(q==3){ /* D-record: snapshot */ snlo=lo; snhi=hi; memcpy(sn+lo, tp+lo, (size_t)(hi-lo+1)); pD=h; tD=t; haveSnap=1; lpDone=0; snclass=classify(); } }
    if(h<lo) lo=h;
    /* end of the first left pass after the snapshot: the head reaches the leftmost written region (within 1 of lo) */
    if(haveSnap && !lpDone && h<=lo+1){ lpDone=1; tLP=t; s2lo=lo; s2hi=hi; memcpy(s2+lo,tp+lo,(size_t)(hi-lo+1)); }
    if(h<64||h>NT-64){ return; }
  } }
static long put(long p, const char *s){ for(;*s;s++) tp[p++]=*s-'0'; return p; }
static void home(int a, int *k, int m, int r, long *ph){ long p=NT/4; lo=p; p=put(p,"1"); for(int i=0;i<a;i++) p=put(p,"001"); p=put(p,"01");
  for(int i=0;i<m;i++){ for(int j=0;j<k[i];j++) p=put(p,"001"); p=put(p,"0001"); } for(int i=0;i<r;i++) p=put(p,"0001"); p=put(p,"0");
  hi=p; *ph=p; }
static unsigned long long rs=88172645463325252ULL; static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (unsigned)(rs>>11); }
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000"); NPR=getenv("NPR")?atoi(getenv("NPR")):20;
  if(getenv("SEED")) rs=strtoull(getenv("SEED"),0,10)*2654435761ULL+1;
  if(getenv("RAND")){ int N=atoi(getenv("RAND")); int KMAX=getenv("KMAX")?atoi(getenv("KMAX")):20;
    for(int it=0;it<N;it++){ memset(tp, 0, NT); memset(lw,0,sizeof(long long)*NT); int m=1+rnd()%10, k[16]; for(int i=0;i<m;i++) k[i]=2*(rnd()%(KMAX/2+1));
      if(k[0]==0 && !getenv("OUT")) k[0]=2; int oddpos=-1; if(!getenv("NOODD") && rnd()%2){ oddpos=rnd()%m; k[oddpos]+=1; } if(getenv("OUT")) for(int i=0;i<m;i++) if(rnd()%3==0) k[i]^=1;
      int a=rnd()%25; if(k[0]%2 && a<2) a=2+rnd()%10; int r=rnd()%15; long h; home(a,k,m,r,&h); int o=sprintf(curname,"HOME(%d,[",a); for(int i=0;i<m;i++) o+=sprintf(curname+o,i?",%d":"%d",k[i]); sprintf(curname+o,"],%d)",r); run(T,h,3); } }
  else if(getenv("HOMESPEC")){ int a,r,k[64],m=0; char buf[512]; strcpy(buf,getenv("HOMESPEC")); char*s1=strchr(buf,':'); *s1=0; a=atoi(buf); char*s2=strchr(s1+1,':'); *s2=0; r=atoi(s2+1);
    for(char*tk=strtok(s1+1,",");tk;tk=strtok(0,",")) k[m++]=atoi(tk); long h; home(a,k,m,r,&h); strcpy(curname,getenv("HOMESPEC")); run(T,h,3); }
  else { long h=NT/2; lo=hi=h; strcpy(curname,"blank"); run(T,h,0); }
  const char*nm[]={"b","a1","c1","c2","other"};
  for(int i=0;i<5;i++) if(nb[i]) printf("type %-5s (Pi) births %lld | Z blank %lld | UNT (Z unwritten since end of 1st left pass after last D-record) %lld | Z in C(>=0)*E1(0) %lld | UNT&inC %lld | Z in L_tok %lld\n",nm[i],nb[i],nblank[i],nunt[i],ninc[i],nuntinc[i],nltok[i]);
  for(int i=0;i<5;i++) if(nb[i]) printf("type %d: U1 (cells >= x+1 unwritten since tLP) and last D-record HOME/G: %lld | of these Z not in L_tok: %lld, Z not in C(>=0)*E1(0)|blank: %lld | Z not in L_tok with U1&HG failing: %lld\n",i,nU1HG[i],nViol[i],nViolC[i],nNotL_fail[i]);
  for(int i=0;i<(1<<14);i++) if(kv2[i].n) printf("SPLIT %lld %s\n",kv2[i].n,kv2[i].key);
  return 0; }
