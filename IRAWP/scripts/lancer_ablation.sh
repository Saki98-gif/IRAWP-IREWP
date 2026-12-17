#!/bin/bash
# Usage : bash lancer_ablation.sh <Castalia>   (17 dossiers x 10 repetitions, environ 1 h ; N=nb de repetitions)
for d in "$1"/Simulations/abl_*; do
  cd "$d"; rm -rf runs; mkdir runs
  for r in $(seq 0 $((${N:-10}-1))); do
    rm -f Castalia-Trace.txt
    ../../CastaliaBin -u Cmdenv -c General -r $r -n ../../src omnetpp.ini > run.log 2>&1 || echo "ECHEC $d $r"
    mkdir runs/$r; mv Castalia-Trace.txt runs/$r/ 2>/dev/null; grep MESURE run.log > runs/$r/mesures.txt
  done
done
