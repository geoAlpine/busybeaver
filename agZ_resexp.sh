#!/bin/bash
# agZ_resexp.sh (agent Z, 2026-12-19): #9 phase-transition experiment. Start agZ_hyb (PERIOD=1) from a reference tape
# (one line of agZ_refs_9.txt, without its label) with the U20 count set to M0+r and the V10 count to N0+s, and keep
# the JUMP/END lines; the next phase type is the period of the first JUMP whose m exceeds 4*M0.
# usage: agZ_resexp.sh REFFILE WORD_M M0 WORD_N N0 "r list" "s list" MAXSTEPS OUTDIR   (run from ~/busybeaver)
REF=$1; WM=$2; M0=$3; WN=$4; N0=$5; RL=$6; SL=$7; MAX=$8; OD=$9
S9=1RB0RE_1LC0LB_1RD0LB_1RF0LA_1RC---_0RA0LD
mkdir -p $OD
for r in $RL; do for s in $SL; do m=$((M0+r)); n=$((N0+s));
  sed "s/${WM}^[0-9]*/${WM}^$m/; s/ ${WN}^[0-9]*/ ${WN}^$n/" $REF > $OD/v_${r}_${s}.txt
  INIT=$OD/v_${r}_${s}.txt PERIOD=1 nice -n 19 ./_build/agZ_hyb $S9 $MAX | grep -E "JUMP|END" | cut -c1-260 > $OD/o_${r}_${s}.txt
done; done
