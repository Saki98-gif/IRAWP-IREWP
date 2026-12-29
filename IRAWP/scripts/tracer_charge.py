#!/usr/bin/env python3
"""Trace la figure 'montee en charge' (Figure_7) avec barres d'erreur (IC 95 %, 10 runs).
Usage : python3 scripts/tracer_charge.py [results/resultats_charge.txt] [figures/Figure_7.pdf]"""
import re, sys
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt

src = sys.argv[1] if len(sys.argv) > 1 else 'results/resultats_charge.txt'
out = sys.argv[2] if len(sys.argv) > 2 else 'figures/Figure_7.pdf'
D = {}  # (variante) -> {metrique: [(debit, moyenne, ic)]}
for l in open(src):
    m = re.match(r'\s*(\d+)/s\s+(\w+)\s+(.*)', l)
    if not m: continue
    rate, var = int(m[1]), m[2]
    for k, mu, ic in re.findall(r'(\w+)=([\d.]+)±([\d.]+)', m[3]):
        D.setdefault(var, {}).setdefault(k, []).append((rate, float(mu), float(ic)))

style = {'noprio': ('FIFO', '#888888', 'o', -0.04), 'prio': ('Priorities', '#1f77b4', 's', 0.0),
         'ovf': ('Priorities + overflow control', '#d62728', '^', 0.04)}
panels = [('livre_alertes', 'Alerts delivered (fraction)', False), ('alertes_1s', 'Alerts delivered within 1 s (fraction)', False),
          ('livre_BE', 'Best-effort delivered (fraction)', False), ('med_alertes', 'Median alert delay (ms)', True)]
fig, axs = plt.subplots(1, 4, figsize=(15, 3.4))
for ax, (k, lab, log) in zip(axs, panels):
    for v, (name, c, mk, dx) in style.items():
        p = D[v][k]
        x = [r * 10 ** dx for r, _, _ in p]
        ax.errorbar(x, [m for _, m, _ in p], yerr=[e for _, _, e in p], color=c, marker=mk, ms=4, lw=1.2, capsize=2, label=name)
    ax.set_xscale('log'); ax.set_xticks([5, 10, 20, 50, 100, 200]); ax.set_xticklabels([5, 10, 20, 50, 100, 200])
    if log: ax.set_yscale('log')
    ax.set_xlabel('Rate per sensor (packets/s)'); ax.set_ylabel(lab); ax.grid(alpha=.3, which='both', lw=.4)
axs[0].legend(fontsize=7, loc='lower left')
fig.tight_layout(); fig.savefig(out); print('ecrit', out)
