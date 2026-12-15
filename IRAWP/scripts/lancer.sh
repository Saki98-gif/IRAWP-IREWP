#!/bin/bash
# Usage : bash lancer.sh <Castalia> <lator|health|irawp>   (N=nb de repetitions, 10 par defaut ; SCEN="A B C D E F")
for s in ${SCEN:-A B C D E F}; do
  cd "$1/Simulations/pannes_$2_$s"; rm -rf runs; mkdir runs
  for r in $(seq 0 $((${N:-10}-1))); do
    rm -f Castalia-Trace.txt
    ../../CastaliaBin -u Cmdenv -c General -r $r -n ../../src omnetpp.ini > run.log 2>&1 || { echo "ECHEC $2 $s run $r"; grep -m2 '<!>' run.log; }
    mkdir runs/$r; mv Castalia-Trace.txt runs/$r/ 2>/dev/null; grep MESURE run.log > runs/$r/mesures.txt
  done
  cd - >/dev/null
done
