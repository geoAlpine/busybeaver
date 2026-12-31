/* agED_tclos.c (agent ED; derived from agEB_clos.c): for every tail start s in {0,1}^6, which E0 near a region's right end
   would match 1101?0 if the tail were the right neighbour. Prints per bad s the (offset n-h, known region cells). Original header:
   agEB_clos.c (agent EB): independent exhaustive closure check of the AGDZ node set (my own code, not agDZ_reg).
   For every node and every entry the semantics allows (L/l: E at cell 0, l also A; R/r: D at the last cell),
   run F06 exactly; on a left exit in non-D (upper only) prepend each of the 15 R-nodes, on a right exit in A
   append each of the 8 L-words AND take the collision branch; cap merges at DEPTH. Every region piece after the
   split must be in the set. E0: H' check with cells beyond the right end taken from every right-neighbour start
   (8 L-words, every lower side-l node), unknown cells as wildcards.  Usage: ebclos NODESET DEPTH */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static const char*LWs[8]={"0101","0111","010111","011111","01011111","01111111","0101111111","0111111111"};
static const char*RNs[15]={"1011","101100","101111","10110000","10110011","10111100","10111111",
 "1011000000","1011000011","1011001100","1011001111","1011110000","1011110011","1011111100","1011111111"};
#define HS (1<<16)
static char *hs[HS];
static unsigned hf(const char*s){unsigned x=2166136261u;while(*s){x^=(unsigned char)*s++;x*=16777619u;}return x&(HS-1);}
static int inset(const char*s){unsigned x=hf(s);while(hs[x]){if(!strcmp(hs[x],s))return 1;x=(x+1)&(HS-1);}return 0;}
static void add(const char*s){unsigned x=hf(s);while(hs[x]){if(!strcmp(hs[x],s))return;x=(x+1)&(HS-1);}hs[x]=strdup(s);}
static char*N[20000]; static int nn; static char NB[20000][8]; static int nnb; int DEPTH;
long bad[64]; char*KEY[4096]; long KC[4096]; unsigned long long KS[4096]; char*KEX[4096]; int nk=0;
static void addkey(const char*k,int s,const char*nd){ for(int i=0;i<nk;i++) if(!strcmp(KEY[i],k)){ KC[i]++; KS[i]|=1ULL<<s; return; } KEY[nk]=strdup(k); KC[nk]=1; KS[nk]=1ULL<<s; KEX[nk]=strdup(nd); nk++; }
long notin=0,lowL=0,nonA=0,viol=0,und=0,halt=0,chain=0,cap=0,edges=0,E0=0,upL=0,coll=0;
static int tokw(const char*c,int p,int n,int side){
  if(side=='R'){ for(int k=14;k>=0;k--){int l=strlen(RNs[k]); if(p+l<=n&&!strncmp(c+p,RNs[k],l)) return l;} }
  else { for(int k=7;k>=0;k--){int l=strlen(LWs[k]); if(p+l<=n&&!strncmp(c+p,LWs[k],l)) return l;} } return 0; }
static void chk(const char*c,int n,int side,int low){ char b[400]; memcpy(b,c,n); b[n]=':'; b[n+1]=low?side+32:side; b[n+2]=0; if(!inset(b)){ notin++; if(notin<10) printf("NOTIN %s\n",b);} }
static void pieces(const char*c,int n,int side,int low,int domid){
  if(domid){ for(int p=5;p<n;p++){ int q=p,cnt=0,w; while(q<n&&(w=tokw(c,q,n,side))&&q+w<=n-5){q+=w;cnt++;}
      if(cnt>=1&&n-q>=5){ pieces(c,p,side,low,1); pieces(c+q,n-q,side,1,0); return; } } }
  int m=n; if(side=='L'){ int again=1; while(again){ again=0; for(int k=7;k>=0;k--){int l=strlen(LWs[k]); if(m-l>=7&&!strncmp(c+m-l,LWs[k],l)){ m-=l; again=1; break; } } } }
  chk(c,m,side,low); }
static void run(char*c0,int n,int h,int st,int low,int d,int cur){
  char c[400]; memcpy(c,c0,n); c[n]=0;
  for(long t=0;t<5000000;t++){
    if(h<0){ if(st==3){ edges++; pieces(c,n,'L',low,1); return; }
      if(low){ lowL++; printf("LOWER LEFT EXIT %c node %s\n","ABCDEF"[st],N[cur]); return; }
      upL++; if(d>=DEPTH){ cap++; return; }
      for(int k=0;k<15;k++){ char e[400]; int l=strlen(RNs[k]); memcpy(e,RNs[k],l); memcpy(e+l,c,n); run(e,n+l,l-1,st,low,d+1,cur); } return; }
    if(h>=n){ if(st==4){ edges++; pieces(c,n,'R',low,1); return; }
      if(st!=0){ nonA++; printf("RIGHT EXIT %c node %s\n","ABCDEF"[st],N[cur]); }
      coll++; edges++; pieces(c,n,'R',low,1);
      if(d>=DEPTH){ cap++; return; }
      for(int k=0;k<8;k++){ char e[400]; int l=strlen(LWs[k]); memcpy(e,c,n); memcpy(e+n,LWs[k],l); run(e,n+l,h,st,low,d+1,cur); } return; }
    int r=c[h]-'0';
    if(st==5&&r==0){ halt++; return; }
    if((st==2&&r==0)||(st==5&&r==1)) chain++;
    if(st==4&&r==0&&h+6>=n){ for(int s=0;s<64;s++){ char w[6]; for(int i=1;i<=6;i++){ int y=h+i; w[i-1]= y<n? c[y] : '0'+((s>>(5-(y-n)))&1); }
        if(w[0]=='1'&&w[1]=='1'&&w[2]=='0'&&w[3]=='1'&&w[5]=='0'){ bad[s]++; char key[16]; int o=n-h; sprintf(key,"%d:",o); int q=strlen(key); for(int y=h+1;y<n;y++) key[q++]=c[y]; key[q]=0; addkey(key,s,N[cur]); if(o==5&&s==0) printf("K2NODE %s n=%d d=%d window=%.*s st0\n",N[cur],n,d,n,c); } } }
    if(st==4&&r==0){ E0++; int anyis=0,anyc=0; int nb = (h+6>=n)? nnb : 1;
      for(int q=0;q<nb;q++){ char w[6]; int kn=1; for(int i=1;i<=6;i++){ int y=h+i; char ch; if(y<n) ch=c[y]; else { int j=y-n; ch= j<(int)strlen(NB[q])?NB[q][j]:'?'; } w[i-1]=ch; if(ch=='?') kn=0; }
        int m0=(w[0]!='0')&&(w[1]!='0')&&(w[2]!='1')&&(w[3]!='0')&&(w[5]!='1'); if(m0){ if(kn) anyis=1; else anyc=1; } }
      if(anyis){ viol++; printf("VIOL %s\n",N[cur]); } else if(anyc){ und++; printf("UNDET %s\n",N[cur]); } }
    c[h]='0'+Wr[st][r]; h+=Mv[st][r]; st=Nx[st][r]; }
  printf("LONG %s\n",N[cur]); }
int main(int argc,char**argv){ FILE*f=fopen(argv[1],"r"); char line[600]; DEPTH=atoi(argv[2]);
  for(int k=0;k<8;k++) strcpy(NB[nnb++],LWs[k]);
  while(fscanf(f,"%599s",line)==1){ add(line); N[nn++]=strdup(line); int L=strlen(line); if(line[L-1]=='l'){ char p[8]; int m=L-2<6?L-2:6; memcpy(p,line,m); p[m]=0; strcpy(NB[nnb++],p);} }
  for(int i=0;i<nn;i++){ char c[400]; int L=strlen(N[i]); char sd=N[i][L-1]; int n=L-2; memcpy(c,N[i],n); c[n]=0; int low=(sd=='l'||sd=='r');
    if(sd=='L'||sd=='l'){ run(c,n,0,4,low,0,i); if(low) run(c,n,0,0,low,0,i); } else run(c,n,n-1,3,low,0,i); }
  for(int s=0;s<64;s++) if(bad[s]){ printf("BADTAIL "); for(int j=5;j>=0;j--) putchar('0'+((s>>j)&1)); printf(" %ld\n",bad[s]); }
  for(int i=0;i<nk;i++){ printf("KEY off:regioncells %s count=%ld example=%s tails:",KEY[i],KC[i],KEX[i]); for(int s=0;s<64;s++) if(KS[i]>>s&1){ putchar(' '); for(int j=5;j>=0;j--) putchar('0'+((s>>j)&1)); } printf("\n"); }
  printf("SUMMARY nodes=%d DEPTH=%d edges=%ld notin=%ld lowerLeftNonD=%ld rightExitNotEorA=%ld upperLeftMerges=%ld coll=%ld E0=%ld viol=%ld undet=%ld halts=%ld chain=%ld capHits=%ld\n",nn,DEPTH,edges,notin,lowL,nonA,upL,coll,E0,viol,und,halt,chain,cap);
  return 0; }
