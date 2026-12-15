#!/bin/bash
# Fetches BNS, adds the protocols of this repository and builds.
# Requires OMNeT++ 4.6 (opp_run in PATH) and the Antidote library installed.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
command -v opp_run >/dev/null || { echo "OMNeT++ 4.6 is not in PATH"; exit 1; }
git clone https://github.com/midiacom/BNS-Framework "$HERE/BNS-Framework"
cd "$HERE/BNS-Framework"
git checkout -q 57455255c421c8599cdb3e6b24226d2531feeb5f
git apply "$HERE/patches/bns-changes.patch"
cp -r "$HERE/src/." Castalia/src/
mkdir -p Castalia/Simulations/inter Castalia/Simulations/intra
cp "$HERE"/Simulations/inter/*.py Castalia/Simulations/inter/
cp "$HERE"/Simulations/intra/{omnetpp.ini,run.py} Castalia/Simulations/intra/
cd Castalia
chmod +x makemake bin/*
./makemake
make -j"$(nproc)" MODE=release CFLAGS="-O2 -std=gnu++11 -fpermissive -w -fcommon"
echo "Done. Simulations are in $HERE/BNS-Framework/Castalia/Simulations/{inter,intra}"
