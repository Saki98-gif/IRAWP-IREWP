#!/usr/bin/env python3
"""Trace res_delivery.pdf, res_alerts.pdf et res_temperature.pdf (scenarios A-F et H) a partir de
results/resultats_pannes.txt (A-F) et results/resultats_pannes_H.txt (H).
Usage : python3 tracer_figures.py <dossier results> <dossier de sortie>"""
import re, sys, os
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib import font_manager as fm
res, out = sys.argv[1], sys.argv[2]
for f in fm.findSystemFonts():
    if 'Inter-' in os.path.basename(f) and 'Display' not in f: fm.fontManager.addfont(f)
plt.rcParams.update({'font.family': 'Inter', 'font.size': 8, 'pdf.fonttype': 42, 'hatch.linewidth': 0.6})
D = {}
for fn in ('resultats_pannes.txt', 'resultats_pannes_H.txt'):
    for l in open(os.path.join(res, fn), encoding='utf-8'):
        m = re.match(r'([A-H]) (lator|health|irawp)\s+(.*)', l)
        if m:
            for k, v, e in re.findall(r'(\w+)=([\d.]+)±([\d.]+)', m[3]): D[(m[1], m[2], k)] = (float(v), float(e))
SC = ['A', 'B', 'C', 'D', 'E', 'F', 'H']
LAB = {'A': 'Arch1, no failure', 'B': 'Arch1, sensors', 'C': 'Arch1, sink', 'D': 'Arch2, no failure',
       'E': 'Arch2, sensor', 'F': 'Arch2, sink', 'H': 'Arch1, sink\n(Level 2 alerts)'}
STY = [('lator', 'LATOR', '#2a78d6', ''), ('health', 'HEALTH', '#1baf7a', '///'), ('irawp', 'IRAWP', '#eda100', '..')]
def fig(key, ylabel, fname, scale=1, ymax=None, yticks=None, ylim=None):
    fg, ax = plt.subplots(figsize=(6.3, 2.9))
    w = 0.26
    for i, (p, name, c, h) in enumerate(STY):
        xs = [j + (i - 1) * (w + 0.015) for j in range(len(SC))]
        v = [D[(s, p, key)][0] * scale for s in SC]; e = [D[(s, p, key)][1] * scale for s in SC]
        ax.bar(xs, v, w, yerr=e, color=c, hatch=h, edgecolor='#222222', linewidth=0.5, label=name,
               error_kw=dict(ecolor='black', elinewidth=0.9, capsize=1.8, capthick=0.9), zorder=3)
    ax.set_xticks(range(len(SC))); ax.set_xticklabels([f'{s}\n{LAB[s]}' for s in SC], fontsize=7)
    ax.set_ylabel(ylabel); ax.set_xlim(-0.6, len(SC) - 0.4)
    if ylim: ax.set_ylim(*ylim)
    if yticks is not None: ax.set_yticks(yticks)
    ax.yaxis.grid(True, color='#dddddd', linewidth=0.6, zorder=0); ax.set_axisbelow(True)
    for s in ('top', 'right'): ax.spines[s].set_visible(False)
    ax.tick_params(axis='x', length=2)
    ax.legend(loc='upper center', bbox_to_anchor=(0.5, 1.16), ncol=3, frameon=False, handlelength=2.2, columnspacing=2)
    fg.tight_layout(); fg.savefig(os.path.join(out, fname)); plt.close(fg)
os.makedirs(out, exist_ok=True)
fig('livre', 'Delivery ratio (%)', 'res_delivery.pdf', 100, ylim=(0, 100), yticks=range(0, 101, 20))
fig('alertes', 'Alert delivery ratio (%)', 'res_alerts.pdf', 100, ylim=(0, 108), yticks=range(0, 101, 20))
fig('mTcap', 'Sensor temperature rise ($10^{-3}$ °C)', 'res_temperature.pdf', 1, ylim=(0, 0.5), yticks=[0, .1, .2, .3, .4, .5])
