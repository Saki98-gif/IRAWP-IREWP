#!/usr/bin/env python3
"""Livraison au cours du temps, scenario H (panne du sink a t = 250 s).
Une mesure est comptee a son instant d'EMISSION ; elle est livree si elle arrive (meme plus tard)
au sink principal ou secondaire. Moyenne et IC 95 % sur 10 runs.
Usage : python3 tracer_temps.py <Castalia> [dossier de sortie]"""
import re, sys, glob, json, statistics as st
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
C, out = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else '.'
plt.rcParams.update({'font.size': 8, 'pdf.fonttype': 42})
STY = [('lator', 'LATOR', '#2a78d6', '--'), ('health', 'HEALTH', '#1baf7a', '-.'), ('irawp', 'IRAWP', '#eda100', '-')]
def run(f, m):
    rep = {int(k): v for k, v in m['repliques'].items()}
    t0, got, takeover = {}, set(), None
    for line in open(f):
        x = re.match(r'(\S+)\s+SN\.node\[(\d+)\]\.\S+\s+(.*)', line)
        if not x: continue
        t, n, txt = float(x[1]), int(x[2]), x[3]
        if a := re.match(r'Sending packet #(\d+)', txt): t0[n, int(a[1])] = t
        elif n == 0 and (a := re.match(r'Received packet #(\d+) from node (\d+)', txt)): got.add((rep.get(int(a[2]), int(a[2])), int(a[1])))
        elif a := re.match(r'DELIVERED (\d+) (\d+)', txt): got.add((rep.get(int(a[1]), int(a[1])), int(a[2])))
        elif txt.startswith('TAKEOVER'): takeover = t
    return t0, got, takeover
data, take = {}, []
for p, *_ in STY:
    d = f'{C}/Simulations/pannes_{p}_H'; m = json.load(open(d + '/meta.json'))
    fs = sorted(glob.glob(d + '/runs/*/Castalia-Trace.txt')); assert len(fs) == 10, (p, len(fs))
    data[p] = []
    for f in fs:
        t0, got, tk = run(f, m); data[p].append(got)
        if tk: take.append(tk - m['panne'])
        if p == 'irawp' and f is fs[0]:
            s = m['capteurs'][0]; start = t0[s, 0]; print('premiere emission', start, 'periode', t0[s, 1] - start)
    capteurs, N, panne = m['capteurs'], m['paquets'], m['panne']
def serie(p, a, b, w):
    xs, ys, es = [], [], []
    for i in range(int((b - a) / w)):
        lo = a + i * w
        ks = [k for k in range(N) if lo <= start + k / 2 < lo + w]
        if not ks: continue
        v = [100 * sum((c, k) in g for c in capteurs for k in ks) / (len(capteurs) * len(ks)) for g in data[p]]
        xs.append(lo + w / 2); ys.append(st.mean(v)); es.append(2.262 * st.stdev(v) / len(v) ** .5)
    return xs, ys, es
fg, axs = plt.subplots(2, 1, figsize=(6.3, 4.6))
for ax, (a, b, w, titre) in zip(axs, [(0, 500, 5, '(a) Whole run, 5 s bins'), (240, 270, 1, '(b) Around the sink failure, 1 s bins')]):
    for p, name, c, ls in STY:
        x, y, e = serie(p, a, b, w)
        ax.fill_between(x, [i - j for i, j in zip(y, e)], [i + j for i, j in zip(y, e)], color=c, alpha=.25, lw=0)
        ax.plot(x, y, color=c, ls=ls, lw=1.6, label=name)
        if w == 1:
            print(name, ' '.join(f'{t:.0f}:{v:.0f}' for t, v in zip(x, y)))
        else:
            print(name, 'avant', round(st.mean([v for t, v in zip(x, y) if t < 245]), 1), 'apres', round(st.mean([v for t, v in zip(x, y) if t > 260]), 1))
    ax.axvline(panne, color='#222222', lw=.8, ls=':')
    ax.text(panne, 103, ' sink failure', fontsize=7, va='bottom')
    ax.set_title(titre, loc='left', fontsize=8, pad=12); ax.set_ylim(-3, 103); ax.set_xlim(a, b)
    ax.set_ylabel('Delivery ratio (%)'); ax.grid(axis='y', color='#dddddd', lw=.6)
    for s in ('top', 'right'): ax.spines[s].set_visible(False)
axs[1].set_xlabel('Time the measurement was sent (s)')
fg.legend(*axs[0].get_legend_handles_labels(), loc='upper center', ncol=3, frameon=False)
fg.tight_layout(rect=(0, 0, 1, .95), h_pad=1.5)
fg.savefig(out + '/res_delivery_time.pdf'); fg.savefig(out + '/res_delivery_time.png', dpi=250)
print('reprise (s) min/moy/max', round(min(take), 2), round(st.mean(take), 2), round(max(take), 2), len(take))
