/* agAZ_lifeaut.c: exhaustive "life of a pair" automaton for machine #1 (finite enumeration, not a run of the machine).
 * Coordinates relative to a pair: cells -1, 0 hold 11 (pair), cell -2 = 0 (no 111 before the first event), cells
 * 1..5 hold 0, 1 or U (unknown), head h in 1..5.  Start (Lemma C): state D at h = 4, cells 1..3 = 001, cells 4,5 = U.
 * Steps are the machine rules; reading U branches over 0/1.  A right move from h = 5 is an EXCURSION: the head comes
 * back to 5 by a left move in some state Y in {A,B,C,D,F} (E is entered only by a right move), reading the value
 * just written at 5; cells above 5 are forgotten.  (Or it never comes back: harmless.)  A right move from h < 5 into
 * cell h+1 is simulated (its content may be U: branch).  The life ends when the head reaches h <= 0 (pair popped).
 * Danger at the pair: P1 = A0/E0 with T[h-5..h-4] = 11 (pair) and T[h-2] = T[h-1] = 0, i.e. h = 4;
 * P3 = E1 with T[h-4..h-3] = 11, i.e. h = 3;  Z = B0/D0 with T[h-3..h-2] = 11, i.e. h = 2.
 * After any excursion the cells above the head are U, so the content of cells h+1..5 is U after a return to 5.
 * Output: reachable states, danger states, and every excursion return (X = transition that started it, window
 * T[-1..5] after its write, Y) that leads to a state from which danger is reachable.                         */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
static int W[6][2],M[6][2],X[6][2],Hh[6][2];
/* state: cells[1..5] in {0,1,2=U}, h 1..5, s 0..5 ; encode */
#define NS (243*5*6)
static int enc(const int *c,int h,int s){int v=0;for(int i=1;i<=5;i++)v=v*3+c[i];return (v*5+(h-1))*6+s;}
static void dec(int e,int *c,int *h,int *s){*s=e%6;e/=6;*h=e%5+1;e/=5;for(int i=5;i>=1;i--){c[i]=e%3;e/=3;}}
static char reach[NS], bad[NS]; static int parent[NS], plab[NS];
static int succ[NS][16], ns[NS]; static int elab[NS][16]; /* -1 normal, else excursion label: X*8+Y */
static char allow[12][6][32]; static int nallow; static long nblocked;
static int danger(const int *c,int h,int s,int r){
  /* full cell lookup: cell(-2)=0,(-1)=1,(0)=1 */
  #define CL(i) ((i)<=-3?2:(i)==-2?0:(i)<=0?1:c[i])
  if((s==0||s==4)&&r==0&&h==4&&CL(-1)==1&&CL(0)==1&&CL(2)==0&&CL(3)==0) return 1; /* P1 */
  if(s==4&&r==1&&h==3) return 2; /* P3: T[-1..0]=11 */
  if((s==1||s==3)&&r==0&&h==2) return 3; /* Z */
  return 0;
}
int main(void){
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*q=SPEC+7*f+3*b; if(q[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=q[0]-'0';M[f][b]=q[1]=='R'?1:-1;X[f][b]=q[2]-'A';}
  if(getenv("ALLOWED")){ FILE*F=fopen(getenv("ALLOWED"),"r"); char xs[8],ys[8],ws[16]; long long n;
    while(fscanf(F," X=%7s Y=%7s win(p-6..p)=%15s %lld",xs,ys,ws,&n)==4){ if(ws[0]!='1'||ws[1]!='1') continue; int x=2*(xs[0]-'A')+(xs[1]-'0'); int y=ys[0]-'A'; int w=0; for(int j=2;j<7;j++) w=w*2+(ws[j]-'0'); allow[x][y][w]=1; nallow++; } fclose(F); printf("allowed returns %d\n",nallow); }
  int c[6]={0,0,0,1,2,2}; int start=enc(c,4,3);
  static int queue[NS]; int qh=0,qt=0; reach[start]=1; queue[qt++]=start;
  int ndanger=0;
  while(qh<qt){ int e=queue[qh++]; int h,s; dec(e,c,&h,&s);
    int rv[2],nr=0; if(c[h]==2){rv[0]=0;rv[1]=1;nr=2;} else {rv[0]=c[h];nr=1;}
    for(int k=0;k<nr;k++){ int r=rv[k]; int d=danger(c,h,s,r);
      if(d){ if(!bad[e]){ bad[e]=1; ndanger++; printf("DANGER %s at h=%d %c%d cells1..5=",d==1?"P1":d==2?"P3":"Z",h,'A'+s,r); for(int i=1;i<=5;i++)putchar("01U"[c[i]]); putchar('\n');
        if(getenv("PATHS")){ int z=e; while(z!=start){ int hh,ss,cz[6]; dec(z,cz,&hh,&ss); printf("    <- h=%d %c cells=",hh,'A'+ss); for(int i=1;i<=5;i++)putchar("01U"[cz[i]]); if(plab[z]>=0) printf("  [return Y=%c after excursion by %c%d]",'A'+plab[z]%8,'A'+plab[z]/16,(plab[z]/8)%2); putchar('\n'); z=parent[z]; } } } continue; }
      if(Hh[s][r]){ printf("HALT-in-window h=%d\n",h); continue; }
      int nc[6]; memcpy(nc,c,sizeof nc); nc[h]=W[s][r]; int g=X[s][r];
      if(M[s][r]<0){ if(h-1<=0) continue; /* pair popped (h-1==0) */
        int t=enc(nc,h-1,g); succ[e][ns[e]]=t; elab[e][ns[e]++]=-1; if(!reach[t]){reach[t]=1;parent[t]=e;plab[t]=-1;queue[qt++]=t;} }
      else if(h<5){ int t=enc(nc,h+1,g); succ[e][ns[e]]=t; elab[e][ns[e]++]=-1; if(!reach[t]){reach[t]=1;parent[t]=e;plab[t]=-2-r;queue[qt++]=t;} }
      else { /* excursion from 5 */
        for(int Y=0;Y<6;Y++){ if(Y==4) continue; if(nallow){ int w=0; for(int j=1;j<=5;j++) w=w*2+nc[j]; if(!allow[2*s+r][Y][w]) { nblocked++; continue; } } int t=enc(nc,5,Y); succ[e][ns[e]]=t; elab[e][ns[e]++]=(2*s+r)*8+Y; if(!reach[t]){reach[t]=1;parent[t]=e;plab[t]=(2*s+r)*8+Y;queue[qt++]=t;} } }
    } }
  /* backward: canbad */
  static char cb[NS]; memcpy(cb,bad,NS); for(int ch=1;ch;){ch=0; for(int e=0;e<NS;e++) if(reach[e]&&!cb[e]) for(int i=0;i<ns[e];i++) if(cb[succ[e][i]]){cb[e]=1;ch=1;break;} }
  int nreach=0; for(int e=0;e<NS;e++) nreach+=reach[e];
  printf("blocked return edges %ld\n",nblocked);
  if(nallow){ /* for each reachable excursion point and each blocked Y: would allowing that one return make danger reachable? */
    for(int e=0;e<NS;e++) if(reach[e]){ int h,s0; int cc[6]; dec(e,cc,&h,&s0); if(h!=5) continue;
      int rv[2],nr=0; if(cc[5]==2){rv[0]=0;rv[1]=1;nr=2;} else {rv[0]=cc[5];nr=1;}
      for(int k=0;k<nr;k++){ int r=rv[k]; if(M[s0][r]<0||Hh[s0][r]||danger(cc,5,s0,r)) continue;
        int nc[6]; memcpy(nc,cc,sizeof nc); nc[5]=W[s0][r]; int w=0; for(int j=1;j<=5;j++) w=w*2+nc[j];
        printf("EXCURSION POINT X=%c%d win(-1..5)=11",'A'+s0,r); for(int j=1;j<=5;j++)putchar("01U"[nc[j]]); printf(" :");
        for(int Y=0;Y<6;Y++){ if(Y==4) continue; if(allow[2*s0+r][Y][w]){ printf(" %c=observed",'A'+Y); continue; }
          /* test: allow it, recompute reachability of danger from start */
          allow[2*s0+r][Y][w]=1; char cmd[64]; (void)cmd;
          static char R2[NS]; memset(R2,0,NS); static int Q2[NS]; int a=0,b=0; R2[start]=1; Q2[b++]=start; int dz=0;
          while(a<b&&!dz){ int e2=Q2[a++]; int h2,s2; int c2[6]; dec(e2,c2,&h2,&s2); int rv2[2],nr2=0; if(c2[h2]==2){rv2[0]=0;rv2[1]=1;nr2=2;} else {rv2[0]=c2[h2];nr2=1;}
            for(int k2=0;k2<nr2;k2++){ int r2=rv2[k2]; if(danger(c2,h2,s2,r2)){dz=1;break;} if(Hh[s2][r2]) continue; int n2[6]; memcpy(n2,c2,sizeof n2); n2[h2]=W[s2][r2]; int g2=X[s2][r2];
              if(M[s2][r2]<0){ if(h2-1<=0) continue; int t=enc(n2,h2-1,g2); if(!R2[t]){R2[t]=1;Q2[b++]=t;} }
              else if(h2<5){ int t=enc(n2,h2+1,g2); if(!R2[t]){R2[t]=1;Q2[b++]=t;} }
              else { int w2=0; for(int j=1;j<=5;j++) w2=w2*2+n2[j]; for(int Y2=0;Y2<6;Y2++){ if(Y2==4||!allow[2*s2+r2][Y2][w2]) continue; int t=enc(n2,5,Y2); if(!R2[t]){R2[t]=1;Q2[b++]=t;} } } } }
          allow[2*s0+r][Y][w]=0; printf(" %c=%s",'A'+Y,dz?"DANGER":"harmless"); }
        putchar('\n'); } } }
  printf("reachable %d danger %d start-can-reach-danger %d\n",nreach,ndanger,cb[start]);
  /* excursion returns into canbad states, from states reachable */
  for(int e=0;e<NS;e++) if(reach[e]) for(int i=0;i<ns[e];i++) if(elab[e][i]>=0 && cb[succ[e][i]]){
    int h,s; dec(succ[e][i],c,&h,&s); int x=elab[e][i]/8;
    printf("BAD RETURN X=%c%d Y=%c win(-1..5)=11",'A'+x/2,x%2,'A'+s); for(int j=1;j<=5;j++)putchar("01U"[c[j]]); printf("%s\n", cb[e]?"  (source already doomed)":""); }
  return 0;
}
