#!/bin/sh
# cert_batch.sh LIST OUTDIR "K1 K2 ..." [JOBS]  (2026-12-18, bear)
# for each machine of LIST: try cert_search with KL=KR=k for each k; a FOUND certificate is then run through
# cert_check (must PASS) and cert_simcheck (must be OK). One line per machine in OUTDIR/results.tsv:
#   spec  verdict  k  states  check  sim
# verdict: CERT (found, PASS, OK) / NONE (no k found one) / CHECKFAIL / SIMFAIL  (the last two are bugs to look at)
LIST=$1; OUT=$2; KS=$3; JOBS=${4:-3}
cd "$(dirname "$0")" && mkdir -p "$OUT/certs" _build
cc -O2 -o _build/cert_search cert_search.c && cc -O2 -o _build/cert_check cert_check.c && cc -O2 -o _build/cert_simcheck cert_simcheck.c || exit 2
one() {
  s=$1; out=$2; ks=$3
  for k in $ks; do
    r=$(./_build/cert_search "$s" "$k" "$k" "$out/certs/$s.k$k.txt")
    case "$r" in FOUND*)
      n=$(echo "$r" | sed 's/.*n=\([0-9]*\).*/\1/')
      c=$(./_build/cert_check "$out/certs/$s.k$k.txt" | cut -d' ' -f1)
      m=$(./_build/cert_simcheck "$out/certs/$s.k$k.txt" 1000000 | cut -d' ' -f1)
      v=CERT; [ "$c" = PASS ] || v=CHECKFAIL; [ "$v" = CERT ] && [ "$m" != OK ] && v=SIMFAIL
      printf "%s\t%s\t%s\t%s\t%s\t%s\n" "$s" "$v" "$k" "$n" "$c" "$m"; return;;
    esac
    rm -f "$out/certs/$s.k$k.txt"
  done
  printf "%s\tNONE\t\t\t\t\n" "$s"
}
export -f one 2>/dev/null
: > "$OUT/results.tsv"
grep -o '[01-][LR-][A-F-][01-][LR-][A-F-]_[^ ]*' "$LIST" | while read s; do echo "$s"; done | \
  xargs -P "$JOBS" -I{} sh -c "$(declare -f one 2>/dev/null || type one | tail -n +2); one {} '$OUT' '$KS'" >> "$OUT/results.tsv"
cut -f2 "$OUT/results.tsv" | sort | uniq -c
