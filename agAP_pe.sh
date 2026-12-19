#!/bin/bash
# agAP_pe.sh (agent AP, 2026-12-19): one phase end of machine #9 as a rule_check RULE (checked at the end):
#   RULE H<X>_<k>_<par>:  T_X(k, 2n + par + K0*dN)  ->  T_Y(a n + b, y)     (T_* = agAJ_T_*.txt; Y, a, b, y found by agAP_gen)
# usage: agAP_pe.sh X k par K0 OUTDIR      (run from ~/busybeaver)
X=$1; k=$2; par=$3; K0=$4; OD=$5; mkdir -p $OD
case $X in A) dN=1744;; B) dN=704;; C) dN=2336;; D) dN=52;; esac
SPEC=1RB0RE_1LC0LB_1RD0LB_1RF0LA_1RC---_0RA0LD; N=H${X}_${k}_${par}; T=$PWD/agAJ_T
./_build/agAP_gen --subst agAJ_T_$X.txt "m:=$k n:=2n+$((par + K0 * dN))" x > $OD/$N.txt
( cd $OD && TEMPL=A=${T}_A.txt,B=${T}_B.txt,C=${T}_C.txt,D=${T}_D.txt TQ=1 SHOW=0 SEG=${SEG:-600} NAME=$N PREFIX=h${X}${k}_${par}_ \
  nice -n 19 $OLDPWD/_build/agAP_gen $SPEC $N.txt $N.rule ${MAXEV:-60000} > $N.log 2>&1 )
r=$?; tm=$(grep -h "^TEMPLATE" $OD/$N.log | head -1)
if [ $r = 0 ] && [ -n "$tm" ]; then rc=$(nice -n 19 ./_build/rule_check $OD/$N.rule); else rc="not checked"; fi
echo "$X $k $par K0=$K0 gen=$r $tm | $rc"
