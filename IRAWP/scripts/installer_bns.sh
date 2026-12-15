#!/bin/bash
# Installe OMNeT++ 4.6 + BNS (sans Antidote) et lance le test LATOR fourni (50 s).
# Testé étape par étape sur Ubuntu 24.04. Prérequis : g++ make bison flex git perl
# Usage : bash installer_bns.sh   (crée le dossier ./wban)
set -e
mkdir -p wban && cd wban
git clone -q --depth 1 --branch omnetpp-4.6 https://github.com/omnetpp/omnetpp.git omnetpp-4.6
git clone -q --depth 1 https://github.com/midiacom/BNS-Framework.git
export PATH=$PWD/omnetpp-4.6/bin:$PATH LD_LIBRARY_PATH=$PWD/omnetpp-4.6/lib
cd omnetpp-4.6
cp configure.user.dist configure.user
sed -i 's/^#*\s*WITH_TKENV=.*/WITH_TKENV=no/; s/^#*\s*WITH_PARSIM=.*/WITH_PARSIM=no/' configure.user
NO_TCL=1 ./configure
make -j2 MODE=debug base
cd ../BNS-Framework/Castalia
sed -i 's/^EXTOPTS=.*/EXTOPTS=""/' makemake
rm -rf src/node/application/agent src/node/application/manager
chmod +x makemake && ./makemake && make -j2
cp -r Simulations/LATORtest Simulations/essai && cd Simulations/essai
sed -i 's#"Castalia/Simulations/Parameters#"../Parameters#; s#^SN.node\[\*\].TemperatureManager.folderPath.*#SN.node[*].TemperatureManager.folderPath = "."#; s#^sim-time-limit.*#sim-time-limit = 50s#' omnetpp.ini
../../CastaliaBin -u Cmdenv -c General -n ../../src omnetpp.ini > run.log
echo "Termine. Trace : $PWD/Castalia-Trace.txt"
