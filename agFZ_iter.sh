#!/bin/bash
# agFZ_iter.sh (agent FZ, 2027-01-01): truncated-word epoch iteration of F06 (AGFV §4) that continues through (TB) failures.
# usage: agFZ_iter.sh K E wordfile nz a0 tag
#   W_{a0} = wordfile (one line of tokens), n_Z = nz. Each step: cut the word to its last K tokens, write it over the L-word of
#   the saved epoch-14 start state (FZSTATE), tail S_nz, run agFZ_seg for j = 1 epoch. If the end is not a normal epoch end
#   (FVW line present and FR curk = one live region with 5 <= k <= 8), the same input is re-run for j = 2, 3, 4 epochs without
#   cutting, until the end is normal. One output line per real epoch a (the epoch that starts with W_a):
#   a, j-block, nz at its end, V, curk, k' and hi-f of its first START, NGBAD lines, ES-bad, HPRIME/HALT lines, R-window counts,
#   FU misaligned, and the non-width-4 tokens among the last 40 of W_{a+1} (position from the right).
#   The full output of every irregular block is kept as irr_<tag>_<a>.txt; the words as w_<tag>.txt (one line per epoch).
#   (normal needs k >= 5: agFZ_seg's FVMUTK accepts only the tails S5..S8, so an end with n_Z = 4 is run on inside the block.)
# env: FZSEG (default ./seg), FZSTATE (default ./s14.bin). All runs go through runc.sh (nice 19).
cd /tmp/claude-1000/s/446330069410/scratchpad/fz
SEG=${FZSEG:-./seg}; ST=${FZSTATE:-./s14.bin}; R=../runc.sh
K=$1; E=$2; w=$3; nz=$4; a=$5; tag=$6; cp $w cur_${tag}.txt; : > w_${tag}.txt
for e in $(seq 1 $E); do
  awk -v K=$K '{s=NF-K+1; if(s<1)s=1; for(i=s;i<=NF;i++) printf "%s ",$i; print ""}' cur_${tag}.txt > in_${tag}.txt
  ok=0
  for j in 1 2 3 4; do
    (ulimit -v 1000000; ulimit -s unlimited; FVW=1 FVMUT=in_${tag}.txt FVMUTK=$nz $R timeout 3000 $SEG $((13+j)) 4000000000 0 0 0 x_${tag}.bin $ST > out_${tag}.txt 2>&1)
    line=$(grep -a "^FVW a=$((14+j)) " out_${tag}.txt)
    curk=$(grep -a '^FR EPOCH' out_${tag}.txt | tail -1 | sed 's/.*curk://')
    if [ -n "$line" ] && echo "$curk" | awk '{n=0;ok=1; for(i=1;i<=NF;i++){ if($i!=-1){n++; if($i<5||$i>8) ok=0} } exit !(ok&&n==1)}'; then ok=1; break; fi
  done
  [ $ok -eq 0 ] && { echo "a=$a STOP no normal end within 4 epochs curk=[$curk]"; cp out_${tag}.txt irr_${tag}_$a.txt; break; }
  [ $j -gt 1 ] && cp out_${tag}.txt irr_${tag}_$a.txt
  # per-epoch lines of this block
  for i in $(seq 1 $j); do
    ep=$((14+i)); ra=$((a+i-1))
    fs=$(grep -a "^FIRSTSTART a=$((ep-1)) " out_${tag}.txt | sed 's/.* k=\([0-9]*\) .*hi-f=\([0-9]*\).*/k=\1 hf=\2/')
    ck=$(awk -v E=$ep 'BEGIN{cur=14} /^EPOCH a=/{split($2,q,"="); cur=q[2]} /^FR EPOCH/ && cur==E {sub(/.*curk:/,""); print}' out_${tag}.txt | head -1)
    vv=$(awk -v E=$ep 'BEGIN{cur=14} /^EPOCH a=/{split($2,q,"="); cur=q[2]} /^FUVAL/ && cur==E {for(i=1;i<=NF;i++) if($i~/^V=/||$i~/^k=/) printf "%s ",$i}' out_${tag}.txt | head -1)
    st=$(awk -v E=$ep 'BEGIN{cur=14} /^EPOCH a=/{split($2,q,"="); cur=q[2]; if(cur==E){ for(i=1;i<=NF;i++) if($i~/^esbad=/) print $i } }' out_${tag}.txt)
    fh=$(awk -v E=$ep 'BEGIN{cur=14} /^EPOCH a=/{split($2,q,"="); cur=q[2]} /^FH EPOCH/ && cur==E {for(i=1;i<=NF;i++) if($i~/^R[0-9]/) printf "%s ",$i}' out_${tag}.txt)
    ng=$(awk -v E=$ep 'BEGIN{cur=14} /^EPOCH a=/{split($2,q,"="); cur=q[2]} /NGBAD/ && cur==E-1 {n++} END{print n+0}' out_${tag}.txt)
    hv=$(awk -v E=$ep 'BEGIN{cur=14} /^EPOCH a=/{split($2,q,"="); cur=q[2]} /HPRIME|HALT|VISIT-NOT|BADCALL|BADRET|FR CONTENT/ && cur==E-1 {n++} END{print n+0}' out_${tag}.txt)
    mis=$(awk -v E=$ep 'BEGIN{cur=14} /^EPOCH a=/{split($2,q,"="); cur=q[2]} /^FU AL/ && cur==E {for(i=1;i<=NF;i++) if($i~/^misaligned=/) print $i}' out_${tag}.txt | head -1)
    echo "a=$ra blk=$i/$j end:[$vv] curk=[$ck] first:[$fs] ngbad=$ng hv=$hv $st $mis R:[$fh]"
  done
  nz=$(echo "$line" | sed 's/.* nz=\([0-9]*\) .*/\1/'); echo "$line" | cut -d: -f2 > cur_${tag}.txt
  echo "a=$((a+j)) $(cat cur_${tag}.txt)" >> w_${tag}.txt
  echo "   W_$((a+j)) nz=$nz right:" $(awk '{for(i=NF;i>=1&&i>NF-40;i--) if($i!~/^4/) printf "%d:%s ",NF-i,$i; print ""}' cur_${tag}.txt)
  a=$((a+j))
done
rm -f x_${tag}.bin
