#!/usr/bin/env python3
"""Ablation : memes metriques que comparer.py, pour IRAWP complet et ses variantes (dossiers abl_<variante>_<scenario>).
Livraison = mesures recues / mesures attendues de chaque capteur sur toute la duree
(une mesure envoyee par la replique compte pour son capteur). Usage : python3 comparer_ablation.py <Castalia> <scenarios, ex. BCEF>"""
import re, sys, glob, json, statistics as st
from mesures import lire
def ic(x):
    if not x: return 'n/a'
    return f'{st.mean(x):.3f}±{2.262*st.stdev(x)/len(x)**.5:.3f}' if len(x) == 10 else f'{st.mean(x):.3f}({len(x)} runs)'
for sc in sys.argv[2]:
  for p in ('complet','noreplica','nosecondary','nothermal','nopriority'):
    d = f'{sys.argv[1]}/Simulations/' + (f'pannes_irawp_{sc}' if p == 'complet' else f'abl_{p}_{sc}')
    if not glob.glob(d+'/runs/*/mesures.txt'): continue
    m = json.load(open(d+'/meta.json'))
    rep = {int(k): v for k, v in m['repliques'].items()}
    R = {k: [] for k in ('livre','apres_panne','alertes','med','p95','energie_J','mT','mTmax','mTcap')}
    morts = [int(n) for n in re.findall(r'SN\.node\[(\d+)\]\.ResourceManager\.failAt', open(d+'/omnetpp.ini').read())]
    for f in sorted(glob.glob(d+'/runs/*/Castalia-Trace.txt')):
        t0, got, pris = {}, {}, None
        def recu(t, src, seq):
            got.setdefault((rep.get(src, src), seq), 1000*(t-t0[src, seq]))
        for line in open(f):
            x = re.match(r'(\S+)\s+SN\.node\[(\d+)\]\.(\S+)\s+(.*)', line)
            if not x: continue
            t, n, mod, txt = float(x[1]), int(x[2]), x[3], x[4]
            if (a := re.match(r'Sending packet #(\d+)', txt)): t0[n, int(a[1])] = t
            elif n == 0 and (a := re.match(r'Received packet #(\d+) from node (\d+)', txt)): recu(t, int(a[2]), int(a[1]))
            elif (a := re.match(r'DELIVERED (\d+) (\d+)', txt)): recu(t, int(a[1]), int(a[2]))
        e, tm, tx = lire(f.replace('Castalia-Trace.txt','mesures.txt'), morts); R['energie_J'].append(e); R['mT'].append(1000*tm); R['mTmax'].append(1000*tx)
        R['mTcap'].append(1000*max(float(l.split()[3]) for l in open(f.replace('Castalia-Trace.txt','mesures.txt')) if l.split()[1]=='T' and int(l.split()[2])>1))
        C, N = m['capteurs'], m['paquets']
        R['livre'].append(sum((c, k) in got for c in C for k in range(N))/(len(C)*N))
        k0 = m['panne']*2   # 2 paquets/s
        R['apres_panne'].append(sum((c, k) in got for c in C for k in range(k0, N))/(len(C)*(N-k0)))
        al = [(c, k) for c in m['alertes'] for k in range(m['un_sur']-1, N, m['un_sur'])]
        R['alertes'].append(sum(a in got for a in al)/len(al))
        v = sorted(got.values()) or [float('nan')]; R['med'].append(st.median(v)); R['p95'].append(v[int(.95*len(v))])
    print(sc, f'{p:11}', ' | '.join(f'{k}={ic(v)}' for k, v in R.items()))
