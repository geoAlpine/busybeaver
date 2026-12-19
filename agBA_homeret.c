/* agBA_homeret.c -- machine #1 from random HOMEs (not necessarily reachable): count excursion returns to c+5 above a live
 * pair (left move into h with T[h-6]T[h-5] = 11), by start transition X of that excursion and return state Y.  Reports
 * every return in B or D (the (H_BD) events) and separately those at the E0 points with T[c+1..c+4] = 0000 / 0100.
 * HOME(a,k,r): tape 1 (001)^a 01 [(001)^k_i 0001]_i (0001)^r, state D, head two cells right of the last 1.
 * env I3=1 keeps only HOMEs in I''' = {k1 >= 1, at most one odd k_i, k1 odd => a >= 2} (rejection sampling).
 * env HOME="a:k1,k2,..:r" runs one given HOME; TRACE=t prints 40 steps from t.  Also counts Z, P1, P3 events.
 * env N (HOMEs), STEPS (steps per HOME), AMAX, MAXLEN, MAXV, RMAX, SEED. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<24)
static unsigned char tp[NT], sx[NT];
static unsigned long long rs=88172645463325252ULL; static unsigned long long rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return rs; }
int main(void){
  long N=atol(getenv("N")?getenv("N"):"1000"); long long STEPS=atoll(getenv("STEPS")?getenv("STEPS"):"1000000");
  int AMAX=atoi(getenv("AMAX")?getenv("AMAX"):"8"), MAXLEN=atoi(getenv("MAXLEN")?getenv("MAXLEN"):"6"), MAXV=atoi(getenv("MAXV")?getenv("MAXV"):"10"), RMAX=atoi(getenv("RMAX")?getenv("RMAX"):"4");
  if(getenv("SEED")) rs^=atoll(getenv("SEED"))*0x9E3779B97F4A7C15ULL;
  long long cnt[12][6]; memset(cnt,0,sizeof cnt); long long nZ=0,nP1=0,nP3=0, bd=0, e0bd=0, e0pts=0, halts=0, totsteps=0;
  for(long n=0;n<N;n++){
    memset(tp,0,NT); long p=NT/4; int a=rnd()%(AMAX+1), m=1+rnd()%MAXLEN, r=rnd()%(RMAX+1); int k[64]; for(int i=0;i<m;i++) k[i]=rnd()%(MAXV+1);
    if(getenv("HOME")){ sscanf(getenv("HOME"),"%d",&a); const char*z=strchr(getenv("HOME"),':')+1; m=0; while(*z&&*z!=':'){ k[m++]=atoi(z); while(*z&&*z!=','&&*z!=':') z++; if(*z==',') z++; } r=atoi(z+1); }
    if(getenv("I3")){ int odd=0; for(int i=0;i<m;i++) odd+=k[i]&1; if(k[0]<1||odd>1||((k[0]&1)&&a<2)){ n--; continue; } }
    tp[p++]=1; for(int i=0;i<a;i++){ tp[p++]=0;tp[p++]=0;tp[p++]=1; } tp[p++]=0; tp[p++]=1;
    for(int i=0;i<m;i++){ for(int j=0;j<k[i];j++){ tp[p++]=0;tp[p++]=0;tp[p++]=1; } tp[p++]=0;tp[p++]=0;tp[p++]=0;tp[p++]=1; }
    for(int i=0;i<r;i++){ tp[p++]=0;tp[p++]=0;tp[p++]=0;tp[p++]=1; }
    long h=p+1; int q=3;
    for(long long t=0;t<STEPS;t++){
      int rd=tp[h]; if(Nx[q][rd]<0){ halts++; printf("HALT home a=%d m=%d r=%d\n",a,m,r); break; }
      int mv=M[q][rd]; if(mv>0) sx[h]=2*q+rd;
      if((q==1||q==3)&&rd==0&&tp[h-3]&&tp[h-2]) nZ++;
      if(q==4&&rd==1&&tp[h-4]&&tp[h-3]) nP3++;
      if((q==0||q==4)&&rd==0&&tp[h-5]&&tp[h-4]&&!tp[h-2]&&!tp[h-1]) nP1++;
      if(getenv("TRACE")&&t>=atoll(getenv("TRACE"))&&t<atoll(getenv("TRACE"))+40){ printf("t=%lld %c%d ",t,"ABCDEF"[q],rd); for(long i=h-8;i<=h+12;i++){ if(i==h) putchar('['); putchar('0'+tp[i]); if(i==h) putchar(']'); } putchar('\n'); }
      int e0 = (mv>0 && q==4 && rd==0 && tp[h-6]&&tp[h-5]&&!tp[h-4]&&!tp[h-2]&&!tp[h-1]); /* E0 at c+5, cells c+1..c+4 = 0x00 */
      if(e0) e0pts++;
      tp[h]=W[q][rd]; h+=mv; q=Nx[q][rd];
      if(mv<0 && tp[h-6]&&tp[h-5]){ int x=sx[h]; cnt[x][q]++;
        if(q==1||q==3){ bd++; if(bd<=20){ printf("BD: X=%c%d Y=%c window(c-1..c+5)=","ABCDEF"[x/2],x%2,"ABCDEF"[q]); for(int i=-6;i<=0;i++) putchar('0'+tp[h+i]); printf(" HOME(%d,[",a); for(int i=0;i<m;i++) printf(i?",%d":"%d",k[i]); printf("],%d) t=%lld\n",r,t);} }
        if((q==1||q==3) && x==8 && !tp[h-4]&&!tp[h-2]&&!tp[h-1]) e0bd++; }
      if(h<64||h>NT-64) break;
      totsteps++;
    }
  }
  printf("Z=%lld P1=%lld P3=%lld\n",nZ,nP1,nP3);
  printf("HOMEs=%ld steps=%lld halts=%lld returns-in-B-or-D=%lld E0-points(c+1..c+4=0x00)=%lld E0-point B/D returns=%lld\n",N,totsteps,halts,bd,e0pts,e0bd);
  for(int x=0;x<12;x++){ long long s=0; for(int y=0;y<6;y++) s+=cnt[x][y]; if(!s) continue; printf("  X=%c%d:","ABCDEF"[x/2],x%2); for(int y=0;y<6;y++) if(cnt[x][y]) printf(" %c=%lld","ABCDEF"[y],cnt[x][y]); printf("\n"); }
  return 0;
}
