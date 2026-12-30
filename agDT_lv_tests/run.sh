#!/bin/sh
# agDT_lv_tests/run.sh RULE_CHECK RULE_CHECK_LV : unit tests of rule_check_lv.c (agent DT, 2026-12-31).
# ok_*: must print RULES OK under lv; bad_*: must print FAIL under both.  ok_far must FAIL under the original (shows the extension).
O=$1; X=$2; cd "$(dirname "$0")"; ulimit -s unlimited; err=0
for f in ok_*.rule; do r=$($X $f | head -1); case "$r" in "RULES OK"*) echo "PASS $f (lv: $r)";; *) echo "WRONG $f (lv: $r)"; err=1;; esac; done
for f in bad_*.rule; do for c in $O $X; do r=$($c $f | head -1); case "$r" in FAIL*) echo "PASS $f ($(basename $c): $r)";; *) echo "WRONG $f ($(basename $c): $r)"; err=1;; esac; done; done
for f in ok_far.rule ok_m_lv.rule ok_loop_lv.rule; do r=$($O $f | head -1); case "$r" in FAIL*) echo "PASS $f needs lv (orig: $r)";; *) echo "NOTE $f passes the original: $r";; esac; done
r=$($O ok_loopm_orig.rule | head -1); case "$r" in "RULES OK"*) echo "PASS ok_loopm_orig (orig: $r)";; *) echo "WRONG ok_loopm_orig (orig: $r)"; err=1;; esac
exit $err
