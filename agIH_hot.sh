#!/bin/bash
# agIH_hot.sh (agent IH, 2027-01-02): one epoch of agFZ_seg (unmodified) on the last L tokens of the K = 300 words W_231..W_236,
# written over the epoch-14 state (so the epoch-14 prefix and C, the "fake hot zone", sit directly left of the L-word).
# Every run through runc.sh (nice 19, one shared slot), timeout 590.  Output: hot/f_A<a>_<L>.txt (FVW lines), analysed by agIH_rows.py.
S=/tmp/claude-1000/s/446330069410/scratchpad; cd $S/ih; mkdir -p hot
for a in 231 232 233 234 235 236; do
  nz=$(grep "W_$a nz" ../fz/it300.txt | sed 's/.*nz=\([0-9]\).*/\1/')
  for L in 40 52 60 70 76 80 84 90 100 120 160 200 300; do
    t=A${a}_$L
    grep "^a=$a " ../fz/w_k300.txt | cut -d' ' -f2- | awk -v L=$L '{s=NF-L+1; for(i=s;i<=NF;i++) printf "%s ",$i; print ""}' > hot/in_$t.txt
    (ulimit -v 1500000; ulimit -s unlimited; FVW=1 FVMUT=hot/in_$t.txt FVMUTK=$nz ../runc.sh timeout 590 ./seg 14 4000000000 0 0 0 x_$t.bin s14.bin > hot/o_$t.txt 2>&1)
    rm -f x_$t.bin; grep -a '^FVW a=' hot/o_$t.txt | sed "s/^/$t /" > hot/f_$t.txt
  done
done
