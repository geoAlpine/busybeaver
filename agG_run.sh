#!/bin/bash
# agG_run.sh (agent G, 2026-12-18): sweep agE_pds over settings for one machine, both orientations.
#   ./agG_run.sh NAME SPEC [LOG]  (settings already in LOG are skipped; env TMO = seconds per run, default 60) -> lines "NAME orient setting start result" on stdout
# orient R = right side exact (machine as given); L = mirrored machine (L<->R swapped), so the left side is exact.
# A FOUND certificate is checked with cert_check and cert_simcheck; for orient L it is a certificate of the mirror.
NAME=$1; SPEC=$2; LOG=$3; T=/tmp/claude-1000/s/355325255920/agG; mkdir -p $T/rle
MIR=$(echo "$SPEC" | tr 'LR' 'RL')
for K in ${KS:-1 2 3 4}; do for C in 1 2 3 4 6; do for M in 0 2 3 5; do
  f=$T/rle/k${K}c${C}m${M}.txt; [ -f $f ] || python3 agE_rle.py $K $C $M $M $f > /dev/null; done; done; done
run() {  # orient spec setting-label env...
  local o=$1 s=$2 lab=$3; shift 3
  for st in 0 1000000; do
    [ -f "$LOG" ] && grep -q "^$NAME $o $lab $st " "$LOG" && continue
    out=$T/${NAME}_${o}_${lab}_${st}.txt
    r=$(env "$@" START_T=$st MAXREL=60000000 timeout ${TMO:-60} nice -n 19 ./_build/agE_pds $s $out 2>&1 | tail -1)
    [ -z "$r" ] && r=TIMEOUT
    echo "$NAME $o $lab $st $r"
    case "$r" in FOUND*)
      echo "   check: $(./_build/cert_check $out)"; echo "   sim: $(nice -n 19 ./_build/cert_simcheck $out 100000000)";;
    esac
  done
}
for o in R L; do s=$SPEC; [ $o = L ] && s=$MIR
  for w in 0 2 4 6 8 10; do run $o $s w$w LWIN=$w; done
  for K in ${KS:-1 2 3 4}; do for C in 1 2 3 4 6; do for M in 0 2 3 5; do
    run $o $s rle$K.$C.$M LFILE=$T/rle/k${K}c${C}m${M}.txt; done; done; done
done
