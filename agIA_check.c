/* agIA_check.c (agent IA, 2027-01-02): independent re-checker of an agIA_cert certificate for #13.
 * Different code path from agIA_cert.c:
 *   - state = (kappa, depth) of each known gap relative to a moving epoch Ec (lazy R: kappa -= 2^(d+1) per epoch, AGFD 1.1 / FI-2),
 *     not absolute closing times;
 *   - event maps in AGFD's kappa form (§1.3 C0, §1.4 A, §1.2 T), not AGGF's K form;
 *   - closing margins from AGFD §1.5's charge formulas (Delta), compared with the k values the certificate states;
 *   - D_FA clauses from k = kappa + 2 F_i(x), with x/2^i written from the event's position inside its epoch.
 * It replays the abstraction (block, ghost, pessimistic EAT, escapes) and requires every certificate line to be exactly
 * the line it predicts. usage: agIA_check DUMPFILE CERTFILE [N]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef __int128 L;
#define MAXN 200
static L kap[MAXN]; static int nk; static L kG; static long Ec; static int N;
static L P2(int e){ return ((L)1)<<e; }
static L pr(const char*s){ L v=0; int neg=0; if(*s=='-'){neg=1;s++;} while(*s>='0'&&*s<='9'){ v=v*10+(*s-'0'); s++; } return neg?-v:v; }
static L fl(L a,L b){ L q=a/b; if((a%b!=0)&&((a<0)!=(b<0))) q--; return q; }
static void die(const char*m,long n){ printf("CHECK FAIL at certificate event %ld: %s\n",n,m); exit(1); }
static L kat(int d,long E){ return kap[d]-P2(d+1)*(L)(E-Ec); }      /* kappa of depth d at epoch E */
static void advance(long E){ if(E<Ec) die("epoch goes back",-1); for(int d=0;d<nk;d++) kap[d]=kat(d,E); kG-=P2(nk+1)*(L)(E-Ec); Ec=E; }
/* event time of depth d (d < nk) or the ghost (d = nk, value kv): first epoch E >= Ec with kappa <= 0; position f = -kappa / 2^(d+1) = E - t */
static void etime(L kv,int d,long*E,L*fnum){ long e=Ec; if(kv>0){ L q=(kv+P2(d+1)-1)/P2(d+1); e=Ec+(long)q; kv-=q*P2(d+1); } *E=e; *fnum=-kv; /* f = fnum/2^(d+1) */ }
/* compare times (E1, f1/2^(a+1)) and (E2, f2/2^(b+1)): t = E - f. returns -1 if first earlier */
static int tcmp(long E1,L f1,int a,long E2,L f2,int b){ if(E1!=E2) return E1<E2?-1:1; L x=f1*P2(b+1), y=f2*P2(a+1); /* larger f = earlier */ if(x==y) return 0; return x>y?-1:1; }
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"r"); if(!f) return 1; char line[1<<16]; long E0=0; L kin[MAXN+1]; int nin=0;
  while(fgets(line,sizeof line,f)){ if(!strncmp(line,"DUMP",4)){ char*p=strstr(line,"E="); E0=atol(p+2); p=strstr(line," N="); N=atoi(p+3); }
    else if(!strncmp(line,"DG ",3)){ int d; char ks[512]; sscanf(line+3,"%d %511s",&d,ks); kin[nin++]=pr(ks); } }
  fclose(f); if(argc>3) N=atoi(argv[3]);
  for(int d=0;d<N;d++) kap[d]=kin[d]; nk=N; kG=kin[N]; Ec=E0;
  FILE*c=fopen(argv[2],"r"); if(!c) return 1;
  long n=0, nEV=0, nLT=0, nEAT=0, nST=0, ncert=0, nunv=0, nviol=0; int ended=0;
  while(fgets(line,sizeof line,c)){
    if(!strncmp(line,"CERT13",6)||!strncmp(line,"INIT",4)||!strncmp(line,"ESCSTATE",8)||!strncmp(line,"VIOLSTATE",9)||!strncmp(line,"FINALSTATE",10)||!strncmp(line,"SUMMARY",7)) continue;
    if(!strncmp(line,"ST ",3)){ long Es=atol(strstr(line,"E=")+2); int nks=atoi(strstr(line,"nk=")+3); if(nks!=nk) die("ST nk",n);
      char*p=strstr(line,"nk=")+3; while(*p&&*p!=' ') p++; for(int d=0;d<nk;d++){ while(*p==' ') p++; L v=pr(p); if(v!=kat(d,Es)) die("ST value",n); while(*p&&*p!=' '&&*p!='\n') p++; } nST++; continue; }
    /* own prediction of the next line */
    int db=-1, tie=0;
    /* recompute properly with explicit scale: (E, f) with f scaled to 2^(MAXD) */
    int MD=nk+3; long bE=0; L bF=0; int bkind=-1;
    for(int d=0; d<nk; d++){ long E; L fn; etime(kap[d],d,&E,&fn); L F; int kind;
      if(d==0){ if(fn==0){ F=P2(MD-2); kind=1; } else if(fn==1){ F=P2(MD-1); kind=2; } else die("depth0",n); }
      else { F=fn*P2(MD-d-1); kind=0; }
      if(db<0 || E<bE || (E==bE && F>bF)){ bE=E; bF=F; db=d; tie=0; bkind=kind; } else if(E==bE && F==bF) tie=1; }
    long gE; L gfn; etime(kG,nk,&gE,&gfn); L gF; int gsh=MD-nk-1; if(gsh>=0) gF=gfn*P2(gsh); else gF=gfn/P2(-gsh); /* ghost depth nk < MD */
    int eat = (nk>0) && (gE<bE || (gE==bE && gF>=bF));
    if(!strncmp(line,"EAT",3)){ if(!eat) die("EAT not predicted",n); int d=atoi(strstr(line,"depth=")+6); if(d!=nk-1) die("EAT depth",n);
      kG=kap[nk-1]; nk--; nEAT++; n++; continue; }
    if(!strncmp(line,"END",3)){
      if(strstr(line,"EXHAUSTED")){ if(nk!=0) die("EXHAUSTED but gaps remain",n); }
      else if(strstr(line,"HORIZON")||strstr(line,"MAXEV")){ if(eat) die("END but an EAT is due",n); }
      else if(strstr(line,"ESCAPE")){ if(eat) die("ESCAPE but an EAT is due",n);
        int own=0; if(tie) own=1; else if(bkind==2) own=2; else if(bkind==0){ if(bF==0) own=3; else if(bF==P2(MD-1)) own=4; else { int ph=bF>P2(MD-1); L k=-(bF/P2(MD-db-1)); if(k&1){ if(db<2-ph) own=5; } else { L h=-k/2; int v=0; while(((h>>v)&1)==0) v++; if(db-2-v<1-ph) own=6; } } }
        if(!own) die("ESCAPE not predicted",n);
        printf("escape confirmed (kind %d) at epoch %ld depth %d\n",own,bE,db); }
      ended=1; break; }
    if(eat) die("line given but an EAT is due",n);
    if(tie) die("line given but a tie is due",n);
    advance(bE);
    int ph = (bkind==1)?0:(bF>P2(MD-1));
    /* position of the event in the epoch: f = bF / 2^MD ; x/2^i for depth d is f*2^(d+1) = bF / 2^(MD-d-1) */
    /* list: transient top (ph=1) then depths 0..nk-1 */
    int m=0; L kk[MAXN+2], kp[MAXN+2]; int bt1[MAXN+2];
    if(ph==1){ kp[m]=0; L num=bF, den=P2(MD-(-1)-1); kk[m]=0+2*fl(num+den,2*den); bt1[m]=(int)(fl(num,den)&1); m++; }
    for(int d=0; d<nk; d++){ L den=P2(MD-d-1); kp[m]=kap[d]; kk[m]=kap[d]+2*fl(bF+den,2*den); bt1[m]=(int)(fl(bF,den)&1); m++; }
    int exempt=(m>=2 && bt1[1]==1 && kp[0]==0); int st=0;
    for(int a=0;a<m;a++){ if(kk[a]>1) continue; int top=(a==0);
      if(a+1<m){ if(kk[a+1]<2 && !(top&&exempt)) st=2; } else if(st<1) st=1;
      if(!top){ if(kk[a-1]<2 && !(a-1==0&&exempt)) st=2; }
      if(kk[a]==0 && !top && bt1[a]==1) st=2; }
    const char*sts= st==0?"CERT":st==1?"UNVER":"VIOL";
    if(!strncmp(line,"LT",2)){ if(bkind!=1) die("LT not predicted",n); if(atol(strstr(line,"E=")+2)!=bE) die("LT epoch",n); if(!strstr(line,sts)) die("LT status",n);
      for(int d=1; d<nk; d++) kap[d-1]=kap[d]; nk--; /* kappa unchanged, depth -1 (AGFD 1.2 + renormalisation) */
      if(st==2) nviol++; nLT++; n++; continue; }
    if(strncmp(line,"EV",2)) die("unknown line",n);
    if(bkind!=0) die("EV not predicted",n);
    int i=db; L kc=kap[i]; int isA=(int)(kc&1);
    if(atol(strstr(line,"E=")+2)!=bE) die("EV epoch",n);
    if(atoi(strstr(line,"depth=")+6)!=i) die("EV depth",n);
    if(!strstr(line,isA?"type=A":"type=C0")) die("EV type",n);
    if(pr(strstr(line,"kappa=")+6)!=kc) die("EV kappa",n);
    if(!strstr(line,sts)) die("EV status",n);
    /* margins from charges (AGFD §1.5): below = Delta_i = kappa_{below} - 2 kappa_c; above from Delta_{i+1} = kappa_c - 2 kappa_above */
    L Dab=kc-2*kap[i-1]; L above;
    if(isA){ L q=(-kc-1)/2; above=-(Dab+1)/2+(q&1); } else { L h=-kc/2; above=-Dab/2+(h&1); }
    char*pa=strstr(line,"ka=")+3; if(pr(pa)!=above) die("EV k_above vs charge formula",n);
    char*pb=strstr(line,"kb=")+3;
    if(i+1<nk){ L below=kap[i+1]-2*kc; if(*pb=='?'||pr(pb)!=below) die("EV k_below vs charge formula",n); } else if(*pb!='?') die("EV k_below should be unknown",n);
    if(st==0) ncert++; else if(st==1) nunv++; else nviol++;
    if(isA){ L q=(-kc-1)/2;
      if(i+1<nk){ L merged=kap[i+1]-2*kc+kap[i-1]; L nkp[MAXN]; int n2=0; for(int d=0; d<=i-2; d++) nkp[n2++]=kap[d]; nkp[n2++]=merged;
        for(int d=i+2; d<nk; d++) nkp[n2++]=kap[d]+P2(d-i-1)*(3*q+1); for(int d=0;d<n2;d++) kap[d]=nkp[d]; nk=n2; kG=kG+P2(nk+2-i-1)*(3*q+1); }
      else { kG=kap[i-1]; nk=i-1; } }
    else { for(int d=i+2; d<nk; d++) kap[d]+=P2(d-i);
      if(i+1<nk){ kap[i+1]+=1; kG+=P2(nk-i); } else kG+=1;
      kap[i]=kc+3; kap[i-1]+=1; }
    nEV++; n++;
  }
  if(!ended){ printf("CHECK FAIL: no END line\n"); return 1; }
  printf("CHECK OK: %ld lines replayed (EV %ld: CERT %ld, UNVER %ld, VIOL %ld; LT %ld; EAT %ld; ST %ld), final nk=%d\n",n,nEV,ncert,nunv,nviol,nLT,nEAT,nST,nk);
  return nviol?2:0;
}
