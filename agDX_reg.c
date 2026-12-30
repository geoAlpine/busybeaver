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
const char*LW[8]={"0101","0111","010111","011111","01011111","01111111","0101111111","0111111111"};
const char*RN[15]={"1011","101100","101111","10110000","10110011","10111100","10111111",
 "1011000000","1011000011","1011001100","1011001111","1011110000","1011110011","1011111100","1011111111"};
#define MXN 3000
#define WMAX 160
int KMIN=1, NRN=15; char *nodes[MXN]; int nn=0; char flags[32];
long halts=0,viol=0,und=0,merL=0,merR=0,edges=0,toowide=0,loops=0,e0s=0,chainst=0,splitS=0,splitP=0;
int lookup(const char*s){ for(int i=0;i<nn;i++) if(!strcmp(nodes[i],s)) return i; return -1; }
int addnode(char*c,int blank,char side){
  char buf[WMAX+8]; int n=strlen(c);
  if(side=='L'&&strchr(flags,'S')&&!blank){ int again=1; while(again){ again=0; for(int k=7;k>=0;k--){ int l=strlen(LW[k]); if(n-l>=KMIN&&!strncmp(c+n-l,LW[k],l)){ n-=l; c[n]=0; splitS++; again=1; break; } } } }
  if(side=='R'&&strchr(flags,'P')){ int again=1; while(again){ again=0; for(int k=14;k>=0;k--){ int l=strlen(RN[k]); if(n>l&&!strncmp(c,RN[k],l)){ memmove(c,c+l,n-l+1); n-=l; splitP++; again=1; break; } } } }
  sprintf(buf,"%s%s:%c",c,blank?"$":"",side);
  int i=lookup(buf); if(i>=0) return i; if(nn>=MXN){printf("TOO MANY NODES\n"); for(int j=0;j<60;j++) printf("node %d %s\n",j,nodes[j]); exit(1);} nodes[nn]=strdup(buf); return nn++; }
int cur;  /* node being expanded */
void run(char*c0,int blank,int h,int st,int depth){
  char c[WMAX+8]; strcpy(c,c0); int n=strlen(c); long t=0;
  for(;;){
    if(h<0){ if(st==3){ int to=addnode(c,blank,'L'); edges++; if(strchr(flags,'v')) printf("edge %d -> %d (exitL D)\n",cur,to); return; }
      merL++; if(strchr(flags,'m')) printf("MERGEL node %d %s st=%c\n",cur,nodes[cur],"ABCDEF"[st]); if(depth>6){ printf("MERGE DEPTH node %d\n",cur); loops++; return; }
      for(int k=0;k<NRN;k++){ char d[WMAX+8]; int l=strlen(RN[k]); if(n+l>WMAX){toowide++; return;} sprintf(d,"%s%s",RN[k],c); run(d,blank,l-1,st,depth+1); } return; }
    if(h>=n){ if(blank){ c[n]='0'; c[n+1]=0; n++; if(n>WMAX){ toowide++; printf("TOO WIDE node %d\n",cur); return; } }
      else { if(st==4){ int to=addnode(c,0,'R'); edges++; if(strchr(flags,'v')) printf("edge %d -> %d (exitR E)\n",cur,to); return; }
        merR++; if(strchr(flags,'m')) printf("MERGER node %d %s st=%c\n",cur,nodes[cur],"ABCDEF"[st]); if(depth>6){ printf("MERGE DEPTH node %d\n",cur); loops++; return; }
        for(int k=0;k<8;k++){ char d[WMAX+8]; int l=strlen(LW[k]); if(n+l>WMAX){toowide++; return;} sprintf(d,"%s%s",c,LW[k]); run(d,0,h,st,depth+1); } return; } }
    int r=c[h]-'0';
    if(st==5&&r==0){ halts++; printf("HALT node %d\n",cur); return; }
    if((st==2&&r==0)||st==5) chainst++;
    if(st==4&&r==0){ e0s++; char rs[7]; int known=1;
      for(int i=1;i<=6;i++){ int y=h+i; char ch; if(y<n) ch=c[y]; else if(blank) ch='0'; else if(y==n) ch='0'; else if(y==n+1) ch='1'; else {ch='?'; known=0;} rs[i-1]=ch; } rs[6]=0;
      int is = known&&rs[0]=='1'&&rs[1]=='1'&&rs[2]=='0'&&rs[3]=='1'&&rs[5]=='0';
      int could = rs[0]!='0'&&rs[1]!='0'&&rs[2]!='1'&&rs[3]!='0'&&rs[5]!='1';
      if(is){viol++; printf("VIOL node %d %s E0@%d [%s]\n",cur,nodes[cur],h,rs);} else if(could){und++; printf("UNDET node %d %s E0@%d [%s]\n",cur,nodes[cur],h,rs);} }
    c[h]='0'+Wr[st][r]; h+=Mv[st][r]; st=Nx[st][r]; t++;
    if(t>2000000){ loops++; printf("LONG node %d\n",cur); return; }
  }
}
int main(int argc,char**argv){
  strcpy(flags,argv[1]); if(getenv("KMIN")) KMIN=atoi(getenv("KMIN")); if(getenv("NRN")) NRN=atoi(getenv("NRN"));
  for(int i=2;i<argc;i++){ char s[WMAX+8]; strcpy(s,argv[i]); char side=s[strlen(s)-1]; s[strlen(s)-2]=0; int blank=0; if(s[strlen(s)-1]=='$'){blank=1; s[strlen(s)-1]=0;} addnode(s,blank,side); }
  for(cur=0;cur<nn;cur++){
    char c[WMAX+8]; strcpy(c,nodes[cur]); int L=strlen(c); char side=c[L-1]; c[L-2]=0; int blank=0; L=strlen(c); if(L&&c[L-1]=='$'){blank=1;c[L-1]=0;L--;}
    if(L==0){ continue; }   /* empty region: neighbours meet */
    if(side=='L') run(c,blank,0,4,0); else run(c,blank,L-1,3,0);
    if(nn>MXN-10) break;
  }
  if(strchr(flags,'n')) for(int i=0;i<nn;i++) printf("node %d %s\n",i,nodes[i]);
  printf("SUMMARY nodes=%d edges=%ld mergeL=%ld mergeR=%ld splitS=%ld splitP=%ld E0=%ld viol=%ld undet=%ld halts=%ld chainsteps=%ld toowide=%ld long/depth=%ld\n",nn,edges,merL,merR,splitS,splitP,e0s,viol,und,halts,chainst,toowide,loops);
  return 0;
}
