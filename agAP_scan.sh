#!/bin/bash
# agAP_scan.sh (agent AP, 2026-12-19): for every phase end H = T_X(k, N) of machine #9 (k = 0..dm-1, N = N0+par), run the
# plain simulator agAP_scan from that tape and report the first template match of the next phase (x >= MINX). OBSERVED only.
# usage: agAP_scan.sh N0 MAXSTEPS OUTFILE      (run from ~/busybeaver; needs _bbdata/agAP/tplinfo.txt, 2 jobs in parallel)
N0=$1; MAX=$2; OUT=$3; D=_bbdata/agAP/scan; mkdir -p $D
one() { X=$1; k=$2; par=$3; N=$((N0 + par)); f=$D/t_${X}_${k}_${par}_$N0.txt
  python3 agAP_mktape.py agAJ_T_$X.txt $k $N > $f
  r=$(MINX=$((N / 4)) nice -n 19 ./_build/agAP_scan _bbdata/agAP/tplinfo.txt $f $MAX 1 | head -1); rm -f $f
  echo "$X $k $par $N $r"; }
export -f one; export N0 MAX D
for X in D B A C; do case $X in A) dm=100;; B) dm=40;; C) dm=132;; D) dm=3;; esac
  for ((k = 0; k < dm; k++)); do for par in 0 1; do echo "$X $k $par"; done; done; done | xargs -P 2 -L 1 bash -c 'one $0 $1 $2' > $OUT
