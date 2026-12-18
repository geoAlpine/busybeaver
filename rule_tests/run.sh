#!/bin/bash
# rule_check self-test: every certificate must get the expected verdict.
cd "$(dirname "$0")/.." || exit 2
cc -O2 -Wall -o _build/rule_check rule_check.c || exit 2
ok=0; bad=0
check() { local f=$1 want=$2 got; got=$(./_build/rule_check rule_tests/$f); if [[ "$got" == "$want"* ]]; then ok=$((ok+1)); else bad=$((bad+1)); echo "MISMATCH $f: want '$want' got '$got'"; fi; }
check t1_good.txt "PASS 1LB1RA_0RA1LB_------_------_------_------"
check t2_halts_before_start.txt "FAIL line 17: halts"
check t3_halts_in_proof.txt "FAIL line 26: halts"
check t4_crosses_exponent.txt "FAIL line 26: head crosses an exponent"
check t5_induction_shifted.txt "FAIL line 20: the induction hypothesis may only be used with n:=n"
check t6_wrong_Q.txt "FAIL line 18: BASE does not end at Q"
check t7_not_positive.txt "FAIL line 33: rule idle is not positive"
check t8_beyond_window.txt "FAIL line 8: reads beyond the right window"
check t9_wrong_next.txt "FAIL line 29: Q of lap is not P[NEXT]"
check t10_wrong_start.txt "FAIL line 29: APPLY lap: right side does not match"
check t11_false_equality.txt "FAIL line 5: the proof does not end at Q"
check t12_self_in_base.txt "FAIL line 18: the rule may apply itself only in INDSTEP"
check k_micro.txt "RULES OK 1RB0LD_1LC0RA_1RA1LB_1LA1LE_1RF0LC_---0RE"
check f1_good_walker.txt "PASS 1LB1RA_0RA1LB_------_------_------_------ (non-halting, 1 forms)"
check f2_good_split.txt "PASS 1RA1RA_------_------_------_------_------ (non-halting, 3 forms)"
check f3_halts_in_context.txt "FAIL line 14: halts"
check f4_wrong_split_child.txt "FAIL line 5: SPLIT: child X1 is not X extended by 0"
check f5_zero_cycle.txt "FAIL line 2: a cycle of steps that may make 0 machine steps"
check f6_zero_go_cycle.txt "FAIL line 2: a cycle of steps that may make 0 machine steps"
check f7_go_wrong_target.txt "FAIL line 26: GO of lap does not end in form lap"
check f8_init_not_in_form.txt "FAIL line 27: the configuration after START is not in form lap"
check f9_split_bounded.txt "FAIL line 4: SPLIT of a \$ side"
echo "rule self-test: ok $ok, mismatches $bad"
[ $bad -eq 0 ]
