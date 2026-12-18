#!/bin/sh
# self-test of cert_check / cert_simcheck: expected verdicts of the hand-made certificates
cd "$(dirname "$0")/.." && mkdir -p _build && cc -O2 -o _build/cert_check cert_check.c && cc -O2 -o _build/cert_simcheck cert_simcheck.c || exit 2
ok=0; bad=0
check() { r=$(./_build/cert_check "cert_tests/$1" | cut -d' ' -f1-2); if [ "$r" = "$2" ]; then ok=$((ok+1)); else bad=$((bad+1)); echo "MISMATCH $1: got '$r' want '$2'"; fi; }
check t1_good.txt PASS\ 1RA1RA_------_------_------_------_------
check t8_leftgood.txt PASS\ 1LA1LA_------_------_------_------_------
check t2_haltsA0.txt "FAIL C5"
check t3_leftmover.txt "FAIL C4"
check t4_noinit.txt "FAIL C1"
check t5_loose.txt "FAIL C4"
check t6_nopad.txt "FAIL C3"
check t7_halts2.txt "FAIL C4"
check t9_start_good.txt PASS\ 1RA1RA_------_------_------_------_------
check t10_start_halts.txt "FAIL C1"
check t11_start_notacc.txt "FAIL C1"
check t12_trailing.txt "FAIL format:"
check t13_separator.txt "FAIL format:"
for f in t1_good t8_leftgood t9_start_good; do r=$(./_build/cert_simcheck cert_tests/$f.txt 100000 | cut -d' ' -f1); [ "$r" = OK ] && ok=$((ok+1)) || { bad=$((bad+1)); echo "SIM MISMATCH $f"; }; done
echo "cert self-test: ok $ok, mismatches $bad"; [ $bad = 0 ]
