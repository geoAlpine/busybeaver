#!/bin/sh
# agD_try.sh: regex (agD_regex.py) -> certificate (START 1e6) -> cert_check -> cert_explain
T=/tmp/claude-1000/s/355325255920/agD; s=1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---
cd ~/busybeaver && python3 agD_regex.py > $T/w.re && python3 tape_regex.py --cert $s "$(cat $T/w.re)" $T/w.txt >/dev/null &&
awk 'NR==2{print; print "START 1000000"; next}{print}' $T/w.txt > $T/ws.txt && ./_build/cert_check $T/ws.txt || python3 cert_explain.py $T/ws.txt ${1:-8}
