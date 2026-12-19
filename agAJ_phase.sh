#!/bin/bash
# agAJ_phase.sh (agent AJ, 2026-12-19): the end of one phase of machine #9 as a chain of rule_check FORMs.
# H = T_X(k, 2n + 2B + par) (the last partial period of type X with k < dm left, V count 2n+2B+par symbolic);
# run until the tape equals a template T_Y(a n + b, y); write FORM H_X<par>_k ... TO G_Y<y%2>_0 m:=an+b n:=(y-2B-par')/2.
# usage: agAJ_phase.sh X PAR K TDIR OUTDIR    (TDIR holds T_A.txt .. T_D.txt; B = 1000)
X=$1; PAR=$2; K=$3; TD=$4; OD=$5; B=${OFFB:-1000}
SPEC=1RB0RE_1LC0LB_1RD0LB_1RF0LA_1RC---_0RA0LD
GEN=${GEN:-./_build/agAJ_gen}
mkdir -p $OD
$GEN --subst $TD/T_$X.txt "m:=$K n:=2n+$((2 * B + PAR))" x > $OD/H_$X${PAR}_$K.txt
TEMPL=A=$TD/T_A.txt,B=$TD/T_B.txt,C=$TD/T_C.txt,D=$TD/T_D.txt SHOW=0 FORMS=1 OFFB=$B SEG=${SEG:-600} NAME=H_$X${PAR}_$K PREFIX=h$X${PAR}_${K}_ \
  nice -n 19 $GEN $SPEC $OD/H_$X${PAR}_$K.txt $OD/H_$X${PAR}_$K.forms 400000 > $OD/H_$X${PAR}_$K.log 2>&1
r=$?; grep -h "^TEMPLATE\|^STUCK\|^events\|^forms\|below" $OD/H_$X${PAR}_$K.log | tr '\n' ' '; echo " exit $r"
