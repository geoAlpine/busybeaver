/* agBC_wlife.c -- agent BC. Machine #1. The life of one 11 pair as a function of the right tape at the birth.
 * By Lemma C (ii) the life starts in state D at cell c+4 with T[c-1..c+3] = 11001; the life lasts while the head is >= c+1,
 * so it is a deterministic function of w = T[c+4..] (a finite word followed by blank).  For every w of length exactly L
 * (this covers all shorter words), run the life until the head reaches c (end), a step cap, or a halt.  Records every
 * excursion from c+5 (right move from c+5 to c+6) and its return state; reports the returns at the two (H_E0) points
 * (E0 at c+5 with T[c+1..c+4] = 0000 or 0100) and the danger events Z, P1, P3 at this pair.
 * Env: L, CAP (steps per life, default 1e6), FROM/TO (word index range), PRINTBAD (print words with a B/D return at a point).
 * NO010=1: only words w such that 110.w (trailing zeros stripped) has no factor 010.
 * FAC=file FK=k: only words w such that every k-window of 110.w.$^k is in the file (agBC_rfac output; $ = blank tail).
 * Output: counts. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<22)
static unsigned char tp[NT];
int main(void){
  int L=atoi(getenv("L")?getenv("L"):"16"); long cap=atol(getenv("CAP")?getenv("CAP"):"1000000");
  long long from=getenv("FROM")?atoll(getenv("FROM")):0, to=getenv("TO")?atoll(getenv("TO")):(1LL<<L);
  int printbad=getenv("PRINTBAD")!=NULL; int filt=getenv("NO010")!=NULL; long long skipped=0;
  unsigned char *fac=NULL; int FK=0;
  if(getenv("FAC")){ FK=atoi(getenv("FK")); long sz=1; for(int i=0;i<FK;i++) sz*=3; fac=calloc(sz/8+1,1);
    FILE*ff=fopen(getenv("FAC"),"r"); char ln[64]; while(fgets(ln,64,ff)){ long code=0; for(int j=0;j<FK;j++) code=code*3+(ln[j]=='$'?2:ln[j]-'0'); fac[code/8]|=1<<(code%8); } fclose(ff); }
  long long ends=0,caps=0,halts=0,edge=0,danger=0, ret[2][6]={{0}}, anyret[6]={0}, bad=0;
  const long c=1000;
  for(long long w=from; w<to; w++){
    if(filt){ /* skip w unless 110.w (trailing zeros stripped) has no factor 010 */
      int len=L; while(len>0 && !((w>>(L-len))&1)) len--; /* len = length of w without trailing zeros */
      int b[80]; int n=0; b[n++]=1; b[n++]=1; b[n++]=0; for(int i=0;i<len;i++) b[n++]=(w>>(L-1-i))&1;
      int bad010=0; for(int i=0;i+2<n;i++) if(b[i]==0&&b[i+1]==1&&b[i+2]==0){ bad010=1; break; }
      if(bad010){ skipped++; continue; } }
    if(fac){ /* skip w unless every FK-window of 110.w'.$^FK (w' = w without trailing zeros) is in the window file */
      int len=L; while(len>0 && !((w>>(L-len))&1)) len--;
      int b[128]; int n=0; b[n++]=1; b[n++]=1; b[n++]=0; for(int i=0;i<len;i++) b[n++]=(w>>(L-1-i))&1; for(int i=0;i<FK;i++) b[n++]=2;
      int okw=1; for(int i=0;i+FK<=n && okw;i++){ long code=0; for(int j=0;j<FK;j++) code=code*3+b[i+j]; if(!(fac[code/8]>>(code%8)&1)) okw=0; }
      if(!okw){ skipped++; continue; } }
    long hi=c+4+L+4; /* clear region lazily: track max visited */
    static long maxv=NT-1; long lim = maxv; if(lim>NT-1) lim=NT-1;
    memset(tp+c-4, 0, (size_t)(lim-(c-4)+1)); maxv=c+4+L;
    tp[c-1]=1; tp[c]=1; tp[c+1]=0; tp[c+2]=0; tp[c+3]=1;
    for(int i=0;i<L;i++) tp[c+4+i]=(w>>(L-1-i))&1;
    long h=c+4; int q=3; long s; int pt=-1; /* pt: point id of the open excursion from c+5, -1 none */
    int open=0, kind=0; int isbad=0;
    for(s=0;s<cap;s++){
      if(h<=c){ ends++; break; }
      int r=tp[h]; if(Nx[q][r]<0){ halts++; break; }
      long d=h-c;
      if((q==1||q==3)&&d==2&&r==0) danger++;
      if(q==4&&d==3&&r==1) danger++;
      if((q==0||q==4)&&d==4&&r==0&&tp[c+2]==0&&tp[c+3]==0) danger++;
      int mv=M[q][r]; tp[h]=W[q][r];
      if(d==5 && mv>0){ open=1; kind=0;
        if(q==4&&r==0&&tp[c+1]==0&&tp[c+3]==0&&tp[c+4]==0) kind = tp[c+2]==0 ? 1 : 2; }
      h+=mv; q=Nx[q][r];
      if(h>maxv) maxv=h;
      if(h>=NT-4){ edge++; break; }
      if(mv<0 && h==c+5 && open){ open=0; anyret[q]++; if(kind){ ret[kind-1][q]++; if(q==1||q==3){ bad++; isbad=1; } } }
    }
    if(s>=cap) caps++;
    if(isbad && printbad){ printf("BAD w="); for(int i=0;i<L;i++) putchar('0'+((w>>(L-1-i))&1)); putchar('\n'); }
  }
  printf("skipped(filter)=%lld\n",skipped); printf("L=%d words=%lld ends=%lld caps=%lld halts=%lld edge=%lld danger=%lld\n",L,to-from,ends,caps,halts,edge,danger);
  printf("returns at E0 0000: A=%lld B=%lld C=%lld D=%lld F=%lld\n",ret[0][0],ret[0][1],ret[0][2],ret[0][3],ret[0][5]);
  printf("returns at E0 0100: A=%lld B=%lld C=%lld D=%lld F=%lld\n",ret[1][0],ret[1][1],ret[1][2],ret[1][3],ret[1][5]);
  printf("all returns to c+5: A=%lld B=%lld C=%lld D=%lld F=%lld ; bad(B/D at the two points)=%lld\n",anyret[0],anyret[1],anyret[2],anyret[3],anyret[5],bad);
  return 0; }
