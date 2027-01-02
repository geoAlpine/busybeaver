/* agIF_gen.c (agent IF, 2027-01-02): writes rc3 rules (plain TM of F06, concrete windows) for the schedule lemma S(k).
 *   agIF_gen iso NAME SUFFIX          isolated suffix (blank beyond) under E-calls until the first non-D return: one DIRECT rule
 *                                     per call,  P E 1 | <cells read>  ->  Q X | 1 <cells>;  prints "# SUM ..." and "# FINAL <suffix>".
 *   agIF_gen pa NAME P R FPRE         prefix P as a call transducer over a suffix Y (oracle: an E-move onto cell |P| is one out-call,
 *                                     which returns D on cell |P|-1).  Rules for every segment of one full cycle of input calls
 *                                     (the content after the cycle must equal P: checked).  Then the FRONT: the R-th out-call of the
 *                                     cycle is taken to return A instead; Y's content is FPRE (a prefix; reading beyond it is a
 *                                     failure); the rest of that input call and the following input calls are DIRECT rules on the
 *                                     window 1 P FPRE, until an input call returns A.  Prints "# CYCLE ...", "# FRONT ...", "# WINDOW <final>".
 * Each rule's window is exactly the cells between the left cell and the last cell of the window; a rule never reads outside
 * (the generator stops a segment when the head moves onto the cell beyond the window, or onto the left cell). rc3 re-checks all. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static unsigned char t[1<<16]; static int W, MXH, TRC;   /* window t[0..W-1]; t[0] = the left cell */
static void side(const unsigned char*a,int lo,int hi){ for(int i=lo;i<hi;i++){ if((i-lo)%16==0) putchar(' '); putchar('0'+a[i]); } }   /* concrete tokens of <= 16 cells (rc3 allows 32) */
static void prule(const char*nm,int s0,int h0,const unsigned char*t0,int s1,int h1,long st){
  int E=(h1>=W||getenv("NOTRIM"))?W:MXH+1;   /* left-ending rule: window up to the last cell read */
  printf("RULE %s DIRECT\nP %c",nm,'A'+s0); side(t0,0,h0); printf(" |"); side(t0,h0,E); printf("\nQ %c",'A'+s1);
  side(t,0,h1<E?h1:E); printf(" |"); side(t,h1<E?h1:E,E); printf("\nSTEP %ld\nEND\n",st); }
/* run from (state s, head h) until the head is on cell 0 or on cell W; returns steps, sets *S,*H */
static long run(int s,int h,int*S,int*H){ long st=0; MXH=h; while(h>0&&h<W){ if(h>MXH) MXH=h; int r=t[h]; if(TRC) printf("# T %ld h=%d %c\n",st,h,'A'+s); if(NX[s][r]<0){ printf("# HALT\n"); exit(1); }
    t[h]=WR[s][r]; h+=MV[s][r]; s=NX[s][r]; st++; if(st>100000000){ printf("# LOOP\n"); exit(1);} } *S=s; *H=h; return st; }
int main(int argc,char**argv){
  static unsigned char t0[1<<16]; char nm[256];
  if(argc>=4 && !strcmp(argv[1],"iso")){
    const char*N=argv[2]; const char*X=argv[3]; int n=strlen(X); static unsigned char tape[1<<16]; memset(tape,0,sizeof tape);
    for(int i=0;i<n;i++) tape[1+i]=X[i]-'0'; tape[0]=1; long c=0; int S=3;
    while(S==3){ c++; /* find extent: dry run on a copy */
      static unsigned char cp[1<<16]; memcpy(cp,tape,sizeof tape); int h=1,s=4,mx=1; long st=0;
      while(h>0){ int r=cp[h]; if(NX[s][r]<0){ printf("# HALT\n"); return 1;} cp[h]=WR[s][r]; h+=MV[s][r]; s=NX[s][r]; st++; if(h>mx) mx=h; if(h>60000) return 1; }
      W=mx+1; memcpy(t,tape,W); memcpy(t0,tape,W); int H; long st2=run(4,1,&S,&H);
      sprintf(nm,"%s_c%ld",N,c); prule(nm,4,1,t0,S,H,st2); memcpy(tape,t,W); }
    int e=60000; while(e>1&&tape[e-1]==0) e--; printf("# SUM %s calls=%ld last=%c\n# FINAL ",N,c,'A'+S); for(int i=1;i<e;i++) putchar('0'+tape[i]); putchar('\n');
    return 0; }
  if(argc>=6 && !strcmp(argv[1],"pa")){
    const char*N=argv[2]; const char*P=argv[3]; int R=atoi(argv[4]); const char*F=argv[5]; int w=strlen(P), L=strlen(F);
    t[0]=1; for(int i=0;i<w;i++) t[1+i]=P[i]-'0'; W=1+w;
    long call=0; int outs=0, outcall[64], no=0; int S,H;
    /* normal mode: one full cycle */
    for(;;){ call++; int s=4,h=1,seg=0; long st;
      for(;;){ memcpy(t0,t,W); st=run(s,h,&S,&H); seg++; sprintf(nm,"%s_n%ld_%d",N,call,seg); prule(nm,s,h,t0,S,H,st);
        if(H==W){ if(S!=4){ printf("# ANOMALY out-move in state %c\n",'A'+S); return 1;} outs++; if(no<64) outcall[no++]=call; s=3; h=W-1; continue; }
        break; }
      if(S!=3){ printf("# ANOMALY input call %ld returns %c\n",call,'A'+S); return 1; }
      int same=1; for(int i=0;i<w;i++) if(t[1+i]!=P[i]-'0') same=0;
      if(same) break; if(call>100000){ printf("# NO CYCLE\n"); return 1; } }
    printf("# CYCLE %s length=%ld outs=%d at calls",N,call,outs); for(int i=0;i<no;i++) printf(" %d",outcall[i]); printf("\n");
    if(R<1||R>outs){ printf("# BAD R\n"); return 1; }
    /* replay the cycle up to the R-th out-call (deterministic: same as above) */
    t[0]=1; for(int i=0;i<w;i++) t[1+i]=P[i]-'0'; W=1+w; int got=0; long c2=0; int s=4,h=1;
    while(got<R){ c2++; s=4; h=1; for(;;){ run(s,h,&S,&H); if(H==W){ got++; if(got==R) break; s=3; h=W-1; continue; } break; } }
    /* front: Y returned A; attach FPRE */
    for(int i=0;i<L;i++) t[1+w+i]=F[i]-'0'; W=1+w+L; s=0; h=w; long fc=0; long fst=0;
    for(;;){ TRC=(getenv("TRF")&&atol(getenv("TRF"))==fc); memcpy(t0,t,W); long st=run(s,h,&S,&H); fst+=st; TRC=0;
      if(fc==0) sprintf(nm,"%s_fA",N); else sprintf(nm,"%s_f%ld",N,fc);
      prule(nm,s,h,t0,S,H,st);
      if(H==W){ printf("# FRONT READS BEYOND FPRE (%d cells) in front call %ld\n",L,fc); return 1; }
      if(S==0) break; if(S!=3){ printf("# ANOMALY front call %ld returns %c\n",fc,'A'+S); return 1; }
      fc++; s=4; h=1; }
    printf("# FRONT %s A-return of Y at out-call %d = input call %ld of the cycle; then %ld further input calls; the last returns A; %ld steps\n",N,R,c2,fc,fst);
    printf("# WINDOW "); for(int i=1;i<W;i++) putchar('0'+t[i]); putchar('\n'); return 0; }
  if(argc>=6 && !strcmp(argv[1],"seg")){   /* seg NAME STATE LEFT RIGHT : one DIRECT rule from (STATE, head on RIGHT[0]) until the head leaves the window */
    const char*N=argv[2]; int s=argv[3][0]-'A'; const char*Lf=argv[4]; const char*Rt=argv[5]; int a=strlen(Lf), b=strlen(Rt);
    for(int i=0;i<a;i++) t[i]=Lf[i]-'0'; for(int i=0;i<b;i++) t[a+i]=Rt[i]-'0'; W=a+b; memcpy(t0,t,W); int S,H;
    int h=a; long st=0; MXH=h; long stop=getenv("STOPAT")?atol(getenv("STOPAT")):-1; while(h>0&&h<W){ if(st==stop){ printf("# AT %ld h=%d(rel %d) %c : ",st,h,h-a,'A'+s); for(int i=0;i<W;i++){ if(i==h) putchar('['); putchar('0'+t[i]);} putchar('\n'); } if(h>MXH) MXH=h; int r=t[h]; if(NX[s][r]<0){ printf("# HALT\n"); return 1;} t[h]=WR[s][r]; h+=MV[s][r]; s=NX[s][r]; st++; }
    S=s; H=h; printf("# SEG %s exits %s in state %c after %ld steps\n",N,H<=0?"left":"right",'A'+S,st);
    printf("RULE %s DIRECT\nP %c",N,argv[3][0]); side(t0,0,a); printf(" |"); side(t0,a,W); printf("\nQ %c",'A'+S);
    if(H<=0){ printf(" |"); side(t,0,W); } else { side(t,0,W); printf(" |"); } printf("\nSTEP %ld\nEND\n",st); return 0; }
  fprintf(stderr,"usage\n"); return 1; }
