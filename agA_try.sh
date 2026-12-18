#!/bin/bash
# agA_try.sh WINFILE TAG : zone regex (r14a) AND run-window union -> orbit check -> search
T=/tmp/claude-1000/s/355325255920/agA; s=${SPEC:-1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---}; cd ~/busybeaver
echo "(0|1)*($(awk '{print $1}' $1 | paste -sd'|'))(0|1)*" > $T/$2.rx; python3 agA_regex14.py @$T/$2.rx $T/$2.w >/dev/null || exit 1
python3 agA_dfaand.py ${BASE:-$T/r14a.txt} $T/$2.w $T/$2.dfa
echo "inv: $(nice -n 19 ./_build/agA_inv14 $s $T/$2.dfa ${INVN:-300000000} ${ST:-1000000})"
START_T=${ST:-1000000} WITNESS=1 NLEAK=${NLEAK:-8} timeout 1800 nice -n 19 ./_build/agA_search $s TAPE14 $T/$2.dfa $T/$2.cert | grep -v "^  L"
