#!/usr/bin/env python3
"""agIK_patch.py (agent IK, 2027-01-02): text patch only.  Reads the output of agIG_patch.py (the (RB) tracer on agIB_seg.c)
and adds print-only IK checks at every z0 crossing of an h = 010 eat.  No machine step is added or changed.
usage: python3 agIG_patch.py agIB_seg.c | python3 agIK_patch.py - > out.c   (env RBT=1; the IKT lines follow the RBT lines)
Checks (AGIK §4): at each entry, with b = b_a the right-end edge (FR tracker, k = calls so far) and o the L-word start:
  o < b, [o,b) a block word, aligned (FU-1 parity), c(b) = 0, CT(o) (first token complete), FB(o);
  F2[m>=1] + B/E ends as IK_F2BL/EL (F2[0], new o = z0+3, first block 0 1^(2m-1) ending at the old o);
  F2[0] + B/E ends as IK_F2B0/BX (F2[(s+1)/2], new o = o+s+1, s = first run at o)."""
import sys
s = (sys.stdin if sys.argv[1] == '-' else open(sys.argv[1])).read()
decl = r'''
/* ---- IK tracer, print only ---- */
static long ik_n[16], ik_bad[16], ik_mind=1L<<40, ik_kmax=-1, ik_dep=0, ik_depmax=0, ik_s[8], ik_g04=0; static int ik_case=0, ik_s0=0, ik_o0=0, ik_m0=0;
static int ik_run(long y){ int L=0; while(y+L<=hi&&tp[y+L]==1&&L<100000) L++; return L; }
static void ik_fail(int w){ ik_bad[w]++; if(ik_bad[w]<=5) printf("IKBAD why=%d z0=%d hi=%d t=%s\n",w,rb_z0,hi,tstr()); }
static void ik_entry(long o){ int bi=-1; for(int i=0;i<fr_n;i++) if(fr_k[i]>=0&&fr_k[i]<=13) bi=i; ik_n[0]++;
  if(o-(rb_z0+3)>ik_dep) ik_dep=o-(rb_z0+3);
  if(tp[o]!=0) ik_fail(8);
  int L1=ik_run(o+1); int fb=(L1&1)&&o+1+L1<=hi&&tp[o+1+L1]==0; if(!fb) ik_fail(9);
  int ct=0; if(L1>=3&&fb) ct=1; else if(L1==1&&tp[o+2]==0){ int L2=ik_run(o+3); if((L2&1)&&o+3+L2<=hi&&tp[o+3+L2]==0) ct=2; }
  if(!ct) ik_fail(10);
  if(bi<0){ ik_n[1]++; return; } long b=fr_b[bi]; int k=fr_k[bi]; if(k>ik_kmax) ik_kmax=k; if(k>12) ik_fail(11);
  if(o>=b){ ik_fail(12); return; } if(b-o<ik_mind) ik_mind=b-o;
  if(tp[b]!=0) ik_fail(13); if(!fu_isL(o,b)) ik_fail(14);
  int t=fu_tb(b); int al = (o<b-2*t) ? !(t&1) : !(((b-o)/2)&1); if(!al) ik_fail(15); ik_n[2]++; }
'''
a = "static void rb_report(void);\nstatic int rb_rho"
assert s.count(a) == 1
s = s.replace(a, "static void rb_report(void);\n" + decl + "static int rb_rho", 1)
# entry hook
b = "if(hi-end<rb_minmarg) rb_minmarg=hi-end; rb_pend=S; }"
assert s.count(b) == 1
s = s.replace(b, b[:-1] + r''' ik_case=0; if(rb_pcls){ ik_entry(end);
      if(rb_pcls==2&&S!=SC){ ik_m0=rb_pm; ik_o0=end; if(rb_pm>=1){ ik_case=1; ik_n[3]++; } else { ik_case=2; ik_n[4]++; ik_s0=ik_run(end+1); ik_s[ik_s0>7?7:ik_s0]++; if(ik_s0==1&&tp[end+2]==0&&ik_run(end+3)==1) ik_g04++; } } } }''', 1)
# exit hook
c = "if(!ok) rb_fail(6); rb_pend=-1; } }"
assert s.count(c) == 1
s = s.replace(c, r'''if(!ok) rb_fail(6);
    if(ik_case==1){ if(!(c==2&&mm==0&&end==rb_z0+3&&ik_run(rb_z0+4)==2*ik_m0-1&&rb_z0+4+2*ik_m0-1==ik_o0&&tp[ik_o0]==0)) ik_fail(1); else ik_n[5]++; }
    if(ik_case==2){ if(!(c==2&&mm==(ik_s0+1)/2&&end==ik_o0+ik_s0+1)) ik_fail(2); else ik_n[6]++; }
    ik_case=0; rb_pend=-1; } }''', 1)
# eat boundaries: reset depth at eat start, keep max
d = "rb_on=1; rb_z0=ib_dx[ib_dn-2]; rb_first=1;"
assert s.count(d) == 1
s = s.replace(d, "if(ik_dep>ik_depmax) ik_depmax=ik_dep; ik_dep=0; " + d, 1)
e = "static void rb_report(void){ if(getenv(\"RBT\")) {"
assert s.count(e) == 1
s = s.replace(e, e + r''' if(ik_dep>ik_depmax) ik_depmax=ik_dep;
  printf("IKT entries=%ld noanchor=%ld anchored=%ld F2BE_m>=1=%ld (ok %ld) F2BE_m0=%ld (ok %ld) g04=%ld s1,3,5,7+=%ld,%ld,%ld,%ld mind(b-o)=%ld kmax=%ld maxdepth(o-z0-3)=%ld bad:",
    ik_n[0],ik_n[1],ik_n[2],ik_n[3],ik_n[5],ik_n[4],ik_n[6],ik_g04,ik_s[1],ik_s[3],ik_s[5],ik_s[7],ik_mind,ik_kmax,ik_depmax); for(int i=1;i<16;i++) printf(" %ld",ik_bad[i]); printf("\n");''', 1)
sys.stdout.write(s)
