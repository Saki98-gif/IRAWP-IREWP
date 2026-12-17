#!/usr/bin/env python3
"""Cree les dossiers charge_{prio,noprio}_R a partir de pannes_irawp_D (R paquets/s par capteur).
R<=20 : 105 s, 10 repetitions ; R>=50 : 35 s, 5 repetitions. noprio = priorities=false.
Usage : python3 generer_charge.py <Castalia>"""
import os, re, sys, json, shutil
S = sys.argv[1] + '/Simulations/'
for R in (5, 10, 20, 50, 100, 200):
    n, T = (100, 105) if R <= 20 else (30, 35)
    for v in ('prio', 'noprio'):
        d = S + f'charge_{v}_{R}'; os.makedirs(d, exist_ok=True)
        t = open(S + 'pannes_irawp_D/omnetpp.ini').read()
        t = re.sub(r'packet_rate\s*=\s*2\b', f'packet_rate = {R}', t)
        t = re.sub(r'maxPackets\s*=\s*1000', f'maxPackets = {R*n}', t)
        t = re.sub(r'sim-time-limit\s*=\s*505s', f'sim-time-limit = {T}s', t)
        if v == 'noprio': t += '\nSN.node[*].Communication.Routing.priorities = false\n'
        open(d + '/omnetpp.ini', 'w').write(t)
        shutil.copy(S + 'pannes_irawp_D/pathLossMap.txt', d)
        m = json.load(open(S + 'pannes_irawp_D/meta.json')); m['paquets'] = R*n; m['panne'] = 0
        json.dump(m, open(d + '/meta.json', 'w'))
