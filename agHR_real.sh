#!/bin/bash
# agHR_real.sh (agent HR): one slot: consecutive real epochs with seg3 (build of agHR_seg.c) from checkpoints s<a>.bin (args: first a, last a)
cd /tmp/claude-1000/s/446330069410/scratchpad/hr
ulimit -v 1000000; ulimit -s unlimited
for ((a=$1; a<=$2; a++)); do n=$((a+1))
  HR=1 HRSTEP=5 FVW=1 FZLAST=1 SAVEINT=100000 timeout ${RT:-560} ./seg3 $a 4000000000 0 0 0 s$n.tmp s$a.bin > r$n.txt 2>&1
  echo "real $a->$n rc=$? $(grep -a '^EPOCH' r$n.txt | grep -o 'cpu=[0-9.]*') $(date +%T)"
  [ -s s$n.tmp ] && grep -aq "^EPOCH a=$n " r$n.txt && mv s$n.tmp s$n.bin || break
done
