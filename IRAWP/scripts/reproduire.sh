#!/bin/bash
# Reproduit les resultats de l'article (scenarios A-F, + G pour l'alerte de niveau 0).
# Usage : bash scripts/reproduire.sh <.../BNS-Framework/Castalia>
#   N=1 SCEN="A" bash scripts/reproduire.sh ...   -> essai rapide (1 repetition, scenario A)
#   PROTOS="irawp" ...                           -> un seul protocole
# Prerequis : installer_bns.sh deja execute (OMNeT++ 4.6 + BNS), python3.
set -e
ICI=$(cd "$(dirname "$0")" && pwd); DEPOT=$(dirname "$ICI"); C=$(cd "$1" && pwd); W=$(cd "$C/../.." && pwd)
export PATH=$W/omnetpp-4.6/bin:$PATH LD_LIBRARY_PATH=$W/omnetpp-4.6/lib
cd "$C/.."
git apply --reverse --check "$DEPOT/patches/bns.patch" 2>/dev/null || git apply "$DEPOT/patches/bns.patch"
git apply --reverse --check "$DEPOT/patches/overflow.patch" 2>/dev/null || git apply "$DEPOT/patches/overflow.patch"   # controle de debordement du tampon MAC (desactive par defaut)
mkdir -p "$C/src/node/communication/routing/wbanRouting"
cp "$DEPOT"/src/wbanRouting/* "$C/src/node/communication/routing/wbanRouting/"
cd "$C" && ./makemake > mk.log 2>&1 && make -j2 > make.log 2>&1
cp -r "$DEPOT"/simulations/. "$C/Simulations/"
for p in ${PROTOS:-lator health irawp}; do echo "== $p"; bash "$ICI/lancer.sh" "$C" $p; done
python3 -B "$ICI/comparer.py" "$C" ${SCEN_CMP:-ABCDEF} | tee "$DEPOT/results/resultats_pannes_$(date +%Y%m%d_%H%M).txt"
