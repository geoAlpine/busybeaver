#!/bin/bash
# agAJ_period.sh (agent AJ, 2026-12-19): write the period rule of one phase type of machine #9 in two passes.
# pass 1: from the agZ reference tape (U^(m+K+dm) V^(n+L)) until the tape equals U^(m+K) V^(n+L+dN) (compared as strings);
#         its end form Q1 is rule_check's own canonical form.  pass 2: from Q1[m:=m+dm] to Q1[n:=n+dN], so that P and Q of
#         the period rule are written in the same canonical way (T(m+dm, n) -> T(m, n+dN) with T = Q1).
# usage: agAJ_period.sh TYPE UWORD VWORD DM DN OUTDIR     (run from ~/busybeaver; K = L = 10)
T=$1; UW=$2; VW=$3; DM=$4; DN=$5; OD=$6; K=10; L=10
SPEC=1RB0RE_1LC0LB_1RD0LB_1RF0LA_1RC---_0RA0LD
mkdir -p $OD
line=$(grep -A1 "^# type $T" agZ_refs_9.txt | tail -1); body=$(echo "$line" | sed 's/^ *\[B0\] //')
echo "B $ | 0 $(echo "$body" | sed -E "s/ $UW\^[0-9]+/ $UW^m+$((K + DM))/; s/ $VW\^[0-9]+/ $VW^n+$L/") \$" > $OD/P0_$T.txt
echo "B $ | 0 $(echo "$body" | sed -E "s/ $UW\^[0-9]+/ $UW^m+$K/; s/ $VW\^[0-9]+/ $VW^n+$((L + DN))/") \$" > $OD/Q0_$T.txt
SEG=${SEG:-200} nice -n 19 ./_build/agAJ_gen $SPEC $OD/P0_$T.txt $OD/pass1_$T.rule 100000 $OD/Q0_$T.txt 2> $OD/pass1_$T.log || exit 1
grep "^Q" $OD/pass1_$T.rule | tail -2 | head -1 | sed 's/^Q //' > $OD/T_$T.txt
./_build/agAJ_gen --subst $OD/T_$T.txt "m:=m+$DM" x > $OD/P_$T.txt
./_build/agAJ_gen --subst $OD/T_$T.txt "n:=n+$DN" x > $OD/Q_$T.txt
NAME=PER_$T PREFIX=p$T SEG=${SEG:-200} nice -n 19 ./_build/agAJ_gen $SPEC $OD/P_$T.txt $OD/period_$T.rule 100000 $OD/Q_$T.txt 2> $OD/pass2_$T.log || exit 1
./_build/rule_check $OD/period_$T.rule
