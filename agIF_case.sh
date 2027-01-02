#!/bin/bash
# agIF_case.sh tag kind k g nz : (agent IF) like agIC_case.sh, but the plain-TM trace is taken at the CLUSTER cut u+18+4g (EXT=1).
# seg (agFZ_seg, unmodified) writes the synthetic word over the epoch-14 state and dumps the start tape; agIC_trace runs the plain TM.
S=/tmp/claude-1000/s/446330069410/scratchpad
cd $S/if
tag=$1; kind=$2; k=$3; g=$4; nz=$5
python3 agIC_syn.py $kind $k $g "$FILL" > w_$tag.txt 2> sfx_$tag.txt
(ulimit -v 2000000; ulimit -s unlimited; FVW=1 FVDUMP=1 FVMUT=w_$tag.txt FVMUTK=$nz timeout 500 $S/runc.sh $S/ic/seg 14 4000000000 0 0 0 x_$tag.bin $S/ic/s14.bin > o_$tag.txt 2>&1); rm -f x_$tag.bin
grep -a "^MUT" o_$tag.txt > m_$tag.txt
t0=$(sed 's/MUT t=\([0-9]*\) .*/\1/' m_$tag.txt); t1=$(grep -a "^EPOCH a=15 " o_$tag.txt | sed 's/.* t=\([0-9]*\) .*/\1/')
len=$(python3 -c "print($t1-$t0)")
c=$(sed 's/suffix_tokens=//' sfx_$tag.txt)
cells=$(awk -v c=$c '{s=0; for(i=NF-c+1;i<=NF;i++) s+=int($i); print s}' w_$tag.txt)
all=$(awk '{s=0; for(i=1;i<=NF;i++) s+=int($i); print s}' w_$tag.txt)
u=$(( -1031 + all - cells )); cut=$(( u + 18 + 4*g ))
EXT=1 timeout 590 $S/runc.sh ./tr $len $cut < m_$tag.txt > c_$tag.txt
echo "$tag kind=$kind k=$k g=$g nz=$nz len=$len u=$u cut=$cut visits=$(grep -c ^SEG c_$tag.txt) end=$(grep -c ^END c_$tag.txt)"
echo "   out: $(grep -a '^FVW a=15' o_$tag.txt | awk -v c=$c '{printf "nz=%s :",substr($4,4); for(i=NF-c;i<=NF;i++) printf " %s",$i}')"
