/* agIB_tile.c (agent IB, 2027-01-02): F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC.
 * The digit box: two cells c0 c1 (one aligned pair of an R-side token's counter).  The head enters it from the left (on c0) or
 * from the right (on c1) in some state and runs until it leaves it (onto the cell left of c0 or right of c1), halts (F reads 0)
 * or loops.  This is finite: 4 contents x 2 sides x 6 states.
 *
 *   agIB_tile box            the box table (one line per entry)
 *   agIB_tile rules          rule_check DIRECT rules for every leaving entry, with the two neighbour cells x, y concrete
 *                            (P S x | c0 c1 y  or  P S x c0 | c1 y) -> exactly the box run, ending on x or on y
 *   agIB_tile tiles FILE     checks every TILE line of FILE (written by ibgen.py, text only):
 *       TILE id bit kind | Lpre Lper | Rpre Rper      (records = event strings; an event is '<' or '>', a state, a cell)
 *     A record is the time-ordered list of crossings of one boundary: '>' = the head moves right across it (the state after
 *     the move and the cell it reads), '<' = it moves left across it.  The check: a box with content (bit,bit), whose left
 *     boundary sees L = Lpre Lper^m and whose right boundary sees R = Rpre Rper^m, is consistent with the box table:
 *     the first event is an entry from the right (the head comes from the front), every entry's cell equals the box cell,
 *     every exit matches the next event on that side, and both records are used up exactly when the head leaves for good.
 *     kind 1pt: m = 0 only.  kind m: m = 0..MMAX directly, and the lift: in the run at m = MMAX, at every moment when L has
 *     used exactly Lpre Lper^k (k = 0..MMAX), R has used exactly Rpre Rper^k and the box content and the phase are the same.
 *     Then the run for every m is the run for m = 0 with the period inserted m times (the future of the merge depends only on
 *     the content, the phase and the remaining records), so the tile holds for every m >= 0.
 * Every machine step is done here in C; the TILE lines are text made from agIB_seg output by ibgen.py.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WT[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
/* box run: cells c[0],c[1]; entry pos 0 (from left) or 1 (from right) in state s.
   returns 0 left exit, 1 right exit, 2 halt, 3 loop; *st exit state, *steps, c updated */
static int box(int c[2],int pos,int s,int*st,int*steps){ int n=0; int seen[2][2][2][6]; memset(seen,0,sizeof seen);
  for(;;){ if(seen[c[0]][c[1]][pos][s]) return 3; seen[c[0]][c[1]][pos][s]=1;
    int r=c[pos]; if(s==5&&r==0){ *steps=n; *st=s; return 2; }
    c[pos]=WT[s][r]; int np=pos+MV[s][r]; s=NX[s][r]; n++;
    if(np<0){ *st=s; *steps=n; return 0; } if(np>1){ *st=s; *steps=n; return 1; } pos=np; } }
static const char*SN="ABCDEF";
static long nrules=0;
static void print_rules(void){
  printf("# ---- agIB additions (agent IB, 2027-01-02): the digit box B<c0c1>_<side><state>_<x><y> (agIB_tile.c rules) ----\n");
  for(int cc=0;cc<4;cc++) for(int side=0;side<2;side++) for(int s=0;s<6;s++) for(int x=0;x<2;x++) for(int y=0;y<2;y++){
    int c[2]={cc>>1,cc&1}; int c0=c[0],c1=c[1],st,n; int e=box(c,side,s,&st,&n); if(e>1) continue;
    printf("RULE B%d%d_%c%c_%d%d DIRECT\n",c0,c1,side?'R':'L',SN[s],x,y);
    if(!side) printf("P %c %d | %d %d %d\n",SN[s],x,c0,c1,y); else printf("P %c %d %d | %d %d\n",SN[s],x,c0,c1,y);
    if(e==0) printf("Q %c | %d %d %d %d\n",SN[st],x,c[0],c[1],y); else printf("Q %c %d %d %d | %d\n",SN[st],x,c[0],c[1],y);
    printf("STEP %d\nEND\n",n); nrules++; }
  fprintf(stderr,"rules printed: %ld\n",nrules); }
static void print_box(void){ for(int cc=0;cc<4;cc++) for(int side=0;side<2;side++) for(int s=0;s<6;s++){ int c[2]={cc>>1,cc&1},st,n; int e=box(c,side,s,&st,&n);
  printf("BOX %d%d enter %s %c%d -> ",cc>>1,cc&1,side?"R":"L",SN[s],(cc>>(side?0:1))&1);
  if(e==2) printf("HALT after %d steps\n",n); else if(e==3) printf("LOOP\n"); else printf("exit %s in %c, content %d%d, %d steps\n",e?"R":"L",SN[st],c[0],c[1],n); } }
/* ---- tiles ---- */
#define ML 200000
typedef struct { char d[ML]; int s[ML]; int c[ML]; int n; } recd;   /* events: dir, state, cell */
static void parse_rec(recd*r,const char*pre,const char*per,int m){ r->n=0; for(int k=-1;k<m;k++){ const char*p = k<0?pre:per; if(!strcmp(p,"-")) continue;
    int L=strlen(p); if(L%3){ fprintf(stderr,"bad record %s\n",p); exit(2);} for(int i=0;i<L;i+=3){ if(r->n>=ML){ fprintf(stderr,"record too long\n"); exit(2);} r->d[r->n]=p[i]; r->s[r->n]=strchr(SN,p[i+1])-SN; r->c[r->n]=p[i+2]-'0'; r->n++; } } }
static int lenev(const char*p){ return strcmp(p,"-")?(int)strlen(p)/3:0; }
/* merge; if marks!=NULL record (R cursor, content, phase) each time the L cursor reaches marksL[k] */
typedef struct { int rc, c0, c1, ph; } mark;
static int merge(int bit,recd*L,recd*R,const int*markL,int nmark,mark*mk,char*why){
  int c[2]={bit,bit}; int iL=0,iR=0; int side=1; /* next entry comes from: 1 = right (R record), 0 = left */ int km=0;
  for(int k=0;k<nmark;k++) mk[k].rc=-1;
  while(km<nmark&&markL[km]==iL){ mk[km].rc=iR; mk[km].c0=c[0]; mk[km].c1=c[1]; mk[km].ph=side; km++; }
  for(;;){
    recd*E = side?R:L; int*ie = side?&iR:&iL;
    if(*ie>=E->n){ /* no more entries: head gone for good; both records must be used up */
      if(iL!=L->n||iR!=R->n){ sprintf(why,"records not used up (L %d/%d R %d/%d)",iL,L->n,iR,R->n); return 0; } return 1; }
    int want = side?'<':'>'; if(E->d[*ie]!=want){ sprintf(why,"expected an entry %c at %s[%d]",want,side?"R":"L",*ie); return 0; }
    int pos = side?1:0; if(E->c[*ie]!=c[pos]){ sprintf(why,"entry cell mismatch at %s[%d]",side?"R":"L",*ie); return 0; }
    int s=E->s[*ie]; (*ie)++;
    if(!side) while(km<nmark&&markL[km]==iL){ mk[km].rc=iR; mk[km].c0=c[0]; mk[km].c1=c[1]; mk[km].ph=2; km++; }
    int st,n; int e=box(c,pos,s,&st,&n);
    if(e==2){ sprintf(why,"HALT in the box"); return -1; } if(e==3){ sprintf(why,"LOOP in the box"); return 0; }
    recd*X = e?R:L; int*ix = e?&iR:&iL; int wx = e?'>':'<';
    if(*ix>=X->n||X->d[*ix]!=wx||X->s[*ix]!=st){ sprintf(why,"exit %c%c does not match %s[%d]",wx,SN[st],e?"R":"L",*ix); return 0; }
    (*ix)++; if(!e) while(km<nmark&&markL[km]==iL){ mk[km].rc=iR; mk[km].c0=c[0]; mk[km].c1=c[1]; mk[km].ph=0; km++; }
    side = e; /* the next entry comes from the side the head left to */
  } }
static recd RL_,RR_;
static void check_tiles(const char*fn,int MMAX){ FILE*f=fopen(fn,"r"); if(!f){ printf("no file\n"); exit(2);} char line[400000]; long ok=0,bad=0,halt=0;
  while(fgets(line,sizeof line,f)){ if(strncmp(line,"TILE ",5)) continue; char*h=strchr(line,'#'); if(h) *h=0;
    int id,bit; char kind[8],Lp[150000],Lq[150000],Rp[150000],Rq[150000]; if(sscanf(line,"TILE %d %d %7s | %s %s | %s %s",&id,&bit,kind,Lp,Lq,Rp,Rq)!=7){ printf("bad line\n"); exit(2);}
    char why[200]=""; int res=1; int mm = strcmp(kind,"m")?0:MMAX;
    for(int m=0;m<=mm&&res==1;m++){ parse_rec(&RL_,Lp,Lq,m); parse_rec(&RR_,Rp,Rq,m); res=merge(bit,&RL_,&RR_,NULL,0,NULL,why); if(res!=1){ char t[240]; snprintf(t,sizeof t,"m=%d: %s",m,why); strcpy(why,t); } }
    if(res==1&&mm>0){ /* lift */ int markL[64],nm=mm+1; mark mk[64]; for(int k=0;k<=mm;k++) markL[k]=lenev(Lp)+k*lenev(Lq);
      parse_rec(&RL_,Lp,Lq,mm); parse_rec(&RR_,Rp,Rq,mm); merge(bit,&RL_,&RR_,markL,nm,mk,why);
      for(int k=0;k<=mm;k++){ if(mk[k].rc!=lenev(Rp)+k*lenev(Rq)){ res=0; sprintf(why,"lift: at L mark %d the R cursor is %d, not %d",k,mk[k].rc,lenev(Rp)+k*lenev(Rq)); break; }
        if(k&&(mk[k].c0!=mk[k-1].c0||mk[k].c1!=mk[k-1].c1||mk[k].ph!=mk[k-1].ph)){ res=0; sprintf(why,"lift: state at mark %d differs",k); break; } } }
    if(res==1){ ok++; printf("TILE %d OK (%s)\n",id,kind); } else if(res<0){ halt++; printf("TILE %d HALT %s\n",id,why); } else { bad++; printf("TILE %d FAIL %s\n",id,why); } }
  printf("TILES OK %ld FAIL %ld HALT %ld\n",ok,bad,halt); fclose(f); }
int main(int argc,char**argv){ if(argc<2){ fprintf(stderr,"usage: box | rules | tiles FILE [MMAX]\n"); return 2; }
  if(!strcmp(argv[1],"box")) print_box(); else if(!strcmp(argv[1],"rules")) print_rules(); else if(!strcmp(argv[1],"tiles")&&argc>2) check_tiles(argv[2],argc>3?atoi(argv[3]):6); else return 2; return 0; }
