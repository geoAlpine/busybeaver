#!/bin/bash
# agAP_queue.sh (agent AP): run agAP_pe.sh for every line "X k par" of QUEUE not yet in DONE (lines may be appended while it runs).
# usage: agAP_queue.sh QUEUE DONE OUTDIR     K0: D 20, others 0
Q=$1; DN=$2; OD=$3; touch $DN
while true; do
  next=$(while read X k p; do grep -q "^$X $k $p " $DN || { echo "$X $k $p"; break; }; done < $Q)
  [ -z "$next" ] && { sleep 60; [ -f $Q.stop ] && exit 0; continue; }
  set -- $next; K0=0; [ $1 = D ] && K0=20
  ./agAP_pe.sh $1 $2 $3 $K0 $OD >> $DN 2>&1
done
