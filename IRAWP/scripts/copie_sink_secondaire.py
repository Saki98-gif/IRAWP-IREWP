#!/usr/bin/env python3
"""Part des paquets recus par le sink principal (avant la panne, t < 250 s) dont le sink secondaire a aussi garde une copie.
Usage : python3 copie_sink_secondaire.py <Castalia> <scenario> """
import re, sys, glob
for f in sorted(glob.glob(f'{sys.argv[1]}/Simulations/pannes_irawp_{sys.argv[2]}/runs/*/Castalia-Trace.txt')):
    P, S = set(), set()
    for l in open(f):
        x = re.match(r'(\S+)\s+SN\.node\[(\d+)\]\.\S+\s+(GOT|SYNCED) (\d+) (\d+)', l)
        if not x or float(x[1]) >= 250: continue
        if x[3] == 'GOT' and x[2] == '0': P.add((x[4], x[5]))
        elif x[3] == 'SYNCED' and x[2] == '1': S.add((x[4], x[5]))
    print(f.split('/')[-2], f'{100*len(P & S)/len(P):.1f} %')
