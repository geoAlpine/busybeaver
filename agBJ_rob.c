/* agBJ_rob.c -- agent BJ. Machine #1. Robustness of the S-condition of AGBJ §2 on real runs (blank, one HOME, random HOMEs).
 * At every Lemma C type-(ii) birth (chain type as agBH_gchk) writes w = (110)^m S_eff with m maximal and classifies:
 *   PI : m even and S_eff starts 10 (n_eff = m+1 odd)  -- the only class with bad words to depth 30 (AGBJ §2);
 *   EV : m odd and S_eff starts 111 (n_eff even; R = C(even) C(-1)..., the M2 class);  other.
 * For PI and EV births the life is run on a copy of w (blank after the tape end): BAD = (H_E0) broken (or halt / runaway),
 * P7/P9 reached, E1 sweep returned A, and whether the life reached the end of w (last 1).  Token signature of Z (after S_eff = 10).
 * Env as agBH_gchk (T, HOMESPEC, RAND, SEED, KMAX, NOODD) plus OUT=1 (random HOMEs outside I''': k1 = 0 allowed, parities flipped), NPR. */
/* (based on agBH_gchk.c) agBH_gchk.c -- agent BH. Checks the chain lemma and the turn conditions (GA), (GC), (GC2) of AGBH §4 at every
 * Lemma C type-(ii) birth, and cross-checks them against (M1)-(M3) computed directly from the tape (agBE_cover classes:
 * a birth violates M1-M3 iff its class is 10, Ce or Hx).
 * Start: blank (default), or HOME(a,k,r) (env HOMESPEC="a:k1,k2,...:r"), or RAND=N random HOMEs in I''' (seed SEED),
 * each run for T steps (env T) or until the head leaves the array.
 * Output: per start type counts, violations of G and of M, disagreements between "G violated" and "M violated".
 *  (GA)  type a1: n odd; S' = T[x+2..] is blank (then n >= 3), or starts 11, or is "1" then blank, or starts 100.
 *  (GC)  type c1: S = T[x+1..] does not start 11; if S starts 10 and n is odd then S = 1 (0111)^m 01 then blank.
 *  (GC2) type c2: S starts 0.
 *  type b: nothing (proved).  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT]; static long hi, lo;
static int tok1(long *p, long *val){ long q=*p, x=0; while(tp[q]==0&&tp[q+1]==1&&tp[q+2]==1){ x++; q+=3; }
  int z=1; for(long u=q;u<=hi;u++) if(tp[u]){ z=0; break; } if(z){ *val=x; *p=q; return 3; }
  if(tp[q]==0&&tp[q+1]==1){ int z2=1; for(long u=q+2;u<=hi;u++) if(tp[u]){ z2=0; break; } if(z2){ *val=x; *p=q+2; return 2; } }
  if(tp[q]==1){ *val=x-1; *p=q+1; return 0; } *val=x; *p=q+1; return 1; }
static int mviol(long c){ /* 1 if this birth violates M1, M2 or M3 */
  if(tp[c+4]==0) return 0; if(tp[c+5]==0) return 1;
  long p=c+6, v1, v2; int t1=tok1(&p,&v1);
  if(t1==0) return v1>=0 && v1%2==0;
  if(t1!=1 || v1%2==0) return 0;
  long p2=p; int t2=tok1(&p2,&v2); if(!(t2==0&&v2==-1)) return 0;
  long vv; int tt; for(;;){ tt=tok1(&p2,&vv); if(!(tt==0&&vv==0)) break; }
  return !(tt==2&&vv==0); }
static int blank_from(long p){ for(long u=p;u<=hi+1;u++) if(tp[u]) return 0; return 1; }
static int ftail(long p){ /* tp[p..] = (0111)^m 01 then blank */
  while(tp[p]==0&&tp[p+1]==1&&tp[p+2]==1&&tp[p+3]==1) p+=4; return tp[p]==0&&tp[p+1]==1&&blank_from(p+2); }

static void abst(long p, char *out, int maxt){ out[0]=0; for(int i=0;i<maxt;i++){ long v; long p0=p; int t=tok1(&p,&v);
    const char *nm = t==0?"C":t==1?"H":t==2?"E1":"E0"; char vs[16];
    if(v<=0) sprintf(vs,"%ld",v); else strcpy(vs, v%2?"o":"e");
    sprintf(out+strlen(out),"%s(%s)",nm,vs); if(t>=2) return; if(p==p0) return; }
  strcat(out,".."); }
typedef struct { char key[160]; long n; } KV; static KV kv[4096]; static int nkv;
static void bump(const char*k){ for(int i=0;i<nkv;i++) if(!strcmp(kv[i].key,k)){ kv[i].n++; return; } if(nkv<4096){ strcpy(kv[nkv].key,k); kv[nkv].n=1; nkv++; } }
static long cnt[8], gv[8], mv[8], dis[8];  /* by type: 0 b, 1 a1, 2 c1, 3 c2, 4 other */
static int rq[8], rr[8]; static long rh[8]; static int rp;
#define PQ(i) rq[(rp-(i)+1)&7]
#define PR(i) rr[(rp-(i)+1)&7]
#define PH(i) rh[(rp-(i)+1)&7]
static long homeidx; static long lemfail; static int nprint; static char curname[512];

/* life of the pair on a copy of w = T[c+4..hi]: returns 1 if (H_E0) breaks; sets *far (max offset reached - offset of
   the last 1 of w), *pts (number of P7/P9 starts), *e1a (E1 sweep returned A) */
static unsigned char lb[1<<22];
static int life(long c, long *far, int *pts, int *e1a, long *steps){
  long L=hi+2-(c+4); if(L<1) L=1; if(L>(1<<21)) { *far=-999999; return -1; }
  const long o=8; memset(lb,0,(size_t)(L+o+4096)); lb[o-1]=1; lb[o]=1; lb[o+1]=0; lb[o+2]=0; lb[o+3]=1;
  long last=0; for(long i=0;i<L;i++){ lb[o+4+i]=tp[c+4+i]; if(tp[c+4+i]) last=4+i; }
  long h=o+4; int q=3, open=0, kind=0, bad=0, oe1=0; long mx=h; *pts=0; *e1a=0;
  long lim=L+o+4000;
  for(long s=0;s<200000000;s++){ if(h<=o){ *steps=s; break; }
    int r=lb[h]; if(Nx[q][r]<0){ bad=2; break; }
    int mv=M[q][r];
    if(h==o+5&&mv>0){ open=1; kind=0; oe1=(q==4&&r==1);
      if(q==4&&r==0&&!lb[o+1]&&!lb[o+3]&&!lb[o+4]){ kind=1; (*pts)++; } }
    lb[h]=W[q][r]; h+=mv; q=Nx[q][r]; if(h>mx) mx=h; if(h>=lim){ bad=3; break; }
    if(mv<0&&h==o+5&&open){ open=0; if(oe1&&q==0) *e1a=1; if(kind&&(q==1||q==3)) bad=1; } }
  *far=(mx-o)-last; return bad; }
typedef struct { char key[200]; long long n; } KV2; static KV2 kv2[1<<16];
static void bump2(const char*k){ unsigned hs=5381; for(const char*z=k;*z;z++) hs=hs*33+*z; int i=hs%(1<<16); while(kv2[i].n&&strcmp(kv2[i].key,k)) i=(i+1)%(1<<16); if(!kv2[i].n) strncpy(kv2[i].key,k,199); kv2[i].n++; }
/* full token scan of Z_tok (from cell p to the last 1): flags 1 = H(even) token, 2 = C(-1)C(-1), 4 = H H adjacent;
   end: 0 E1(0), 1 E1(x>0), 2 E0(x) with x == n-2, 3 other E0 */
static int zscan(long p, int n, int *endt, long *ntok){ long last=hi+2; while(last>=p && !tp[last]) last--; int fl=0, prev=0, pre3=0; *ntok=0; /* pre3 tracks the prefix C(e) C(e) C(-1) */
  for(;;){ long x=0, q=p; while(q+2<=last && tp[q]==0&&tp[q+1]==1&&tp[q+2]==1){ x++; q+=3; }
    if(q>last){ *endt = (x==n-2)?2:3; return fl; }
    if(tp[q]==0&&tp[q+1]==1&&q+1==last){ *endt = x==0?0:1; return fl; }
    int cur; if(tp[q]==1){ cur = x==0 ? 1 : 2; p=q+1; } else { cur=3; if(x%2==0) fl|=1; p=q+1; }
    if(cur==1) fl|=8;
    if(*ntok<2 && cur==2 && (x-1)%2==0 && pre3==*ntok) pre3++; if(*ntok==2 && cur==1 && pre3==2) fl|=16;
    if(cur==1&&prev==1) fl|=2; if(cur==3&&prev==3) fl|=4; prev=cur; (*ntok)++; } }
static long long zf[8][3][4][32]; static int nzpr;
static long long cls[8][4], badn[8][4], ptsn[8][4], e1an[8][4], reachend[8][4]; /* type x class(0 PI,1 EV,2 other) */
static int rq[8], rr[8]; static long rh[8]; static int rp;
#define PQ(i) rq[(rp-(i)+1)&7]
#define PR(i) rr[(rp-(i)+1)&7]
#define PH(i) rh[(rp-(i)+1)&7]
static char curname[512]; static int nprint, NPR;
static void run(long long T, long h, int q){
  long cn=0, cx=0; int ct=4; for(int i=0;i<8;i++){ rq[i]=-1; rh[i]=-99; }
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
      long p=c+4; int m=0; while(tp[p]==1&&tp[p+1]==1&&tp[p+2]==0){ m++; p+=3; } /* w = (110)^m S_eff */
      int k = (m%2==0 && tp[p]==1 && tp[p+1]==0) ? 0 : (m%2==1 && tp[p]==1 && tp[p+1]==1 && tp[p+2]==1) ? 1 : 2;
      cls[typ][k]++;
      if(k<2){ long far; int pts, e1a; long st=0; int b=life(c,&far,&pts,&e1a,&st); if(b) badn[typ][k]++; if(pts) ptsn[typ][k]++; if(e1a) e1an[typ][k]++; if(far>=0) reachend[typ][k]++;
        if(k==0){ int et; long nt; int fl=zscan(p+1, m+1, &et, &nt); zf[typ][b?1:0][et][fl]++; if(((fl&~4)||et==1) && getenv("ZPR") && nzpr<atoi(getenv("ZPR"))){ nzpr++; printf("ZX [%s t=%lld] type %d n=%d end %d fl %d S..=",curname,t,typ,m+1,et,fl); for(long u=p;u<p+300&&u<=hi+1;u++) putchar('0'+tp[u]); puts(""); } char key[220], ab[200]; abst(p+2,ab,6); snprintf(key,220,"PI type %d m=%s Z=%s life:%s%s%s",typ,m==0?"0":"even>0",ab,b?"BAD":"ok",pts?" P7/P9":"",far>=0?" reaches-end":""); bump2(key); }
        if((b || (k==0 && pts)) && nprint<NPR){ nprint++; printf("[%s t=%lld] class %d type %d m=%d bad=%d pts=%d far=%ld w=",curname,t,k,typ,m,b,pts,far); for(long u=c+4;u<c+4+100&&u<=hi+1;u++) putchar('0'+tp[u]); puts(""); } }
    }
    rp=(rp+1)&7; rq[rp]=q; rr[rp]=r; rh[rp]=h;
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r]; if(h>hi) hi=h; if(h<lo) lo=h; if(h<64||h>NT-64){ return; }
  } }
static long put(long p, const char *s){ for(;*s;s++) tp[p++]=*s-'0'; return p; }
static void home(int a, int *k, int m, int r, long *ph){ long p=NT/4; lo=p; p=put(p,"1"); for(int i=0;i<a;i++) p=put(p,"001"); p=put(p,"01");
  for(int i=0;i<m;i++){ for(int j=0;j<k[i];j++) p=put(p,"001"); p=put(p,"0001"); } for(int i=0;i<r;i++) p=put(p,"0001"); p=put(p,"0");
  hi=p; *ph=p; }
static unsigned long long rs=88172645463325252ULL; static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (unsigned)(rs>>11); }
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000"); NPR=getenv("NPR")?atoi(getenv("NPR")):20;
  if(getenv("SEED")) rs=strtoull(getenv("SEED"),0,10)*2654435761ULL+1;
  if(getenv("RAND")){ int N=atoi(getenv("RAND")); int KMAX=getenv("KMAX")?atoi(getenv("KMAX")):20;
    for(int it=0;it<N;it++){ memset(tp, 0, NT); int m=1+rnd()%10, k[16]; for(int i=0;i<m;i++) k[i]=2*(rnd()%(KMAX/2+1));
      if(k[0]==0 && !getenv("OUT")) k[0]=2; int oddpos=-1; if(!getenv("NOODD") && rnd()%2){ oddpos=rnd()%m; k[oddpos]+=1; } if(getenv("OUT")) for(int i=0;i<m;i++) if(rnd()%3==0) k[i]^=1;
      int a=rnd()%25; if(k[0]%2 && a<2) a=2+rnd()%10; int r=rnd()%15; long h; home(a,k,m,r,&h); int o=sprintf(curname,"HOME(%d,[",a); for(int i=0;i<m;i++) o+=sprintf(curname+o,i?",%d":"%d",k[i]); sprintf(curname+o,"],%d)",r); run(T,h,3); } }
  else if(getenv("HOMESPEC")){ int a,r,k[64],m=0; char buf[512]; strcpy(buf,getenv("HOMESPEC")); char*s1=strchr(buf,':'); *s1=0; a=atoi(buf); char*s2=strchr(s1+1,':'); *s2=0; r=atoi(s2+1);
    for(char*tk=strtok(s1+1,",");tk;tk=strtok(0,",")) k[m++]=atoi(tk); long h; home(a,k,m,r,&h); run(T,h,3); }
  else { long h=NT/2; lo=hi=h; run(T,h,0); }
  const char*nm[]={"b","a1","c1","c2","other"}; const char*kn[]={"PI(n odd,S=10)","EV(n even,S=111)","other"};
  for(int i=0;i<5;i++) for(int k=0;k<3;k++) if(cls[i][k]) printf("type %-5s %-18s births %10lld  lives-with-P7/P9 %lld  E1-sweep-A %lld  reach-end %lld  BAD %lld\n",nm[i],kn[k],cls[i][k],ptsn[i][k],e1an[i][k],reachend[i][k],badn[i][k]);
  for(int i=0;i<5;i++) for(int b=0;b<2;b++) for(int e=0;e<4;e++) for(int f=0;f<32;f++) if(zf[i][b][e][f]) printf("ZTOK type %s life %s end %s flags Heven=%d C-1C-1=%d HH=%d hasC-1=%d CeCeC-1=%d : %lld\n",nm[i],b?"BAD":"ok",(const char*[]){"E1(0)","E1(x>0)","E0(n-2)","E0(other)"}[e],f&1,(f>>1)&1,(f>>2)&1,(f>>3)&1,(f>>4)&1,zf[i][b][e][f]);
  for(int i=0;i<(1<<16);i++) if(kv2[i].n) printf("SIG %lld %s\n",kv2[i].n,kv2[i].key);
  return 0; }
