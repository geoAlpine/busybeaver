/* agFS_check.c (agent FS, 2027-01-01): independent closure checker for the set written by agFS_solve.
 *
 * It does NOT use the M08 rules.  It reads the machine table from the standard string and runs plain TM steps.
 * Claim checked (for the finite set S of items and the gram sets G_L, G_R in the file):
 *   (C0) from the blank tape in state A the TM reaches, after >= 1 step and without halting, a configuration in gamma(S);
 *   (C1) for every item I in S and every concrete configuration X in gamma(I) (count samples up to VMAXC, every tail
 *        continuation allowed by the grams), the TM runs >= 1 step from X without halting and reaches a configuration
 *        in state A, B, C or F that lies in gamma(S) (its abstraction, computed here, is an item of S and the windows
 *        it needs are in G).
 * (C0) + (C1) imply that the TM never halts from the blank tape (note AGFS §3).
 * Concretisation of an item, element codes and windows: exactly as in agFS_solve.c's header; implemented again here.
 *
 *   agFS_check FILE [VMAXC] [STEPMAX]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <stdint.h>
typedef unsigned char u8; typedef uint64_t u64; typedef uint32_t u32;
static const char *TMS="1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
static int tw[6][2], tmv[6][2], tns[6][2];   /* write, move (+1/-1), next state (-1 halt) */
static int N,M,K,GL,Q,VMAXC; static long STEPMAX=100000;
#define END 0xFF
static int bitof(u8 e){ return e&1; } static int typ(u8 e){ return (e>>1)&1; } static int cnt(u8 e){ return e>>2; }
static u8 E_(int b,int t,int c){ return (u8)((c<<2)|(t<<1)|b); }
static int ab(long v){ return v<N? (int)v : N+(int)(v%M); }

/* simple hash set of byte strings */
typedef struct { u8 **k; int *n; u64 cap, cnt; } HS;
static u64 hh(const u8*k,int n){ u64 h=0xcbf29ce484222325ull; for(int i=0;i<n;i++){ h^=k[i]; h*=0x100000001b3ull; } return h^(h>>31); }
static void hs_init(HS*s,u64 cap){ s->cap=cap; s->cnt=0; s->k=calloc(cap,sizeof(u8*)); s->n=calloc(cap,sizeof(int)); }
static void hs_add(HS*s,const u8*k,int n){ if(s->cnt*2>=s->cap){ fprintf(stderr,"hash full\n"); exit(2);} u64 h=hh(k,n)%s->cap; while(s->k[h]){ if(s->n[h]==n&&!memcmp(s->k[h],k,n)) return; h=(h+1)%s->cap; } s->k[h]=malloc(n?n:1); memcpy(s->k[h],k,n); s->n[h]=n; s->cnt++; }
static int hs_has(HS*s,const u8*k,int n){ u64 h=hh(k,n)%s->cap; while(s->k[h]){ if(s->n[h]==n&&!memcmp(s->k[h],k,n)) return 1; h=(h+1)%s->cap; } return 0; }

static HS IS, GS[2];
static u8 **items; static int *itn; static u64 nitems; static u8 *claimed;
/* next elements after a (GL-1)-prefix: linear scan over grams of side s (grams are few) */
static u8 (*gram[2])[8]; static int ngram[2];

/* ---- oracle ---- */
static int ov[2048], onp[2048], on, op; static jmp_buf jb;
enum { J_MORE0=1, J_MORE1, J_DEAD, J_CAP };
static int ch(int k){ if(k<=0) longjmp(jb,J_DEAD); if(op<on){ if(onp[op]!=k){ fprintf(stderr,"oracle\n"); exit(3);} return ov[op++]; } if(on>=2048) longjmp(jb,J_CAP); ov[on]=0; onp[on]=k; on++; op++; return 0; }
static int nxt(void){ while(on>0 && ov[on-1]+1>=onp[on-1]) on--; if(!on) return 0; ov[on-1]++; return 1; }

#define EM 300
#define CM 20000
static u8 el[2][EM]; static int ne[2], tail[2], mat[2], vv[2][EM], full[2];
static u8 cel[2][CM]; static int len[2], ext[2];
static int hcell; static int dbg; static char tb[6][1000]; static int ntb;

static void popt(int s){
  u8 *pre=el[s]+ne[s]-(GL-1); u8 opts[300]; int no=0;
  for(int i=0;i<ngram[s];i++) if(!memcmp(gram[s][i],pre,GL-1)) opts[no++]=gram[s][i][GL-1];
  int c=ch(no); if(opts[c]==END) tail[s]=0; else { if(ne[s]>=EM-2) longjmp(jb,J_CAP); el[s][ne[s]++]=opts[c]; } }
static void more(int s){
  if(mat[s]>=60) longjmp(jb,J_CAP);
  while(tail[s] && ne[s]<mat[s]+GL) popt(s);
  if(mat[s]<ne[s]){ u8 e=el[s][mat[s]]; int c=cnt(e), v;
    if(c<N) v=c; else { int r=c-N; int f=N+((r-N%M)%M+M)%M; int k=(VMAXC-f+M-1)/M; v=f+M*ch(k); }
    vv[s][mat[s]++]=v; }
  else full[s]=1; }
static void lay(int s){ int p=0; for(int i=0;i<mat[s];i++){ u8 e=el[s][i]; int b=bitof(e), v=vv[s][i];
    if(p+2*v>=CM-8) longjmp(jb,J_CAP);
    if(!typ(e)) for(int j=0;j<v;j++) cel[s][p++]=(u8)b; else for(int j=0;j<v;j++){ cel[s][p++]=(u8)b; cel[s][p++]=(u8)(1-b);} }
  len[s]=p; ext[s]=p; if(full[s]) memset(cel[s]+p,0,CM-p); }
static int rd(long d){ if(!d) return hcell; int s=d>0; long i=d>0? d-1 : -d-1; if(i>=CM-8) longjmp(jb,J_CAP);
  if(full[s]){ if(i+1>ext[s]) ext[s]=(int)i+1; return cel[s][i]; } if(i<len[s]) return cel[s][i]; longjmp(jb, s? J_MORE1:J_MORE0); }
static void wr(long d,int v){ if(!d){ hcell=v; return; } int s=d>0; long i=d>0? d-1 : -d-1; if(i>=CM-8) longjmp(jb,J_CAP);
  if(full[s]){ cel[s][i]=(u8)v; if(i+1>ext[s]) ext[s]=(int)i+1; return; }
  if(i<len[s]-1 || (i==len[s]-1 && cel[s][i]==v)){ cel[s][i]=(u8)v; return; } longjmp(jb, s? J_MORE1:J_MORE0); }

/* element list from outward concrete cells (maximal runs; stretches of >= 2Q single cells -> REP) */
static int runs(const u8*c,int n,int strip,u8*o){
  if(strip) while(n>0&&!c[n-1]) n--;
  int no=0, i=0;
  while(i<n){ int j=i; while(j<n&&c[j]==c[i]) j++;
    if(j-i>1){ o[no++]=E_(c[i],0,ab(j-i)); i=j; continue; }
    int k=i; while(k<n){ int l=k; while(l<n&&c[l]==c[k]) l++; if(l-k!=1) break; k=l; }   /* k: end of the single-cell stretch */
    int s=k-i; if(s>=2*Q){ o[no++]=E_(c[i],1,ab(s/2)); if(s&1) o[no++]=E_(c[i],0,1); } else for(int t=i;t<k;t++) o[no++]=E_(c[t],0,1);
    i=k; if(no>EM-4) return -1; }
  return no; }
/* same canonical form as the solver, on a mixed list */
static int canon2(u8*E,int n,int prot){
  u8 o[EM+16]; int no=0, lim=n-prot; if(lim<0) lim=0;
  for(int i=0;i<lim;){ u8 e=E[i]; if(!(typ(e)||cnt(e)==1)){ o[no++]=e; i++; continue; }
    int j=i; long ex=0, sg=0; int nb=0, rs=0;
    while(j<lim && (typ(E[j])||cnt(E[j])==1)){ if(!typ(E[j])) sg++; else { int c=cnt(E[j]); if(c<N) ex+=c; else { nb++; rs+=c-N; } } j++; }
    if(!nb && 2*ex+sg<2*Q){ for(int t=i;t<j;t++) o[no++]=E[t]; i=j; continue; }
    long k=ex+sg/2; o[no++]=E_(bitof(e),1, nb? N+(int)((rs+k)%M) : ab(k)); if(sg&1) o[no++]=E_(bitof(e),0,1); i=j; }
  for(int i=lim;i<n;i++) o[no++]=E[i]; memcpy(E,o,no); return no; }
static int hasgram(int s,const u8*w){ for(int i=0;i<ngram[s];i++) if(!memcmp(gram[s][i],w,GL)) return 1; return 0; }
/* cut to K; 1 if every needed window is a gram */
static int cut(int s,u8*E,int*n,int*t){
  if(*n<=K) return 1;
  u8 q[EM+16]; memcpy(q,E,*n); int tot=*n; if(!*t) for(int i=0;i<GL-1;i++) q[tot++]=END;
  int last= *t? *n-GL : *n-1;
  for(int i=K-GL+1;i<=last;i++) if(i>=0 && !hasgram(s,q+i)) return 0;
  *n=K; *t=1; return 1; }

/* abstraction of the current configuration (state st, head offset h); 1 if it is in gamma(S) */
static int in_S(int st,long h){
  int lL= full[0]? ext[0]:len[0], lR= full[1]? ext[1]:len[1];
  /* cells next to the materialised area must be unchanged, else the junction is unknown: be conservative */
  static u8 cl[2*CM], cr[2*CM]; int a=0,b=0;
  for(long d=h-1; d>=-lL; d--) cl[a++]=(u8)rd(d);
  for(long d=h+1; d<=lR; d++) cr[b++]=(u8)rd(d);
  /* the junction with an unmaterialised element: if the head stands outside the materialised part on that side, or the side
     was never materialised and the head left it, the cells do not determine the merge: not accepted here */
  if(!full[0] && mat[0]==0 && h>0) longjmp(jb,J_MORE0);
  if(!full[1] && mat[1]==0 && h<0) longjmp(jb,J_MORE1);
  if(h<-lL || h>lR) return 0;
  u8 EL[EM+16], ER[EM+16]; int na=runs(cl,a,full[0],EL), nb=runs(cr,b,full[1],ER); if(na<0||nb<0) return 0;
  /* junction check: last materialised cell vs first unmaterialised element must alternate */
  if(!full[0] && (mat[0]<ne[0]||tail[0]) && a>0 && mat[0]<ne[0] && cl[a-1]==bitof(el[0][mat[0]])) longjmp(jb,J_MORE0);
  if(!full[1] && (mat[1]<ne[1]||tail[1]) && b>0 && mat[1]<ne[1] && cr[b-1]==bitof(el[1][mat[1]])) longjmp(jb,J_MORE1);
  int tl=full[0]?0:tail[0], tr=full[1]?0:tail[1];
  if(!full[0]) for(int i=mat[0];i<ne[0];i++) EL[na++]=el[0][i];
  if(!full[1]) for(int i=mat[1];i<ne[1];i++) ER[nb++]=el[1][i];
  na=canon2(EL,na,tl?GL-1:0); nb=canon2(ER,nb,tr?GL-1:0);
  if(!cut(0,EL,&na,&tl) || !cut(1,ER,&nb,&tr)) return 0;
  u8 key[2*EM+16]; int p=0; key[p++]=(u8)st; key[p++]=(u8)rd(h); key[p++]=(u8)tl; key[p++]=(u8)na; memcpy(key+p,EL,na); p+=na; key[p++]=(u8)tr; key[p++]=(u8)nb; memcpy(key+p,ER,nb); p+=nb;
  int r=hs_has(&IS,key,p); if(dbg){ char*b=tb[ntb%6]; int q2=sprintf(b,"    try st=%d h=%ld key:",st,h); for(int i=0;i<p&&q2<900;i++) q2+=sprintf(b+q2," %d",key[i]); ntb++; } return r; }

/* run the TM from the laid-out configuration; 1 = reached gamma(S), 0 = halted, -1 = step limit */
static int runTM(int st){
  long h=0;
  for(long t=1;t<=STEPMAX;t++){
    int c=rd(h); int w=tw[st][c], mv=tmv[st][c], ns=tns[st][c];
    if(ns<0) return 0;
    wr(h,w); h+=mv; st=ns;
    if(st==0||st==1||st==2||st==5){ (void)rd(h); if(in_S(st==5?3:st,h)) return 1; }
  }
  return -1; }

static u64 npath, nfail, ndead, ncap;
static int check_item(const u8*k,int n,int verbose){
  int q=k[0], hc=k[1]; int lt=k[2], ln=k[3]; const u8*L=k+4; int rt=k[4+ln], rn=k[5+ln]; const u8*R=k+6+ln;
  int stm = q==3? 5 : q;   /* item states A B C F = 0 1 2 3 ; TM states A..F = 0..5 */
  on=0; int bad=0;
  do { op=0; npath++; ntb=0;
    memcpy(el[0],L,ln); ne[0]=ln; tail[0]=lt; memcpy(el[1],R,rn); ne[1]=rn; tail[1]=rt; mat[0]=mat[1]=0; full[0]=full[1]=0;
    int res=-2;
    for(;;){ lay(0); lay(1); hcell=hc;
      int j=setjmp(jb);
      if(j==0){ res=runTM(stm); break; }
      if(j==J_DEAD){ res=2; break; }
      if(j==J_CAP){ res=-3; break; }
      int s=(j==J_MORE1); int jj=setjmp(jb); if(jj==0){ more(s); continue; } if(jj==J_DEAD){ res=2; break; } res=-3; break; }
    if(res==2){ ndead++; continue; }
    if(res!=1){ bad=1; nfail++; if(verbose && nfail<=3){ fprintf(stdout,"  path fails: %s; choices",res==0?"HALT":res==-1?"step limit":"cap"); for(int i=0;i<on;i++) printf(" %d/%d",ov[i],onp[i]); printf("; last tries:\n"); for(int i=ntb>6?ntb-6:0;i<ntb;i++) printf("%s\n",tb[i%6]); } if(res==-3) ncap++; }
  } while(nxt() && !(bad && !verbose));
  return !bad; }

int main(int argc,char**argv){
  setvbuf(stdout,0,_IOLBF,0);
  if(argc<2){ fprintf(stderr,"usage: agFS_check FILE [VMAXC] [STEPMAX] [FIRST LAST] [TMSTRING]\n"); return 1; }
  if(argc>6) TMS=argv[6];
  for(int s=0;s<6;s++) for(int c=0;c<2;c++){ const char*p=TMS+7*s+3*c; if(p[0]=='-'){ tns[s][c]=-1; continue; } tw[s][c]=p[0]-'0'; tmv[s][c]= p[1]=='R'?1:-1; tns[s][c]=p[2]-'A'; }
  FILE*f=fopen(argv[1],"r"); if(!f){ perror("open"); return 1; }
  int ver, CK, VMAX; if(fscanf(f,"AGFS %d %d %d %d %d %d %d %d\n",&ver,&N,&M,&K,&GL,&Q,&CK,&VMAX)!=8){ fprintf(stderr,"bad header\n"); return 1; }
  VMAXC = argc>2? atoi(argv[2]) : 0; if(VMAXC<=0) VMAXC=VMAX; if(argc>3) STEPMAX=atol(argv[3]);
  if(fscanf(f,"ITEMS %llu\n",(unsigned long long*)&nitems)!=1) return 1;
  hs_init(&IS, nitems*3+16); items=malloc(sizeof(u8*)*nitems); claimed=calloc(nitems,1); itn=malloc(sizeof(int)*nitems);
  char line[4096];
  for(u64 i=0;i<nitems;i++){ if(!fgets(line,sizeof line,f)) return 1; u8 b[1024]; int n=0; char*p=line; if(ver>=2){ claimed[i]=(u8)strtol(p,&p,10); while(*p==' ') p++; } while(*p && *p!='\n'){ b[n++]=(u8)strtol(p,&p,10); while(*p==' ') p++; }
    items[i]=malloc(n); memcpy(items[i],b,n); itn[i]=n; hs_add(&IS,b,n); }
  for(int s=0;s<2;s++){ int ss, ng; if(fscanf(f,"GRAMS %d %d\n",&ss,&ng)!=2) return 1; gram[s]=malloc(8*(size_t)(ng+1)); ngram[s]=ng;
    for(int i=0;i<ng;i++){ if(!fgets(line,sizeof line,f)) return 1; char*p=line; for(int j=0;j<GL;j++){ gram[s][i][j]=(u8)strtol(p,&p,10); } } }
  fclose(f);
  printf("check: N=%d M=%d K=%d GL=%d Q=%d VMAX(solver)=%d VMAXC=%d items=%llu grams=%d/%d STEPMAX=%ld\n",N,M,K,GL,Q,VMAX,VMAXC,(unsigned long long)nitems,ngram[0],ngram[1],STEPMAX);
  /* (C0): blank tape, state A */
  { on=0; op=0; ne[0]=ne[1]=0; tail[0]=tail[1]=0; mat[0]=mat[1]=0; full[0]=full[1]=1; lay(0); lay(1); hcell=0;
    int r; if(setjmp(jb)==0) r=runTM(0); else r=-3; printf("C0 (blank tape reaches S): %s\n", r==1?"OK":"FAIL"); if(r!=1) return 4; }
  /* (C1) */
  u64 badn=0, disagree=0, claimedn=0;
  u64 I0= argc>5? strtoull(argv[4],0,10):0, I1= argc>5? strtoull(argv[5],0,10):nitems; if(I1>nitems) I1=nitems;
  for(u64 i=I0;i<I1;i++){ int okc= (ver>=2 && !claimed[i])? 0 : check_item(items[i],itn[i],0); if(claimed[i]) claimedn++; if(claimed[i]&&!okc){ disagree++; if(disagree<=5){ printf("DISAGREE item %llu (solver: closed):",(unsigned long long)i); for(int j=0;j<itn[i];j++) printf(" %d",items[i][j]); printf("\n"); dbg=40; check_item(items[i],itn[i],1); dbg=0;} }
    if(!okc){ badn++; if(badn<=2 && !claimed[i] && ver<2){ printf("ITEM %llu NOT CLOSED:",(unsigned long long)i); for(int j=0;j<itn[i];j++) printf(" %d",items[i][j]); printf("\n"); dbg=40; check_item(items[i],itn[i],1); dbg=0; } }
    if((i&0xFFF)==0 && i) fprintf(stderr,"checked %llu\n",(unsigned long long)i); }
  /* the X08 configuration (C reading 0 with 0 on its right) halts in 2 steps, so (C1) excludes it; report anyway */
  printf("paths=%llu dead=%llu failing paths=%llu (cap %llu)\n",(unsigned long long)npath,(unsigned long long)ndead,(unsigned long long)nfail,(unsigned long long)ncap);
  printf("solver-claimed closed items: %llu, of which the checker rejects %llu\n",(unsigned long long)claimedn,(unsigned long long)disagree);
  printf("%s: %llu of %llu items not closed\n", badn? "NOT CLOSED":"CLOSED", (unsigned long long)badn,(unsigned long long)nitems);
  return badn? 5:0; }
