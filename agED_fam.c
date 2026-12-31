/* agED_fam.c (agent ED): symbolic certificates, for EVERY n, of AGDZ's misaligned-pass family edges.
   A family key is (lineage, state, head, W2, T, exit): the run of F06 on the window W2 (0101)^m T, started at cell `head`
   of W2 in `state`, for every unit count m. For KL in 0..3 and KR in 1..3 the window is written
       Lc = W2 (0101)^KL ,  block u^n (u = 0101 at the start) ,  Rc = (0101)^KR T
   and the run is simulated with the head in Lc or Rc only. Whenever the head enters the block it must cross it
   uniformly, and the crossing is a block lemma proved by INDUCTION:
     XR (enter from the left onto the unit's cell 0 in state q, leave right in q, unit u -> u'):
        P q | u^n y      Q q u'^n | y          BASE (empty)  INDSTEP STEP k; APPLY self
     XL (anchor: head on the cell z right of the block in state s, s on z moves left into state q; the unit is crossed
        right-to-left and its last step is again s on z at the unit's cell 0):
        P s x u^n | z    Q q | x u''^n z'      BASE STEP 1   INDSTEP STEP 1+k; APPLY self
   (x = the cell left of the block, never read; y = the cell right of the block, never read.)
   The family rule (DIRECT, every n) is: STEP / APPLY lines from P = Lc u^n Rc to Q, one step before the window exit.
   Then, for every m = KL+KR .. KL+KR+MMAX, a plain concrete run of W2 (0101)^m T is compared with Q[n := m-KL-KR],
   the exit step is applied, the content is split as agDZ_reg/agEB_clos do (M split, S split at side L), and every
   piece is looked up in the node set; the E0 steps of the concrete run are checked against 1101?0 with the cells
   beyond the window taken from every right-neighbour start (8 L-words and 6-cell prefixes of all lower side-l nodes).
   Usage: fam NODESET KEYS LEMMAFILE RULEFILE MMAX  (stdout: one REPORT line per key, then SUMMARY) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static const char*S="ABCDEF";
static const char*LWs[8]={"0101","0111","010111","011111","01011111","01111111","0101111111","0111111111"};
static const char*RNs[15]={"1011","101100","101111","10110000","10110011","10111100","10111111",
 "1011000000","1011000011","1011001100","1011001111","1011110000","1011110011","1011111100","1011111111"};
#define HS (1<<16)
static char *hs[HS];
static unsigned hf(const char*s){unsigned x=2166136261u;while(*s){x^=(unsigned char)*s++;x*=16777619u;}return x&(HS-1);}
static int inset(const char*s){unsigned x=hf(s);while(hs[x]){if(!strcmp(hs[x],s))return 1;x=(x+1)&(HS-1);}return 0;}
static void add(const char*s){unsigned x=hf(s);while(hs[x]){if(!strcmp(hs[x],s))return;x=(x+1)&(HS-1);}hs[x]=strdup(s);}
static char NB[20000][8]; static int nnb;
/* ---------- lemmas ---------- */
static char LN[64][128]; static char*LT[64]; static int nl; static FILE*LF;
static long CURK; static long nxr2; static int KLMAX=3;
static unsigned hstr(const char*s){unsigned x=2166136261u;while(*s){x^=(unsigned char)*s++;x*=16777619u;}return x;}
static int havelem(const char*n){ for(int i=0;i<nl;i++) if(!strcmp(LN[i],n)) return 1; return 0; }
static void cells(char*o,const char*c,int a,int b){ for(int i=a;i<b;i++){ char t[4]; sprintf(t," %c",c[i]); strcat(o,t);} }
/* XR: returns k (steps) or -1; fills u2 */
static int simXR(const char*u,int q,char*u2){ char c[5]; memcpy(c,u,4); c[4]=0; int p=0,s=q,k=0;
  while(p>=0&&p<4){ int r=c[p]-'0'; if(s==5&&r==0) return -1; c[p]='0'+Wr[s][r]; p+=Mv[s][r]; s=Nx[s][r]; k++; if(k>1000) return -1; }
  if(p<0||s!=q) return -1; memcpy(u2,c,5); return k; }
/* XL: start at cell 3 in state q (= Nx[sg][z]); returns k = steps until the head is at cell 0 in (sg,z) about to exit left */
static int simXL(const char*u,int sg,int z,char*u2){ char c[5]; memcpy(c,u,4); c[4]=0; int q=Nx[sg][z]; int p=3,s=q,k=0;
  for(;;){ if(p<0||p>=4) return -1; int r=c[p]-'0'; if(s==5&&r==0) return -1;
    if(p==0&&Mv[s][r]<0){ if(s!=sg||r!=z) return -1; c[0]='0'+Wr[s][r]; memcpy(u2,c,5); return k; }
    c[p]='0'+Wr[s][r]; p+=Mv[s][r]; s=Nx[s][r]; k++; if(k>1000) return -1; } }
static void lemXR(const char*u,int q,const char*Rc,const char*u2,int k,char*name){
  sprintf(name,"XR%ld_%c_%s_%08x_%d",CURK,S[q],u,hstr(Rc),(int)strlen(Rc)); if(havelem(name)) return; strcpy(LN[nl],name); LT[nl]=malloc(4000);
  char p[1500]="",qq[1500]=""; cells(p,Rc,0,strlen(Rc)); strcpy(qq,p);
  sprintf(LT[nl++],"RULE %s INDUCTION n\nP %c | %s^n%s\nQ %c %s^n |%s\nBASE\nINDSTEP\nSTEP %d\nAPPLY %s\nEND\n",name,S[q],u,p,S[q],u2,qq,k,name); }
static void lemXL(const char*u,int sg,int z,const char*Lc,const char*u2,int k,char*name){
  int a=strlen(Lc); sprintf(name,"XL%ld_%c%d_%s_%08x_%d",CURK,S[sg],z,u,hstr(Lc),a); if(havelem(name)) return; strcpy(LN[nl],name); LT[nl]=malloc(4000);
  char p[1500]="",q1[1500]=""; cells(p,Lc,0,a); cells(q1,Lc,0,a-1);
  sprintf(LT[nl++],"RULE %s INDUCTION n\nP %c%s %s^n | %d\nQ %c%s | %c %s^n %d\nBASE\nSTEP 1\nINDSTEP\nSTEP %d\nAPPLY %s\nEND\n",name,S[sg],p,u,z,S[Nx[sg][z]],q1,Lc[a-1],u2,Wr[sg][z],1+k,name); }

/* XR2: crossing with the previous unit as context: window c4|u, head at cell 4 in state q; must stay in [0,7], leave right
   from cell 7 in state q, and turn u into c4 (so the next unit sees the same context); u2 = the new context unit. */
static int simXR2(const char*c4,const char*u,int q,char*u2){ char c[9]; memcpy(c,c4,4); memcpy(c+4,u,4); c[8]=0; int p=4,s=q,k=0;
  while(p>=0&&p<8){ int r=c[p]-'0'; if(s==5&&r==0) return -1; c[p]='0'+Wr[s][r]; p+=Mv[s][r]; s=Nx[s][r]; k++; if(k>1000) return -1; }
  if(p<0||s!=q||memcmp(c+4,c4,4)) return -1; memcpy(u2,c,4); u2[4]=0; return k; }
static void lemXR2(const char*c4,const char*u,int q,const char*Rc,const char*u2,int k,char*name){
  sprintf(name,"XS%ld_%c_%s_%s_%08x_%d",CURK,S[q],c4,u,hstr(Rc),(int)strlen(Rc)); if(havelem(name)) return; strcpy(LN[nl],name); LT[nl]=malloc(4000);
  char p[1500]=""; cells(p,Rc,0,strlen(Rc));
  sprintf(LT[nl++],"RULE %s INDUCTION n\nP %c %c %c %c %c | %s^n%s\nQ %c %s^n %c %c %c %c |%s\nBASE\nINDSTEP\nSTEP %d\nAPPLY %s\nEND\n",name,S[q],c4[0],c4[1],c4[2],c4[3],u,p,S[q],u2,c4[0],c4[1],c4[2],c4[3],p,k,name); }
/* ---------- splits (as agEB_clos) ---------- */
static int tokw(const char*c,int p,int n,int side){
  if(side=='R'){ for(int k=14;k>=0;k--){int l=strlen(RNs[k]); if(p+l<=n&&!strncmp(c+p,RNs[k],l)) return l;} }
  else { for(int k=7;k>=0;k--){int l=strlen(LWs[k]); if(p+l<=n&&!strncmp(c+p,LWs[k],l)) return l;} } return 0; }
static char PCS[64][400]; static int npc;
static void pieces(const char*c,int n,int side,int low,int domid){
  if(domid){ for(int p=5;p<n;p++){ int q=p,cnt=0,w; while(q<n&&(w=tokw(c,q,n,side))&&q+w<=n-5){q+=w;cnt++;}
      if(cnt>=1&&n-q>=5){ pieces(c,p,side,low,1); pieces(c+q,n-q,side,1,0); return; } } }
  int m=n; if(side=='L'){ int again=1; while(again){ again=0; for(int k=7;k>=0;k--){int l=strlen(LWs[k]); if(m-l>=7&&!strncmp(c+m-l,LWs[k],l)){ m-=l; again=1; break; } } } }
  if(npc<64){ memcpy(PCS[npc],c,m); PCS[npc][m]=':'; PCS[npc][m+1]=low?side+32:side; PCS[npc][m+2]=0; npc++; } }
/* ---------- concrete member run ---------- */
static long viol,und,chainst; static char TK[100][16]; static int ntk;
static int concrete(const char*w,int h,int st,char*out,int*hout,int*sout,int*dir){ /* run until exit; out = content BEFORE exit step */
  int n=strlen(w); char c[1200]; strcpy(c,w);
  for(long t=0;t<10000000;t++){ int r=c[h]-'0'; if(st==5&&r==0) return -1; if((st==2&&r==0)||(st==5&&r==1)) chainst++;
    if(st==4&&r==0){ int anyis=0,anyc=0; int nb=(h+6>=n)?nnb:1;
      for(int q=0;q<nb;q++){ char x[6]; int kn=1; for(int i=1;i<=6;i++){ int y=h+i; char ch; if(y<n) ch=c[y]; else { int j=y-n; ch=j<(int)strlen(NB[q])?NB[q][j]:'?'; } x[i-1]=ch; if(ch=='?') kn=0; }
        int m0=(x[0]!='0')&&(x[1]!='0')&&(x[2]!='1')&&(x[3]!='0')&&(x[5]!='1'); if(m0){ if(kn) anyis=1; else anyc=1; } }
      if(anyis) viol++; else if(anyc) und++;
      if(h+6>=n) for(int s2=0;s2<64;s2++){ char x[6]; for(int i=1;i<=6;i++){ int y=h+i; x[i-1]= y<n? c[y] : '0'+((s2>>(5-(y-n)))&1); }
        if(x[0]=='1'&&x[1]=='1'&&x[2]=='0'&&x[3]=='1'&&x[5]=='0'){ char key[16]; int o=n-h; sprintf(key,"%d:",o); int q=strlen(key); for(int y=h+1;y<n;y++) key[q++]=c[y]; key[q]=0;
          int f=0; for(int i=0;i<ntk;i++) if(!strcmp(TK[i],key)){ f=1; break; } if(!f&&ntk<100) strcpy(TK[ntk++],key); } } }
    int nh=h+Mv[st][r]; if(nh<0||nh>=n){ strcpy(out,c); *hout=h; *sout=st; *dir=nh<0?'L':'R'; return 0; }
    c[h]='0'+Wr[st][r]; h=nh; st=Nx[st][r]; }
  return -2; }
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"r"); char line[2000];
  for(int k=0;k<8;k++) strcpy(NB[nnb++],LWs[k]);
  while(fscanf(f,"%599s",line)==1){ add(line); int L=strlen(line); if(line[L-1]=='l'){ char p[8]; int m=L-2<6?L-2:6; memcpy(p,line,m); p[m]=0; strcpy(NB[nnb++],p);} } fclose(f);
  FILE*K=fopen(argv[2],"r"); LF=fopen(argv[3],"w"); FILE*RF=0; int inchunk=0,nchunk=0; long nlem=0; int MMAX=atoi(argv[5]); if(getenv("KLMAX")) KLMAX=atoi(getenv("KLMAX"));
  long nk=0,nok=0,nfailsym=0,nfailex=0,nfailpc=0,nfailcmp=0,nrule=0; long vtot=0,utot=0;
  while(fgets(line,2000,K)){ char lin[4],st0[4],W2[600],T[64],ex[4],ml[400]; int h0;
    if(sscanf(line,"%3s %3s %d %599s %63s %3s %399s",lin,st0,&h0,W2,T,ex,ml)!=7) continue; nk++; if(!strcmp(T,"-")) T[0]=0;
    nl=0; CURK=nk; int low=(lin[0]=='l'); int st00=strchr(S,st0[0])-S; int done=0; char why[200]="nosym";
    for(int KR=1;KR<=3&&!done;KR++) for(int KL=0;KL<=KLMAX&&!done;KL++){
      char Lc[700],Rc[700]; strcpy(Lc,W2); for(int i=0;i<KL;i++) strcat(Lc,"0101"); Rc[0]=0; for(int i=0;i<KR;i++) strcat(Rc,"0101"); strcat(Rc,T);
      int a=strlen(Lc), b=strlen(Rc); char u[5]="0101"; int zone=0, idx=h0, st=st00; int pend=0; char proof[8000]=""; int ok=1; char tmp[200];
      int lemstart=nl; int exdir=0, exst=0;
      for(long it=0;it<200000;it++){
        if(zone==0){ int r=Lc[idx]-'0'; if(st==5&&r==0){ok=0;break;} int nh=idx+Mv[st][r];
          if(nh<0){ exdir='L'; exst=Nx[st][r]; break; }
          Lc[idx]='0'+Wr[st][r]; st=Nx[st][r]; idx=nh; pend++;
          if(idx==a){ char u2[5]; int k=simXR(u,st,u2);
            if(k<0&&a>=4){ char c4[5]; memcpy(c4,Lc+a-4,4); c4[4]=0; int k2=simXR2(c4,u,st,u2);
              if(k2>=0){ char nm[128]; lemXR2(c4,u,st,Rc,u2,k2,nm); sprintf(tmp,"STEP %d\nAPPLY %s n:=n\n",pend,nm); strcat(proof,tmp); pend=0;
                a-=4; Lc[a]=0; char nr[700]; strcpy(nr,c4); strcat(nr,Rc); strcpy(Rc,nr); b+=4; memcpy(u,u2,5); zone=2; idx=4; nxr2++; continue; } }
            if(k<0){ok=0; if(KR==3&&KL==KLMAX) sprintf(why,"XR_nonuniform_%c_%s",S[st],u); break;} char nm[128]; lemXR(u,st,Rc,u2,k,nm);
            sprintf(tmp,"STEP %d\nAPPLY %s n:=n\n",pend,nm); strcat(proof,tmp); pend=0; memcpy(u,u2,5); zone=2; idx=0; } }
        else { int r=Rc[idx]-'0'; if(st==5&&r==0){ok=0;break;} int nh=idx+Mv[st][r];
          if(nh>=b){ exdir='R'; exst=Nx[st][r]; break; }
          if(nh<0){ if(a<1){ok=0;break;} char u2[5]; int k=simXL(u,st,r,u2); if(k<0){ok=0; if(KR==3&&KL==KLMAX) sprintf(why,"XL_nonuniform_%c%d_%s",S[st],r,u); break;} char nm[128]; lemXL(u,st,r,Lc,u2,k,nm);
            if(pend){ sprintf(tmp,"STEP %d\n",pend); strcat(proof,tmp); } sprintf(tmp,"APPLY %s n:=n\n",nm); strcat(proof,tmp); pend=0;
            int q=Nx[st][r]; Rc[0]='0'+Wr[st][r]; memcpy(u,u2,5); zone=0; idx=a-1; st=q; continue; }
          Rc[idx]='0'+Wr[st][r]; st=Nx[st][r]; idx=nh; pend++; }
        if(strlen(proof)>7000){ok=0;break;} }
      if(!ok||!exdir){ /* roll back lemmas of this attempt */ nl=lemstart; continue; }
      if(pend){ sprintf(tmp,"STEP %d\n",pend); strcat(proof,tmp); }
      char exk = exdir=='L' ? (exst==3?'L':'X') : (exst==4?'R':(exst==0?'C':'X'));
      /* concrete members: compare with Q, exit, pieces, H' */
      char Qs[1400]; /* Q content with block expanded later */
      int bad=0, cmpbad=0; char pc0[64][400]; int npc0=-1, stab=-1; long v0=viol,u0=und;
      for(int n=0;n<=MMAX;n++){ int m=KL+KR+n; char w[1300]; strcpy(w,W2); for(int i=0;i<m;i++) strcat(w,"0101"); strcat(w,T);
        char out[1300]; int ho,so,dr; if(concrete(w,h0,st00,out,&ho,&so,&dr)){ cmpbad++; break; }
        /* symbolic Q instance */
        char qi[1300]; strcpy(qi,Lc); for(int i=0;i<n;i++) strcat(qi,u); strcat(qi,Rc); int qh = zone==0? idx : a+4*n+idx;
        if(strcmp(qi,out)||qh!=ho||so!=st||dr!=exdir){ cmpbad++; break; }
        int L=strlen(out); out[ho]='0'+Wr[so][out[ho]-'0'];
        npc=0; int side = (exk=='L')?'L':'R'; pieces(out,L,side,low,1);
        for(int i=0;i<npc;i++) if(!inset(PCS[i])){ bad++; if(bad<3) fprintf(stderr,"NOTIN %s (key %s)",PCS[i],line); }
        /* stability: same piece list as the previous n */
        int same = (npc==npc0); if(same) for(int i=0;i<npc;i++) if(strcmp(PCS[i],pc0[i])) same=0;
        if(!same) stab=n+1; npc0=npc; for(int i=0;i<npc;i++) strcpy(pc0[i],PCS[i]); }
      vtot+=viol-v0; utot+=und-u0;
      if(cmpbad){ nl=lemstart; sprintf(why,"cmp"); continue; }
      done=1; nrule++;
      /* print the family rule */
      char P[3000]="", Q[3000]="";
      sprintf(P,"P %c",st0[0]); { char W[700]; strcpy(W,W2); for(int i=0;i<KL;i++) strcat(W,"0101"); int aa=strlen(W); cells(P,W,0,h0); strcat(P," |"); cells(P,W,h0,aa); strcat(P," 0101^n"); char R0[700]=""; for(int i=0;i<KR;i++) strcat(R0,"0101"); strcat(R0,T); cells(P,R0,0,strlen(R0)); }
      sprintf(Q,"Q %c",S[st]); if(zone==0){ cells(Q,Lc,0,idx); strcat(Q," |"); cells(Q,Lc,idx,a); strcat(Q," "); strcat(Q,u); strcat(Q,"^n"); cells(Q,Rc,0,b); }
      else { cells(Q,Lc,0,a); strcat(Q," "); strcat(Q,u); strcat(Q,"^n"); cells(Q,Rc,0,idx); strcat(Q," |"); cells(Q,Rc,idx,b); }
      if(inchunk+nl+1>500||!RF){ if(RF) fclose(RF); char fn[300]; sprintf(fn,"%s_%03d.rule",argv[4],nchunk++); RF=fopen(fn,"w"); fprintf(RF,"SPEC 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC\n"); inchunk=0; }
      for(int i=0;i<nl;i++){ fputs(LT[i],RF); inchunk++; } nlem+=nl;
      fprintf(RF,"# key %s",line); fprintf(RF,"RULE F%ld DIRECT\n%s\n%s\n%sEND\n",nk,P,Q,proof); inchunk++;
      int exm = (exk==ex[0]);
      printf("REPORT %ld KL=%d KR=%d exit=%c key_exit=%c match=%d pieces_notin=%d stable_from_n=%d viol=%ld undet=%ld | %s",nk,KL,KR,exk,ex[0],exm,bad,stab,viol-v0,und-u0,line);
      if(!exm) nfailex++; if(bad) nfailpc++; if(exm&&!bad) nok++;
    }
    if(!done){ printf("REPORT %ld FAIL %s | %s",nk,why,line); if(!strcmp(why,"cmp")) nfailcmp++; else nfailsym++; }
  }
  fclose(LF); if(RF) fclose(RF); printf("TAILKEYS (offset:region cells of an E0 that would match 1101?0 for some 6-cell tail start):"); for(int i=0;i<ntk;i++) printf(" %s",TK[i]); printf("\n");
  printf("SUMMARY keys=%ld rules=%ld ok=%ld failsym=%ld failcmp=%ld exitmismatch=%ld piecesNotIn=%ld lemmas=%ld viol=%ld undet=%ld chainsteps=%ld\n",nk,nrule,nok,nfailsym,nfailcmp,nfailex,nfailpc,nlem,vtot,utot,chainst);
  return 0; }
