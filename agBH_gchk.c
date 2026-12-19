/* agBH_gchk.c -- agent BH. Checks the chain lemma and the turn conditions (GA), (GC), (GC2) of AGBH §4 at every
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
static void run(long long T, long h, int q){
  long cn=0, cx=0; int ct=4; homeidx=0; for(int i=0;i<8;i++){ rq[i]=-1; rh[i]=-99; }
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT t=%lld start %s\n",t,curname); return; }
    if(q==3&&r==0&&h>=hi&&tp[h-1]==0&&tp[h-2]==1) homeidx++;
    if(q==0&&r==1){
      if(PQ(1)==1&&PR(1)==0&&PH(1)==h+1 && PQ(2)==2&&PR(2)==0&&PH(2)==h+2 && PQ(3)==0&&PR(3)==1&&PH(3)==h+3) cn++;
      else { cn=1; cx=h; ct=4;
        if(PQ(1)==1&&PR(1)==0&&PH(1)==h+1 && PQ(2)==0&&PR(2)==0&&PH(2)==h && PQ(3)==4&&PR(3)==1&&PH(3)==h-1) ct=1;
        else if(PQ(1)==3&&PR(1)==0&&PH(1)==h+1) ct=0;
        else if(PQ(1)==4&&PR(1)==1&&PH(1)==h-1 && PQ(2)==3&&PR(2)==1&&PH(2)==h-2){
          if(PQ(3)==4&&PR(3)==0&&PH(3)==h-3) ct=2; else if(PQ(3)==1&&PR(3)==1&&PH(3)==h-3) ct=3; } } }
    if(q==0&&r==0&&tp[h-1]==1&&tp[h+1]==1&&tp[h+2]==1&&tp[h+3]==0){ long c=h;
      int ok = PQ(1)==1&&PR(1)==0&&PH(1)==c+1 && PQ(2)==2&&PR(2)==0&&PH(2)==c+2 && PQ(3)==0&&PR(3)==1&&PH(3)==c+3 && cx-3*cn==c;
      if(!ok){ lemfail++; }
      int typ = ok ? ct : 4; cnt[typ]++;
      int g=0;
      if(typ==1){ long s=cx+2; int odd=cn%2;
        int shape = (blank_from(s)&&cn>=3) || (tp[s]&&tp[s+1]) || (tp[s]&&blank_from(s+1)) || (tp[s]&&!tp[s+1]&&!tp[s+2]);
        g = !(odd&&shape); }
      else if(typ==2){ long s=cx+1; g = (tp[s]&&tp[s+1]) || (tp[s]&&!tp[s+1]&&(cn%2)&&!blank_from(s+1)&&!ftail(s+1)); }
      else if(typ==3){ g = tp[cx+1]!=0; }
      else if(typ==4) g=1;
      if(getenv("LEFT")){ long u=c-1, v=0; while(tp[u]==1&&tp[u-1]==0&&tp[u-2]==0){ v++; u-=3; } char key[96]; int j=sprintf(key,"LEFT type %d v=%s pre=",typ, v==0?"0":v%2?"odd":"even"); for(long z=u-4;z<=u;z++) key[j++]='0'+tp[z]; key[j]=0; bump(key); }
      int m=mviol(c); if(m){ char key[160], ab[140]; if(tp[c+5]==0){ sprintf(key,"type %d w=10%c%c%c..",typ,'0'+tp[c+6],'0'+tp[c+7],'0'+tp[c+8]); } else { abst(c+6,ab,4); sprintf(key,"type %d n=%s R=%s",typ,cn==1?"1":cn%2?"odd":"even",ab); } bump(key); } gv[typ]+=g; mv[typ]+=m; if(g!=m){ dis[typ]++; }
      if((g||m) && nprint<(getenv("NPR")?atoi(getenv("NPR")):20)){ nprint++; printf("[%s t=%lld home#%ld] VIOL type",curname,t,homeidx); printf(" %d n=%ld g=%d m=%d: ",typ,cn,g,m); for(long u=c-6;u<cx+40&&u<=hi+1;u++){ if(u==c) putchar('['); putchar('0'+tp[u]); if(u==c) putchar(']'); if(u==cx) putchar('|'); } puts(""); }
    }
    rp=(rp+1)&7; rq[rp]=q; rr[rp]=r; rh[rp]=h;
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r]; if(h>hi) hi=h; if(h<lo) lo=h; if(h<64||h>NT-64){ return; }
  } }
static long put(long p, const char *s){ for(;*s;s++) tp[p++]=*s-'0'; return p; }
static void home(int a, int *k, int m, int r, long *ph){ long p=NT/4; lo=p; p=put(p,"1"); for(int i=0;i<a;i++) p=put(p,"001"); p=put(p,"01");
  for(int i=0;i<m;i++){ for(int j=0;j<k[i];j++) p=put(p,"001"); p=put(p,"0001"); } for(int i=0;i<r;i++) p=put(p,"0001"); p=put(p,"0");
  hi=p; *ph=p; }
static unsigned long long rs=88172645463325252ULL; static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (unsigned)(rs>>11); }
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000");
  if(getenv("SEED")) rs=strtoull(getenv("SEED"),0,10)*2654435761ULL+1;
  if(getenv("RAND")){ int N=atoi(getenv("RAND")); int KMAX=getenv("KMAX")?atoi(getenv("KMAX")):20;
    for(int it=0;it<N;it++){ memset(tp, 0, NT); int m=1+rnd()%10, k[16]; for(int i=0;i<m;i++) k[i]=2*(rnd()%(KMAX/2+1));
      if(k[0]==0) k[0]=2; int oddpos=-1; if(!getenv("NOODD") && rnd()%2){ oddpos=rnd()%m; k[oddpos]+=1; }
      int a=rnd()%25; if(k[0]%2 && a<2) a=2+rnd()%10; int r=rnd()%15; long h; home(a,k,m,r,&h); int o=sprintf(curname,"HOME(%d,[",a); for(int i=0;i<m;i++) o+=sprintf(curname+o,i?",%d":"%d",k[i]); sprintf(curname+o,"],%d)",r); run(T,h,3); } }
  else if(getenv("HOMESPEC")){ int a,r,k[64],m=0; char buf[512]; strcpy(buf,getenv("HOMESPEC")); char*s1=strchr(buf,':'); *s1=0; a=atoi(buf); char*s2=strchr(s1+1,':'); *s2=0; r=atoi(s2+1);
    for(char*tk=strtok(s1+1,",");tk;tk=strtok(0,",")) k[m++]=atoi(tk); long h; home(a,k,m,r,&h); run(T,h,3); }
  else { long h=NT/2; lo=hi=h; run(T,h,0); }
  const char*nm[]={"b","a1","c1","c2","other"};
  printf("lemma_fail %ld\n",lemfail);
  for(int i=0;i<5;i++) printf("type %-5s births %10ld  G-viol %ld  M-viol %ld  disagree %ld\n",nm[i],cnt[i],gv[i],mv[i],dis[i]);
  for(int i=0;i<nkv;i++) printf("MV %6ld %s\n",kv[i].n,kv[i].key);
  return 0; }
