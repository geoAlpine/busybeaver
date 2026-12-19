#!/bin/bash
# agAN_hops.sh (agent AN, 2026-12-19): follow the milestones of the N=1 token halting path in the (N,VL,p)
# abstraction of agAN_tokNp, by bounded BFS hops (each hop: from the current abstract word to the first word
# matching the next milestone, translated to the finer alphabet).  Writes the concatenated abstract path.
# usage: agAN_hops.sh N VL p MILESTONES OUTPATH [MAXL MAXR MAXS]
N=$1; VL=$2; P=$3; MS=$4; OUT=$5; ML=${6:-12}; MR=${7:-34}; MX=${8:-30000000}
B=$(dirname "$0")/_build/agAN_tokNp
tr_re() { python3 - "$N" "$VL" "$P" "$1" <<'PY'
import sys
N,VL,P=map(int,sys.argv[1:4]); w=sys.argv[4]
def lset(res,minv):  # L letters with value class: exact v (minv<=v<VL, v%3==res) or class letters with s%3==res
    s=''.join(chr(ord('a')+v) for v in range(VL) if v>=minv and v%3==res)
    s+=''.join(chr(ord('F')+t) for t in range(3*P) if t%3==res)
    return '['+s+']'
RUN='['+''.join(chr(ord('a')+j-1) for j in range(1,N))+'+!#$%&*~=^'[:P].replace('$','\\$').replace('^','\\^').replace('*','\\*').replace('+','\\+')+']'
m=[i for i,c in enumerate(w) if c in 'ABCDE'][0]
out='^'
for c in w[:m]: out+={'z':'a','o':'b','t':'c','P':lset(0,3),'O':lset(1,4),'T':lset(2,5)}[c]
out+=w[m]
for c in w[m+1:]: out+= RUN if c=='+' else c
print(out+'$')
PY
}
cur=""; : > "$OUT"; n=0; skipped=0
while read -r ln w; do
  n=$((n+1)); if [ -z "$cur" ]; then cur=$(echo "$w" | sed 's/z/a/g; s/^\(.*\)B$/\1B/'); echo "$cur" >> "$OUT"; continue; fi
  re=$(tr_re "$w")
  res=$(START="$cur" </dev/null PATHRE="$re" STOPPATH=1 nice -n 19 "$B" 6 $N $VL $P $ML $MR $MX | grep "<-" | awk '{print $2}' | tac)
  if [ -z "$res" ]; then skipped=$((skipped+1)); echo "milestone $n ($w) not reached from $cur" >&2; [ $skipped -gt 3 ] && { echo "STUCK at milestone $n" >&2; exit 1; }; continue; fi
  skipped=0; echo "$res" | tail -n +2 >> "$OUT"; cur=$(echo "$res" | tail -1)
  [ $((n%50)) -eq 0 ] && echo "milestone $n/$(wc -l < $MS): $cur ($(wc -l < $OUT) steps)" >&2
done < <(cat "$MS")
echo "done: last $cur, $(wc -l < $OUT) words" >&2
