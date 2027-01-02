#!/usr/bin/env python3
"""agHT_patch.py (agent HT, 2027-01-02): text patch only. Writes agHT_seg.c = agHR_seg.c + HT lines (env HT):
  HT0 at every bottom call with m = 0 (end of phase 2): a m d b z H S, C's bits (MSB first), cells left of b, cells right of b;
  HTX before a left extension, HTO before a C overflow, HTG after every gen (new C | word).
Nothing else changes. Usage: python3 agHT_patch.py agHR_seg.c agHT_seg.c"""
import sys
src, dst = sys.argv[1], sys.argv[2]
s = open(src).read().split('\n')
fn = ('static int ht_on=-1; static void ht_print(const char*tag){ if(ht_on<0) ht_on=getenv("HT")!=0; if(!ht_on) return; '
      'printf("%s a=%d m=%d d=%d b=%d z=%d H=%d S=%c C=",tag,g_last_a,m,d,b-ORG,z-ORG,H-ORG,\'A\'+S); '
      'for(int i=d-1;i>=0;i--) putchar(((cval.w[i>>6]>>(i&63))&1)?\'1\':\'0\'); printf(" L="); '
      'for(int y=b-2*d-14;y<b;y++) if(y>=lo) putchar(\'0\'+tp[y]); printf(" R="); '
      'for(int y=b;y<b+40&&y<=hi;y++) putchar(\'0\'+tp[y]); printf("\\n"); }')
i = next(k for k, l in enumerate(s) if l.startswith('static int g_last_a'))
s.insert(i + 1, fn)
j = next(k for k, l in enumerate(s) if l.startswith('#define ORG'))
s.insert(j + 1, 'static void ht_print(const char*tag);')
out = '\n'.join(s)
reps = [('if(fs_kind==1) hr_snap();', 'if(fs_kind==1){ hr_snap(); if(m==0) ht_print("HT0"); }'),
        ('/* left extension: [b-2d-2,b) = 1 0 (11)^d is an R-node of width 2d+2 in its last counter state */', 'ht_print("HTX");'),
        ('if(bncmp(&cval,&full)==0){ n_ovf++; materialize(1);', 'if(bncmp(&cval,&full)==0){ ht_print("HTO"); n_ovf++; materialize(1);'),
        ('parse_C(); Cvalid=1; n_gen++; flushT();', 'parse_C(); Cvalid=1; n_gen++; flushT(); ht_print("HTG");')]
for a, b in reps:
    assert out.count(a) >= 1, a
    out = out.replace(a, b, 1)
open(dst, 'w').write(out)
