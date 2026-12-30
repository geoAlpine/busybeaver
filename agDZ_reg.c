/* agDZ_reg.c (agent DZ, 2026-12-31): the front-region automaton of F06, extended from agDX_reg.c (agent DX; its header follows).
 * Additions (all used for AGDZ section 2):
 *   env RNS / LWS : the R-nodes / L-words allowed in left / right merges (default: all 15 / all 8)
 *   env DEPTH     : cap on merges inside one run (only the (0101)^n chains of misaligned passes reach it)
 *   flag Q        : split prefix L-words at side L;  flag M (env KM2, BLK): split a region X | tokens | Y in the middle;
 *                   with flag y the right piece Y and all its descendants are "lower" regions (side letter l/r):
 *                   lower regions also accept left entries in state A;
 *   flag c        : on a right exit in a state other than E, also add the node (content, R) (collision with a lower region)
 *   env PFXFILE   : possible first cells of a right neighbour (L-words and lower side-l regions) for the H' check beyond the end
 *   env RULES=f   : write every edge as a rule_check DIRECT rule (window sides, stops one step before the exit) to f;
 *                   the comment line gives the node, the exit and the merge history
 *   flags m, x, n, v : print merges, split pieces, nodes, edges
 * Main run (AGDZ):  PFXFILE=agDZ_pfx.txt KM2=5 DEPTH=12 KMIN=7 ./agDZ_reg SMycn 0100111:L   -> 13878 nodes, viol=0 undet=0
 */
/* reg.c (agent DX): a special region of F06's tape as a finite automaton whose neighbours are TOKEN black boxes.
 * Left neighbour: a token word (even tokens).  Right neighbour: a token word, or blank ('$' seed: region extends to hi).
 * Node = (content, side).  side L: next event is a left entry in state E (a token's right exit).
 *                          side R: next event is a return in state D from the right (a token's left exit).
 * Run from the entry until the head leaves the region:
 *   left exit in D            -> node (content, L)       (contract return for the left token)
 *   left exit in other state  -> MERGE: the left token is in one of its R-nodes; prepend each R-node, continue
 *   right exit in E           -> node (content, R)       (contract left entry for the right token)
 *   right exit in other state -> MERGE: the right token is an L-word; append each L-word, continue
 * Splits at node creation (sound for any choice; tokens split off then follow their certified automata):
 *   side L: split off suffix L-words (they become right-neighbour tokens, in L-nodes, head left of them)
 *   side R: split off prefix R-nodes when flag PR (they become left-neighbour tokens)
 * Checks: F0 (halt), every E0's right side c(e+1..e+6) vs H' (1101?0); beyond the right end: token => 0,1,?,..; blank => 0.
 * Usage: reg FLAGS SEED...   SEED = content:L|R  (content may end with $ = blank beyond)
 *   FLAGS: string of letters: S = suffix split at L, P = prefix split at R, v = verbose edges
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
const char*LW0[8]={"0101","0111","010111","011111","01011111","01111111","0101111111","0111111111"};
const char*RN0[15]={"1011","101100","101111","10110000","10110011","10111100","10111111",
 "1011000000","1011000011","1011001100","1011001111","1011110000","1011110011","1011111100","1011111111"};
#define MXN 400000
const char *LW[16],*RN[32]; int NLW=8;
#define WMAX 160
int DEPTH=6; int capn=MXN; int KMIN=1, NRN=15; char *nodes[MXN]; int nn=0; char flags[32];
long halts=0,viol=0,und=0,merL=0,merR=0,edges=0,toowide=0,loops=0,e0s=0,chainst=0,splitS=0,splitP=0;
#define HS (1<<20)
int hidx[HS];
unsigned hh(const char*s){ unsigned x=2166136261u; while(*s){ x^=(unsigned char)*s++; x*=16777619u;} return x&(HS-1); }
int lookup(const char*s){ unsigned x=hh(s); while(hidx[x]){ if(!strcmp(nodes[hidx[x]-1],s)) return hidx[x]-1; x=(x+1)&(HS-1);} return -1; }
void hins(int i){ unsigned x=hh(nodes[i]); while(hidx[x]) x=(x+1)&(HS-1); hidx[x]=i+1; }
long nColl=0; char PFX[4096][8]; int NPFX=0; char isYn[MXN]; int AONLY=0; int curLow=0; int KM2=5, BLK=1; long splitM=0; int YPEND=0;
int addnode(char*c,int blank,char side);
static int tokat(const char*c,int p,char side){ /* width of a token word piece at p (R-node at side R, L-word at side L), longest first */
  if(side=='R'){ for(int k=14;k>=0;k--){ int l=strlen(RN0[k]); if(!strncmp(c+p,RN0[k],l)) return l; } }
  else { for(int k=7;k>=0;k--){ int l=strlen(LW0[k]); if(!strncmp(c+p,LW0[k],l)) return l; } } return 0; }
int addnode(char*c,int blank,char side){
  char buf[WMAX+8]; int n=strlen(c);
  if(strchr(flags,'M')&&!blank){ for(int p=KM2;p<n;p++){ int q=p,cnt=0,w; while(q<n&&(w=tokat(c,q,side))&&q+w<=n-KM2){ q+=w; cnt++; } if(cnt>=BLK&&n-q>=KM2){
        char X[WMAX+8]; memcpy(X,c,p); X[p]=0; splitM++; { int xi=addnode(X,0,side); if(strchr(flags,'x')) printf("XNODE %d\n",xi); } YPEND=1; memmove(c,c+q,n-q+1); n-=q; break; } } }
  if(side=='L'&&strchr(flags,'S')&&!blank){ int again=1; while(again){ again=0; for(int k=7;k>=0;k--){ int l=strlen(LW0[k]); if(n-l>=KMIN&&!strncmp(c+n-l,LW0[k],l)){ n-=l; c[n]=0; splitS++; again=1; break; } } } }
  if(side=='L'&&strchr(flags,'Q')&&!0){ int again=1; while(again){ again=0; for(int k=7;k>=0;k--){ int l=strlen(LW0[k]); if(n-l>=KMIN&&!strncmp(c,LW0[k],l)){ memmove(c,c+l,n-l+1); n-=l; splitP++; again=1; break; } } } }
  if(side=='R'&&strchr(flags,'P')){ int again=1; while(again){ again=0; for(int k=14;k>=0;k--){ int l=strlen(RN0[k]); if(n>l&&!strncmp(c,RN0[k],l)){ memmove(c,c+l,n-l+1); n-=l; splitP++; again=1; break; } } } }
  int isY=YPEND; YPEND=0; char sd=side; if(strchr(flags,'y')&&(isY||curLow)) sd=side+32;
  sprintf(buf,"%s%s:%c",c,blank?"$":"",sd);
  int i=lookup(buf); if(i>=0){ if(isY) isYn[i]=1; if(isY&&strchr(flags,'x')) printf("YNODE %d\n",i); return i; } if(nn>=capn){printf("TOO MANY NODES\n"); for(int j=0;j<capn;j++) printf("node %d %s\n",j,nodes[j]); exit(1);} nodes[nn]=strdup(buf); hins(nn); if(isY) isYn[nn]=1; if(isY&&strchr(flags,'x')) printf("YNODE %d\n",nn); return nn++; }
int cur;  /* node being expanded */
FILE*RF=0; long nrule=0;
char MH[4096];
void emitrule(const char*orig,int he,int se,const char*c,int ph,int ps,long tt,const char*exitk,int to,const char*after){
  if(!RF) return; nrule++; int n=strlen(orig);
  fprintf(RF,"# node %d -> node %d (%s); after the exit step: %s; merges:%s\nRULE Z%ld DIRECT\nP %c",cur,to,exitk,after,MH,nrule,"ABCDEF"[se]);
  for(int i=0;i<he;i++) fprintf(RF," %c",orig[i]); fprintf(RF," |"); for(int i=he;i<n;i++) fprintf(RF," %c",orig[i]);
  fprintf(RF,"\nQ %c","ABCDEF"[ps]); for(int i=0;i<ph;i++) fprintf(RF," %c",c[i]); fprintf(RF," |"); for(int i=ph;i<n;i++) fprintf(RF," %c",c[i]);
  fprintf(RF,"\n"); if(tt>0) fprintf(RF,"STEP %ld\n",tt); fprintf(RF,"END\n"); }
void run2(char*c0,int blank,int h,int st,int depth,const char*orig,int he,int se,long t0,char*pc,int ph,int ps);
void run(char*c0,int blank,int h,int st,int depth){ MH[0]=0; run2(c0,blank,h,st,depth,c0,h,st,0,0,0,0); }
void run2(char*c0,int blank,int h,int st,int depth,const char*orig,int he,int se,long t0,char*pc0,int ph,int ps){
  char c[WMAX+8]; strcpy(c,c0); int n=strlen(c); long t=t0; char pc[WMAX+8]; if(pc0) strcpy(pc,pc0); else strcpy(pc,c0);
  for(;;){
    if(h<0){ if(st==3){ char cc[WMAX+8]; strcpy(cc,c); int to=addnode(c,blank,'L'); edges++; emitrule(orig,he,se,pc,ph,ps,t-1,"exit left in D",to,cc); if(strchr(flags,'v')) printf("edge %d -> %d (exitL D)\n",cur,to); return; }
      merL++; if(strchr(flags,'m')) printf("MERGEL node %d %s st=%c\n",cur,nodes[cur],"ABCDEF"[st]); if(depth>DEPTH){ printf("MERGE DEPTH node %d\n",cur); loops++; return; }
      for(int k=0;k<NRN;k++){ char d[WMAX+8]; int l=strlen(RN[k]); if(n+l>WMAX){toowide++; return;} sprintf(d,"%s%s",RN[k],c); int ml=strlen(MH); sprintf(MH+ml," L%s",RN[k]); char o2[WMAX+8]; sprintf(o2,"%s%s",RN[k],orig); char p2[WMAX+8]; sprintf(p2,"%s%s",RN[k],pc); run2(d,blank,l-1,st,depth+1,o2,he+l,se,t,p2,ph+l,ps); MH[ml]=0; } return; }
    if(h>=n){ if(blank){ c[n]='0'; c[n+1]=0; n++; if(n>WMAX){ toowide++; printf("TOO WIDE node %d\n",cur); return; } }
      else { if(st==4){ char cc[WMAX+8]; strcpy(cc,c); int to=addnode(c,0,'R'); edges++; emitrule(orig,he,se,pc,ph,ps,t-1,"exit right in E",to,cc); if(strchr(flags,'v')) printf("edge %d -> %d (exitR E)\n",cur,to); return; }
        if(strchr(flags,'c')){ char cc[WMAX+8]; strcpy(cc,c); int to=addnode(c,0,'R'); strcpy(c,cc); edges++; nColl++; char eb[64]; sprintf(eb,"exit right in %c (collision branch)","ABCDEF"[st]); emitrule(orig,he,se,pc,ph,ps,t-1,eb,to,cc); if(strchr(flags,'v')) printf("edge %d -> %d (exitR %c coll)\n",cur,to,"ABCDEF"[st]); }
        merR++; if(strchr(flags,'m')) printf("MERGER node %d %s st=%c\n",cur,nodes[cur],"ABCDEF"[st]); if(depth>DEPTH){ printf("MERGE DEPTH node %d\n",cur); loops++; return; }
        for(int k=0;k<NLW;k++){ char d[WMAX+8]; int l=strlen(LW[k]); if(n+l>WMAX){toowide++; return;} sprintf(d,"%s%s",c,LW[k]); int ml=strlen(MH); sprintf(MH+ml," R%s",LW[k]); char o2[WMAX+8]; sprintf(o2,"%s%s",orig,LW[k]); char p2[WMAX+8]; sprintf(p2,"%s%s",pc,LW[k]); run2(d,0,h,st,depth+1,o2,he,se,t,p2,ph,ps); MH[ml]=0; } return; } }
    int r=c[h]-'0';
    if(st==5&&r==0){ halts++; printf("HALT node %d\n",cur); return; }
    if((st==2&&r==0)||st==5) chainst++;
    if(st==4&&r==0){ e0s++; char rs[7]; int known=1;
      for(int i=1;i<=6;i++){ int y=h+i; char ch; if(y<n) ch=c[y]; else if(blank) ch='0'; else if(y==n&&!strchr(flags,'u')) ch='0'; else if(y==n+1&&!strchr(flags,'u')) ch='1'; else {ch='?'; known=0;} rs[i-1]=ch; } rs[6]=0;
      int is = known&&rs[0]=='1'&&rs[1]=='1'&&rs[2]=='0'&&rs[3]=='1'&&rs[5]=='0';
      int could = rs[0]!='0'&&rs[1]!='0'&&rs[2]!='1'&&rs[3]!='0'&&rs[5]!='1';
      if(NPFX&&!blank&&h+6>=n){ /* beyond the right end: every possible right-neighbour start */
        is=0; could=0; for(int q=0;q<NPFX;q++){ char rr[7]; int kn=1; for(int i=1;i<=6;i++){ int y=h+i; char ch; if(y<n) ch=c[y]; else { int j=y-n; ch=j<(int)strlen(PFX[q])?PFX[q][j]:'?'; } if(ch=='?') kn=0; rr[i-1]=ch; } rr[6]=0;
          int i2=kn&&rr[0]=='1'&&rr[1]=='1'&&rr[2]=='0'&&rr[3]=='1'&&rr[5]=='0'; int c2=rr[0]!='0'&&rr[1]!='0'&&rr[2]!='1'&&rr[3]!='0'&&rr[5]!='1';
          if(i2) is=1; else if(c2) could=1; if(i2||c2) strcpy(rs,rr); } }
      if(is){viol++; printf("VIOL node %d %s E0@%d [%s]\n",cur,nodes[cur],h,rs);} else if(could){und++; printf("UNDET node %d %s E0@%d [%s]\n",cur,nodes[cur],h,rs);} }
    strcpy(pc,c); ph=h; ps=st; c[h]='0'+Wr[st][r]; h+=Mv[st][r]; st=Nx[st][r]; t++;
    if(t>2000000){ loops++; printf("LONG node %d\n",cur); return; }
  }
}
int main(int argc,char**argv){
  strcpy(flags,argv[1]); if(getenv("PFXFILE")){ FILE*pf=fopen(getenv("PFXFILE"),"r"); while(NPFX<4096&&fscanf(pf,"%7s",PFX[NPFX])==1) NPFX++; fclose(pf); } if(getenv("RULES")) RF=fopen(getenv("RULES"),"w"); for(int i=0;i<8;i++) LW[i]=LW0[i]; for(int i=0;i<15;i++) RN[i]=RN0[i];
  if(getenv("RNS")){ char*q=strdup(getenv("RNS")); NRN=0; for(char*tk=strtok(q,",");tk;tk=strtok(0,",")) RN[NRN++]=tk; }
  if(getenv("LWS")){ char*q=strdup(getenv("LWS")); NLW=0; for(char*tk=strtok(q,",");tk;tk=strtok(0,",")) LW[NLW++]=tk; } if(getenv("KMIN")) KMIN=atoi(getenv("KMIN")); if(getenv("NRN")&&!getenv("RNS")) NRN=atoi(getenv("NRN")); if(getenv("CAP")) capn=atoi(getenv("CAP")); if(getenv("DEPTH")) DEPTH=atoi(getenv("DEPTH")); if(getenv("KM2")) KM2=atoi(getenv("KM2")); if(getenv("BLK")) BLK=atoi(getenv("BLK"));
  for(int i=2;i<argc;i++){ char s[WMAX+8]; strcpy(s,argv[i]); char side=s[strlen(s)-1]; s[strlen(s)-2]=0; int blank=0; if(s[strlen(s)-1]=='$'){blank=1; s[strlen(s)-1]=0;} addnode(s,blank,side); }
  for(cur=0;cur<nn;cur++){
    char c[WMAX+8]; strcpy(c,nodes[cur]); int L=strlen(c); char side=c[L-1]; c[L-2]=0; int blank=0; L=strlen(c); if(L&&c[L-1]=='$'){blank=1;c[L-1]=0;L--;}
    if(L==0){ continue; }   /* empty region: neighbours meet */
    curLow=(side=='l'||side=='r'); if(curLow) side-=32;
    if(side=='L'){ run(c,blank,0,4,0); if(curLow) run(c,blank,0,0,0); } else run(c,blank,L-1,3,0);
    if(nn>MXN-10) break;
  }
  if(strchr(flags,'n')) for(int i=0;i<nn;i++) printf("node %d %s\n",i,nodes[i]);
  printf("SUMMARY coll=%ld splitM=%ld nodes=%d edges=%ld mergeL=%ld mergeR=%ld splitS=%ld splitP=%ld E0=%ld viol=%ld undet=%ld halts=%ld chainsteps=%ld toowide=%ld long/depth=%ld\n",nColl,splitM,nn,edges,merL,merR,splitS,splitP,e0s,viol,und,halts,chainst,toowide,loops);
  return 0;
}
