#!/usr/bin/env python3
"""agIG_patch.py (agent IG, 2027-01-02): text patch only.  Reads agIB_seg.c, writes a copy with a read-only (RB) tracer:
at every crossing of z0 in an h = 010 eat it classifies the tape right of z0 (F1(m) = 1^(2m+3) 0, F2(m) = 1 0 1^(2m+1) 0)
and checks the transition table of AGIG §2.  No machine step is added or changed.
usage: python3 agIG_patch.py agIB_seg.c > out.c   (env RBT=1 at run time prints cumulative RBT summary lines every 200 eats and at the end; take the last)"""
import sys
s = open(sys.argv[1]).read()
hook_decl = r'''
/* ---- IG (RB) tracer, print only ---- */
static int rb_on=0, rb_z0=0, rb_pend=-1, rb_pcls=0, rb_pm=0, rb_first=0; static long rb_n[8], rb_bad[8], rb_minmarg=1L<<40; static long rb_tr[3][6][3];
static int rb_cls(int y,int*mm,long*end){ int L1=0; while(tp[y+L1]==1&&L1<100000) L1++;
  if(L1>=3&&(L1&1)&&tp[y+L1]==0){ *mm=(L1-3)/2; *end=y+L1; return 1; }
  if(L1==1&&tp[y+1]==0){ int L2=0; while(tp[y+2+L2]==1&&L2<100000) L2++; if((L2&1)&&tp[y+2+L2]==0){ *mm=(L2-1)/2; *end=y+2+L2; return 2; } }
  *mm=-1; *end=y; return 0; }
static void rb_report(void);
static int rb_rho(int x){ return x==SE?SA: x==SC?SA: x==SB?SD: -1; }
static void rb_fail(int why){ rb_bad[why]++; if(rb_bad[why]<=5) printf("RBBAD why=%d z0=%d hi=%d\n",why,rb_z0,hi); }
static void rb_cross(int ph,int nh){ if(!rb_on) return; int mm; long end;
  if(ph==rb_z0-1&&nh==rb_z0){ /* entry */
    rb_n[0]++; if(rb_pend>=0) rb_fail(0); if(tp[rb_z0]!=1) rb_fail(1);
    rb_pcls=rb_cls(rb_z0,&rb_pm,&end); if(!rb_pcls) rb_fail(2); if(hi-end<rb_minmarg) rb_minmarg=hi-end; rb_pend=S; }
  else if(ph==rb_z0&&nh==rb_z0-1){ /* exit */
    int c=rb_cls(rb_z0,&mm,&end); if(c&&hi-end<rb_minmarg) rb_minmarg=hi-end;
    if(rb_first){ rb_first=0; rb_n[1]++; if(S!=SD||c!=1||mm!=0) rb_fail(3); return; }
    if(rb_pend<0){ rb_fail(4); return; }
    rb_n[2]++; if(S!=rb_rho(rb_pend)) rb_fail(5);
    int X=rb_pend; int xi= X==SB?0: X==SC?1: 2; rb_tr[rb_pcls][c][xi]++;
    int ok=0; if(rb_pcls==1) ok = (X==SC) ? (c==2&&mm==rb_pm) : (c==1&&mm==rb_pm);
    else if(rb_pcls==2) ok = (X==SC) ? (c==1&&mm==rb_pm) : (c==2);
    if(!ok) rb_fail(6); rb_pend=-1; } }
static void rb_report(void){ if(getenv("RBT")) { printf("RBT eats=%ld first=%ld entries=%ld answered=%ld minmargin=%ld bad=%ld,%ld,%ld,%ld,%ld,%ld,%ld\n",rb_n[3],rb_n[1],rb_n[0],rb_n[2],rb_minmarg,rb_bad[0],rb_bad[1],rb_bad[2],rb_bad[3],rb_bad[4],rb_bad[5],rb_bad[6]);
  const char*CN[3]={"?","F1","F2"}; const char*XN[3]={"B","C","E"}; for(int a=0;a<3;a++) for(int b=0;b<3;b++) for(int x=0;x<3;x++) if(rb_tr[a][b][x]) printf("RBT %s >%s -> %s : %ld\n",CN[a],XN[x],CN[b],rb_tr[a][b][x]); } }
'''
a = "static void ib_start(void){"
assert s.count(a) == 1
s = s.replace(a, hook_decl + a, 1)
# start of an eat: after ib_start's IBD setup
b = "for(int i=0;i<ib_dn;i++) ibr_reset(&ib_dr[i]); } }"
assert s.count(b) == 1
s = s.replace(b, "for(int i=0;i<ib_dn;i++) ibr_reset(&ib_dr[i]); }\n  rb_on=0; if(rb_pend>=0) rb_fail(7); rb_pend=-1; if(fs_kind==1&&m>=1&&fq_h==2&&ib_dn>=2&&getenv(\"RBT\")){ rb_on=1; rb_z0=ib_dx[ib_dn-2]; rb_first=1; rb_n[3]++; if(rb_z0!=z) rb_fail(7); if(rb_n[3]%200==0){ rb_report(); fflush(stdout); } } }", 1)
c = "static void ib_cross(int ph,int nh){ if(ib_on<=0) return;"
assert s.count(c) == 1
s = s.replace(c, "static void rb_cross(int ph,int nh);\n" + c + " rb_cross(ph,nh);", 1)
d = "static void ib_report(void){ if(ib_on<=0) return;"
assert s.count(d) == 1
s = s.replace(d, "static void rb_report(void);\n" + d + " rb_report();", 1)
# the eat ends at the contract return: stop tracking at ib_end
e = "static void ib_end(const char*w){ if(ib_on<=0) return;"
assert s.count(e) == 1
s = s.replace(e, e + " if(rb_on){ if(rb_pend>=0) rb_fail(7); rb_on=0; rb_pend=-1; }", 1)
sys.stdout.write(s)
