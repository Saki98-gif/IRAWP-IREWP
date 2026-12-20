#!/bin/bash
# Usage : bash lancer_charge.sh <Castalia> [debits] ; N = repetitions (10 par defaut)
# Lance charge_{noprio,prio,ovf}_<debit> (cree par generer_charge.py), traces dans <dossier>/runs/<r>/.
C=$(cd "$1" && pwd)
for R in ${2:-5 10 20 50 100 200}; do for v in noprio prio ovf; do
  cd "$C/Simulations/charge_${v}_$R" || exit 1; rm -rf runs; mkdir runs
  for r in $(seq 0 $((${N:-10}-1))); do
    rm -f Castalia-Trace.txt
    ../../CastaliaBin -u Cmdenv -c General -r $r -n ../../src omnetpp.ini > run.log 2>&1 || echo "ECHEC $v $R run $r"
    mkdir runs/$r; mv Castalia-Trace.txt runs/$r/
  done
done; done
