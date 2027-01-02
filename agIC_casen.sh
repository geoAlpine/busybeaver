#!/bin/bash
# case.sh tag kind k g nz : synthetic word, one epoch with seg (FVMUT), MUT dump, plain trace (EXT) at the cut left of the U-unit
cd /tmp/claude-1000/s/446330069410/scratchpad/ic
tag=$1; kind=$2; k=$3; g=$4; nz=$5; NE=${6:-1}
python3 agIC_syn.py $kind $k $g "$FILL" > w_$tag.txt 2> sfx_$tag.txt
(ulimit -v 2000000; ulimit -s unlimited; FVW=1 FVDUMP=1 FVMUT=w_$tag.txt FVMUTK=$nz timeout 280 ./seg $((13+NE)) 4000000000 0 0 0 x_$tag.bin s14.bin > o_$tag.txt 2>&1); rm -f x_$tag.bin
grep -a "^MUT" o_$tag.txt > m_$tag.txt
t0=$(sed 's/MUT t=\([0-9]*\) .*/\1/' m_$tag.txt); t1=$(grep -a "^EPOCH a=$((14+NE)) " o_$tag.txt | sed 's/.* t=\([0-9]*\) .*/\1/')
len=$(python3 -c "print($t1-$t0)")
c=$(sed 's/suffix_tokens=//' sfx_$tag.txt)
cells=$(awk -v c=$c '{s=0; for(i=NF-c+1;i<=NF;i++) s+=int($i); print s}' w_$tag.txt)
all=$(awk '{s=0; for(i=1;i<=NF;i++) s+=int($i); print s}' w_$tag.txt)
u=$(( -1031 + all - cells ))
[ "$len" -lt 3000000000 ] && EXT=1 timeout 280 ./tr $len $u < m_$tag.txt > e_$tag.txt
echo "$tag kind=$kind k=$k g=$g nz=$nz len=$len u=$u segs=$(grep -c ^SEG e_$tag.txt) fr=[$(grep -a '^FR EPOCH' o_$tag.txt | head -1 | sed 's/.*curk://')]"
echo "   in : $(awk -v c=$c '{for(i=NF-c+1;i<=NF;i++) printf "%s ",$i}' w_$tag.txt)"
echo "   out: $(grep -a "^FVW a=$((14+NE))" o_$tag.txt | awk -v c=$c '{printf "nz=%s :",substr($4,4); for(i=NF-c;i<=NF;i++) printf " %s",$i}')"
