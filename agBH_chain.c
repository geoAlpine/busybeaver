/* agBH_chain.c -- agent BH. Machine #1 from blank, T steps (env T).  For every Lemma C type-(ii) birth
 * (A0 at c, T[c-1] = 1, T[c+1..c+3] = 110) it checks the LW-chain lemma of AGBH §1 (the three previous steps are
 * A1@c+3, C0@c+2, B0@c+1) and records the maximal LW chain (n blocks, start cell x = c+3n) and the type of the step
 * before the chain start:  a = A0@x,B0@x+1 (turn at 00);  b = D0@x+1;  c = E1@x-1.  Sub-type for a: a1 if the A0@x
 * followed E1@x-1 (end of a right walk), a2 if it followed D0@x+1.  For c: c1 if E0@x-3 precedes D1@x-2, c2 if B1@x-3.
 * For a1/c1 it also records the start y0 of the right walk RA (first A0 not preceded by E1) and whether c < y0.
 * Classes of w as in agBE_cover (same greedy tokens).  Prints a histogram key -> count, and examples (env EX). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT]; static long hi;
static int tok1(long *p, long *val){ long q=*p, x=0; while(tp[q]==0&&tp[q+1]==1&&tp[q+2]==1){ x++; q+=3; }
  int z=1; for(long u=q;u<=hi;u++) if(tp[u]){ z=0; break; } if(z){ *val=x; *p=q; return 3; }
  if(tp[q]==0&&tp[q+1]==1){ int z2=1; for(long u=q+2;u<=hi;u++) if(tp[u]){ z2=0; break; } if(z2){ *val=x; *p=q+2; return 2; } }
  if(tp[q]==1){ *val=x-1; *p=q+1; return 0; } *val=x; *p=q+1; return 1; }
static const char *cls[]={"0*","10","He","Ho","Co","E1","Ee0","F0","FA","FB","Ce","Hx"};
static int classify(long c){ int k=-1;
  if(tp[c+4]==0) return 0; if(tp[c+5]==0) return 1;
  long p=c+6, v1, v2; int t1=tok1(&p,&v1);
  if(t1==1 && v1%2==0) k=2; else if(t1==3) k = v1%2 ? 3 : 6; else if(t1==2) k=5;
  else if(t1==0) k = (v1%2!=0) ? 4 : 10;
  else { long p2=p; int t2=tok1(&p2,&v2);
    if(!(t2==0&&v2==-1)) k=3;
    else { long m=0, vv; int tt; long p3=p2; for(;;){ tt=tok1(&p3,&vv); if(tt==0&&vv==0) m++; else break; }
      if(tt==2&&vv==0){ long kk=(v1-1)/2; k = m==0 ? 7 : (m>=kk+3 ? 8 : 9); } else k=11; } }
  return k; }

/* abstract token list of tp[p..]: C(e)/C(o)/C(-1)/C(0), H(e)/H(o)/H(0), E1(..), E0(..); at most 6 tokens */
static void abst(long p, char *out){ out[0]=0; for(int i=0;i<6;i++){ long v; long p0=p; int t=tok1(&p,&v);
    const char *nm = t==0?"C":t==1?"H":t==2?"E1":"E0"; char vs[8];
    if(v==-1) strcpy(vs,"-1"); else if(v==0) strcpy(vs,"0"); else strcpy(vs, v%2?"o":"e");
    sprintf(out+strlen(out),"%s(%s)",nm,vs); if(t>=2) return; if(p==p0) return; }
  strcat(out,".."); }

typedef struct { char key[128]; long n; } KV; static KV kv[8192]; static int nkv;
static void bump(const char*k){ for(int i=0;i<nkv;i++) if(!strcmp(kv[i].key,k)){ kv[i].n++; return; } if(nkv<8192){ strcpy(kv[nkv].key,k); kv[nkv].n=1; nkv++; } }
/* ring of the last 8 steps */
static int rq[8], rr[8]; static long rh[8]; static int rp;
#define PQ(i) rq[(rp-(i)+1)&7]
#define PR(i) rr[(rp-(i)+1)&7]
#define PH(i) rh[(rp-(i)+1)&7]
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000"); int ex=getenv("EX")?atoi(getenv("EX")):0;
  long h=NT/2; hi=h; int q=0; long bad=0, births=0;
  long cn=0, cx=0; char ctype[8]="?"; long cy0=0; int cyleft=0;
  long ray0=0; int raleft=0; long rs=0; int rst=0; long crs=0; int crst=0;
  for(int i=0;i<8;i++){ rq[i]=-1; }
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT %lld\n",t); return 2; }
    /* PQ(1) etc = previous steps (1 = last) */
    if(q==0&&r==0){ if(!(PQ(1)==4&&PR(1)==1&&PH(1)==h-1)){ ray0=h; raleft=tp[h-1]; } }
    if(q==0&&r==1){
      if(PQ(1)==1&&PR(1)==0&&PH(1)==h+1 && PQ(2)==2&&PR(2)==0&&PH(2)==h+2 && PQ(3)==0&&PR(3)==1&&PH(3)==h+3) cn++;
      else { cn=1; cx=h; cy0=ray0; cyleft=raleft; crs=rs; crst=rst;
        if(PQ(1)==1&&PR(1)==0&&PH(1)==h+1){ if(PQ(2)==0&&PR(2)==0&&PH(2)==h){
            if(PQ(3)==4&&PR(3)==1&&PH(3)==h-1) strcpy(ctype,"a1"); else if(PQ(3)==3&&PR(3)==0&&PH(3)==h+1) strcpy(ctype,"a2"); else strcpy(ctype,"a?"); }
          else strcpy(ctype,"a!"); }
        else if(PQ(1)==3&&PR(1)==0&&PH(1)==h+1) strcpy(ctype,"b");
        else if(PQ(1)==4&&PR(1)==1&&PH(1)==h-1){ if(PQ(3)==4&&PR(3)==0&&PH(3)==h-3) strcpy(ctype,"c1"); else if(PQ(3)==1&&PR(3)==1&&PH(3)==h-3) strcpy(ctype,"c2"); else strcpy(ctype,"c?"); }
        else strcpy(ctype,"?"); } }
    if(q==0&&r==0&&tp[h-1]==1&&tp[h+1]==1&&tp[h+2]==1&&tp[h+3]==0){ long c=h; births++;
      int ok = PQ(1)==1&&PR(1)==0&&PH(1)==c+1 && PQ(2)==2&&PR(2)==0&&PH(2)==c+2 && PQ(3)==0&&PR(3)==1&&PH(3)==c+3 && cx-3*cn==c;
      if(!ok){ bad++; if(bad<10) printf("LEMMA FAIL t=%lld\n",t); }
      int k=classify(c); char key[128]; char bits[16]; for(int i=0;i<8;i++) bits[i]='0'+tp[cx+1+i]; bits[8]=0;
      const char *rel = (ctype[1]=='1') ? (c<cy0 ? " c<y0" : " c>=y0") : "";
      char ab[256]="-"; if(getenv("ABST") && ctype[0]!='b'){ long ps = ctype[0]=='a' ? cx+2 : cx+1;
        /* the string S (type c) or S' (type a) may begin inside a token: print its first 4 cells, then tokens */
        sprintf(ab,"%c%c%c%c|", '0'+tp[ps],'0'+tp[ps+1],'0'+tp[ps+2],'0'+tp[ps+3]); abst(ps, ab+5); }
      if(getenv("RUNS")){ sprintf(key,"%-3s %-3s n=%s run start s-c=%ld state %c", cls[k], ctype, cn==1?"1":cn%2?"odd":"even", ctype[0]=='b'?0:crs-c, ctype[0]=='b'?'-':"ABCDEF"[crst]); }
      else if(getenv("ABST")) sprintf(key,"%-3s %-3s n=%s%s S%s=%s", cls[k], ctype, cn==1?"1":cn%2?"odd":"even", "", ctype[0]=='a'?"'":"", ab);
      else sprintf(key,"%-3s %-3s n%s%s%s x+1..=%s", cls[k], ctype, cn==1?"=1":cn==2?"=2":">2", rel,
        (ctype[1]=='1')?(cyleft?" L1":" L0"):"", (ctype[0]=='b')?"-":bits);
      bump(key);
      if(ex && (k>=5&&k<=9) && ex>0){ ex--; printf("EX t=%lld %s n=%ld type=%s y0-c=%ld  tape c-12..:",t,cls[k],cn,ctype,cy0-c);
        for(long u=c-12;u<c+3*cn+40&&u<=hi;u++){ if(u==c) putchar('['); putchar('0'+tp[u]); if(u==c) putchar(']'); if(u==cx) putchar('|'); } puts(""); }
    }
    rp=(rp+1)&7; rq[rp]=q; rr[rp]=r; rh[rp]=h;
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r]; if(M[q==q?0:0][0]==0){} if(M[rq[rp]][rr[rp]]<0){ rs=h; rst=q; } if(h>hi) hi=h; if(h<2||h>NT-3){ puts("tape"); return 3; }
  }
  printf("births %ld lemma_fail %ld\n",births,bad);
  for(int i=0;i<nkv;i++) printf("K %9ld %s\n",kv[i].n,kv[i].key);
  return 0; }
