#!/usr/bin/env python3
"""Cree les configurations de l'etude d'ablation (dossiers abl_<variante>_<scenario>) a partir de pannes_irawp_<scenario>.
Usage : python3 generer_ablation.py <Castalia>   (les dossiers pannes_irawp_* doivent exister dans Simulations/)"""
import os, shutil, sys
S = sys.argv[1] + '/Simulations/'
VARIANTES = {
 'noreplica':   lambda t: t + "\nSN.node[*].Communication.Routing.noReplica = true\n",
 'nosecondary': lambda t: t.replace('secondarySink = true', 'secondarySink = false').replace('MAC.overhear = true', 'MAC.overhear = false'),
 'nothermal':   lambda t: t + "\nSN.node[*].Communication.Routing.thermalAware = false\n",
 'nopriority':  lambda t: t + "\nSN.node[*].Communication.Routing.priorities = false\n"}
for v, f in VARIANTES.items():
    for sc in 'BCEFG':
        if sc == 'G' and v != 'nothermal': continue      # G (test du niveau 0) ne sert qu'a la variante thermique
        src, dst = S + f'pannes_irawp_{sc}', S + f'abl_{v}_{sc}'
        shutil.rmtree(dst, ignore_errors=True); os.makedirs(dst)
        for fn in ('pathLossMap.txt', 'meta.json'): shutil.copy(f'{src}/{fn}', dst)
        open(dst + '/omnetpp.ini', 'w').write(f(open(src + '/omnetpp.ini').read()))
