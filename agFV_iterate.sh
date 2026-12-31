#!/bin/bash
# agFV_iterate.sh (agent FV, 2027-01-01): truncated-word epoch iteration of F06 (AGFV §4).
# usage: agFV_iterate.sh K E wordfile nz tag
#   Runs E epochs one at a time. Each epoch: the word is cut to its last K tokens, written over the L-word of a saved
#   epoch-start state (FVSTATE, made by: agFV_seg 14 4000000000 0 0 0 s14.bin), the tail is set to S_nz, and agFV_seg runs
#   exactly one epoch (the machine loop is all in C). Prints per epoch: n_Z, V, the region call count, FU AL misaligned
#   calls, a count of violation lines, and the non-width-4 tokens among the last 80 (position from the right : width state).
# env: FVSEG (agFV_seg binary, default ./agFV_seg), FVSTATE (default ./s14.bin)
SEG=${FVSEG:-./agFV_seg}; ST=${FVSTATE:-./s14.bin}
K=$1; E=$2; w=$3; nz=$4; tag=$5; cp $w it_${tag}_w.txt
for e in $(seq 1 $E); do
  awk -v K=$K '{s=NF-K+1; if(s<1)s=1; for(i=s;i<=NF;i++) printf "%s ",$i; print ""}' it_${tag}_w.txt > it_${tag}_in.txt
  (ulimit -v 1000000; FVW=1 FVMUT=it_${tag}_in.txt FVMUTK=$nz timeout 1200 $SEG 14 4000000000 0 0 0 it_${tag}.bin $ST > it_${tag}_out.txt 2>&1)
  line=$(grep "^FVW a=15 " it_${tag}_out.txt); curk=$(grep '^FR EPOCH' it_${tag}_out.txt | sed 's/.*curk://'); V=$(grep '^FUVAL' it_${tag}_out.txt | sed 's/.* V=\([0-9.]*\) .*/\1/')
  al=$(grep -m1 "^FU AL" it_${tag}_out.txt | sed "s/.*misaligned=\([0-9]*\) .*/\1/"); hv=$(grep -c "HPRIME\|HALT\|VISIT-NOT\|BADCALL\|BADRET\|FR CONTENT" it_${tag}_out.txt)
  if [ -z "$line" ]; then echo "e=$e NO-WORD curk=[$curk] mis=$al hv=$hv"; break; fi
  nz=$(echo "$line" | sed 's/.* nz=\([0-9]*\) .*/\1/'); echo "$line" | cut -d: -f2 > it_${tag}_w.txt
  echo "e=$e nz=$nz V=$V curk=[$curk] mis=$al hv=$hv right:" $(awk '{for(i=NF;i>=1&&i>NF-80;i--) if($i!~/^4/) printf "%d:%s ",NF-i,$i; print ""}' it_${tag}_w.txt)
  if echo "$curk" | grep -qE '(^| )(9|1[0-9])( |$)'; then echo "TB-FAIL e=$e"; break; fi
done
rm -f it_${tag}.bin
