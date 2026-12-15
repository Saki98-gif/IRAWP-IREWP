#!/usr/bin/env python3
"""Ajustement PL(d) = a + b*log10(d) sur les liaisons mesurees fournies par BNS (modele radio ESTIME de l'article).
Usage : python3 ajuster_affaiblissement.py <dossier BNS-Framework/Castalia>
Sert de base aux constantes 60.0 + 19.1*log10(d) de generer_scenarios.py."""
import math, sys, os
castalia = sys.argv[1]

# Ajustement PL(d) = a + b*log10(d) sur les 15 liaisons mesurees fournies par BNS
REF = [(-0.15,0.95),(0.32,0.85),(-0.32,0.85),(0.10,0.15),(-0.10,0.15),(0.0,1.35)]  # positions supposees
X, Y = [], []
for line in open(os.path.join(castalia,'Simulations/Parameters/WirelessChannel/BANmodels/pathLossMap.txt')):
    if '>' not in line or line.startswith('#'): continue
    s, rest = line.split('>')
    for item in rest.strip().split(','):
        d, pl = item.split(':')
        if int(d) > int(s):
            X.append(math.log10(math.dist(REF[int(s)], REF[int(d)]))); Y.append(float(pl))
mx, my = sum(X)/len(X), sum(Y)/len(Y)
b = sum((x-mx)*(y-my) for x,y in zip(X,Y))/sum((x-mx)**2 for x in X); a = my-b*mx
rms = math.sqrt(sum((y-a-b*x)**2 for x,y in zip(X,Y))/len(X))
print(f'PL(d) = {a:.1f} + {b:.1f} log10(d) dB, erreur quadratique {rms:.1f} dB sur {len(X)} liaisons')

