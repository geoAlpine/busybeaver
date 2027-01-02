#!/bin/bash
# agIF_plant.sh (agent IF): one-place planted errors in agIF_sched.rule; each must FAIL under rc3.
cd /tmp/claude-1000/s/446330069410/scratchpad/if; ulimit -s unlimited
plant(){ python3 - "$1" "$2" "$3" <<'PY' > pl.rule
import sys
txt=open('agIF_sched.rule').read(); rule,old,new=sys.argv[1:4]
i=txt.index('RULE '+rule+' '); j=txt.index('\nEND',i); blk=txt[i:j]; assert old in blk, (rule,old)
print(txt[:i]+blk.replace(old,new,1)+txt[j:],end='')
PY
  echo "$1: '$2' -> '$3': $(./rc3 pl.rule)"; }
plant IF_ISO_O1_c1 "STEP 5" "STEP 4"
plant IF_PO_n4_1 "P E 1 | 01011101010101" "P E 1 | 01011101010111"
plant IF_PE2_fA "P A" "P D"
plant IF_BW2 "STEP 22" "STEP 21"
plant IF_UC0_f24S "n:=m+1" "n:=m"
plant IF_UC0_f24S "10111011101111^m" "10111011101111^m+1"
plant IF_PO_f12 "STEP " "STEP 1"
plant IF_UQO4_f397 "Q A" "Q D"
