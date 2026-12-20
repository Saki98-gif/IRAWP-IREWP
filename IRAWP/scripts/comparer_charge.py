#!/usr/bin/env python3
"""Charge croissante (IRAWP, archi 2, sans panne) : FIFO (noprio), priorites (prio), priorites + controle de debordement du tampon MAC (ovf).
Livraison et delai des alertes, part des alertes livrees en moins de 1 s, livraison des donnees ordinaires (best-effort).
Usage : python3 comparer_charge.py <Castalia> [debits...]"""
import re, sys, glob, json, statistics as st
B = sys.argv[1] + '/Simulations/'
def pct(v, q): return v[min(len(v)-1, int(q*len(v)))] if v else float('nan')
for rate in [int(x) for x in (sys.argv[2:] or ["5","10","20","50","100","200"])]:
    for v in ('noprio', 'prio', 'ovf'):
        d = B + f'charge_{v}_{rate}'; m = json.load(open(d + '/meta.json'))
        C, N, one = m['capteurs'], m['paquets'], m['un_sur']; A = set(m['alertes'])
        R = {k: [] for k in ('livre_alertes', 'alertes_1s', 'livre_BE', 'med_alertes', 'p95_alertes')}
        for f in sorted(glob.glob(d + "/runs/*/Castalia-Trace.txt")):
            t0, got = {}, {}
            for line in open(f):
                x = re.match(r'(\S+)\s+SN\.node\[(\d+)\]\.\S+\s+(.*)', line)
                if not x: continue
                t, n, txt = float(x[1]), int(x[2]), x[3]
                if (a := re.match(r'Sending packet #(\d+)', txt)) and n in C: t0.setdefault((n, int(a[1])), t)
                elif n == 0 and (a := re.match(r'Received packet #(\d+) from node (\d+)', txt)):
                    k = (int(a[2]), int(a[1]))
                    if k in t0: got.setdefault(k, 1000*(t - t0[k]))
            isal = lambda c, k: c in A and k % one == one - 1
            al = [(c, k) for c in C for k in range(N) if isal(c, k)]; be = [(c, k) for c in C for k in range(N) if not isal(c, k)]
            va = sorted(got[x] for x in al if x in got); vb = [x for x in be if x in got]
            R['livre_alertes'].append(len(va)/len(al)); R['alertes_1s'].append(sum(1 for x in va if x <= 1000)/len(al))
            R['livre_BE'].append(len(vb)/len(be))
            R['med_alertes'].append(st.median(va) if va else float('nan')); R['p95_alertes'].append(pct(va, .95))
        ic = lambda x: f'{st.mean(x):.3f}±{2.262*st.stdev(x)/len(x)**.5:.3f}' if len(x) > 1 else 'n/a'
        print(f'{rate:3d}/s {v:6}', ' | '.join(f'{k}={ic(x)}' for k, x in R.items()))
