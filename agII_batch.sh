#!/bin/bash
# agII_batch.sh (agent II, 2027-01-02): the five computation batches of AGII (b1..b5), run from the scratch dir ii/ with ./gen = agIF_gen, agIF_syn.py; each through runc.sh.
# ---- b1.sh
# batch 1 (agent II): isolated Y'_g = (0111)^(g-1) 0110 F under E-calls, F = F_O(1) S6 (k=1), F_O(2), F_E(1), F_E(2)
cd /tmp/claude-1000/s/446330069410/scratchpad/ii
FO1=11101110101011111011101101010101
FO2=1110111010101111101110101011101101010101
FE1=111010101110101110101011101101010101
FE2=$(grep "^# FE2" ../if/agIF_sched.info | cut -d' ' -f3)
for nm in FO1 FO2 FE1 FE2; do F=${!nm}
 for g in 1 2 3 4 5 6 7 8; do X=""; for i in $(seq 2 $g); do X=${X}0111; done; X=${X}0110$F
  ./gen iso Y > yiso.out $X; echo "$nm g=$g $(grep '^# SUM' yiso.out) $(grep '^# FINAL' yiso.out)"; done; done
# ---- b2.sh
cd /tmp/claude-1000/s/446330069410/scratchpad/ii
U=010101110101110101
while read nm g G; do
 for L in 8 10 12 14 16 18 22 26; do
  ./gen pa T 0111 1 ${G:0:$L} > t.out; echo "T $nm g-1=$g L=$L $(grep '^# [FW]' t.out | tr '\n' ' ')"
  ./gen pa W $U 1 ${G:0:$L} > t.out; echo "U $nm g=$g L=$L $(grep '^# [FW]' t.out | tr '\n' ' ')"
 done
done < <(awk '{print $1, substr($2,3), $NF}' b1.out | awk '$2<=4')
# ---- b3.sh
cd /tmp/claude-1000/s/446330069410/scratchpad/ii
U=010101110101110101
for nm in FO1 FE1 FE2; do for g in 2 3 4 5 6 7; do G=$(awk -v n=$nm -v g="g=$g" '$1==n && $2==g {print $NF}' b1.out); L=$((4*g+6))
 ./gen pa W $U 1 ${G:0:$L} > uf_${nm}_$g.out; echo "$nm $g $(grep '^# [FW]' uf_${nm}_$g.out | tr '\n' ' ')"; done; done
# ---- b4.sh
cd /tmp/claude-1000/s/446330069410/scratchpad/ii
U=010101110101110101
for nm in FE1 FE2 FO1; do for g in 1 2 3 4 5; do G=$(awk -v n=$nm -v g="g=$g" '$1==n && $2==g {print $NF}' b1.out)
 for L in $((4*g+6)) $((4*g+10)) $((4*g+14)) $((4*g+18)) $((4*g+22)) $((4*g+26)) 40 50; do
 ./gen pa W $U 1 ${G:0:$L} > uf.out; if ! grep -q BEYOND uf.out; then cp uf.out uf_${nm}_$g.out; echo "$nm $g L=$L $(grep '^# [FW]' uf.out | tr '\n' ' ')"; break; fi; done; done; done
# ---- b5.sh
# agent II: pieces for the g-family (concrete rules via agIF_gen; checked later by rc3)
cd /tmp/claude-1000/s/446330069410/scratchpad/ii
U=010101110101110101
FO1=11101110101011111011101101010101
FE1=111010101110101110101011101101010101
FE2=$(grep "^# FE2" ../if/agIF_sched.info | cut -d' ' -f3)
FO2=1110111010101111101110101011101101010101
FE3=$(../if/gen iso X $(python3 agIF_syn.py E 3) | grep "^# FINAL" | cut -d' ' -f3)
echo "FE3 $FE3"
for nm in FO1 FO2 FE1 FE2 FE3; do F=${!nm}; ./gen iso Y 0110$F | grep "^# \|^P" | tr '\n' ' ' | sed 's/^/ISO '$nm' /'; echo; done
# E, g = 0: U directly over F_E(k)
for nm in FE1 FE2 FE3; do F=${!nm}; for L in 14 18 22 26 28 32 36; do ./gen pa W $U 1 ${F:0:$L} > e0.out; if ! grep -q BEYOND e0.out; then echo "EG0 $nm L=$L $(grep '^# [FW]' e0.out | tr '\n' ' ')"; break; fi; done; done
