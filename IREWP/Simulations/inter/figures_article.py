#!/usr/bin/env python3
"""Figures IREWP de l'article, a partir des CSV de resultats.
Usage : python3 figures_article.py [dossier des CSV] [dossier de sortie]"""
import os, sys, csv
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt

ICI = os.path.dirname(os.path.abspath(__file__))
SRC = sys.argv[1] if len(sys.argv) > 1 else ICI
OUT = sys.argv[2] if len(sys.argv) > 2 else SRC
os.makedirs(OUT, exist_ok=True)
plt.rcParams.update({'font.size': 8, 'pdf.fonttype': 42, 'axes.spines.top': False,
                     'axes.spines.right': False, 'axes.axisbelow': True, 'legend.frameon': False})
C = {'aodv': '#b5733a', 'irewp': '#2f5d80'}
NOM = {'aodv': 'AODV', 'irewp': 'IREWP'}
ST = {'aodv': ('s', '--'), 'irewp': ('o', '-')}
NS = [30, 60, 90]
TYPES = ['relay', 'ap', 'link']
TITRES = ['Relay', 'Access\npoint', 'Link']

def lire(nom):
    for d in (SRC, os.path.join(SRC, 'ablation')):
        f = os.path.join(d, nom)
        if os.path.exists(f):
            return list(csv.DictReader(open(f)))
    sys.exit('Fichier introuvable : ' + nom)

D = {n: lire(f'failures_N{n}_seed500.csv') for n in NS}

def sel(n, p, types):
    r = [x for x in D[n] if x['proto'] == p and x['failure'] in types]
    assert r, (n, p, types, 'aucune ligne (fichier ecrase par l ablation ?)')
    return r

def moy(rows, k):
    return sum(float(x[k]) for x in rows) / len(rows)

def ic(rows, k):  # IC 95 % combine sur plusieurs conditions supposees independantes
    return sum(float(x[k + '_ci95'] or 0) ** 2 for x in rows) ** .5 / len(rows)

def finir(fig, ax, nom, haut=.92):
    for a in fig.axes:
        a.grid(axis='y', color='#dddddd', lw=.6)
    fig.legend(*ax.get_legend_handles_labels(), loc='upper center', ncol=2)
    fig.tight_layout(rect=(0, 0, 1, haut))
    fig.savefig(f'{OUT}/{nom}.pdf'); fig.savefig(f'{OUT}/{nom}.png', dpi=200)
    plt.close(fig)

def courbe(ax, x, rows, k, p, ech=1, decal=0):
    ax.errorbar([v + decal for v in x], [moy(r, k) * ech for r in rows],
                [ic(r, k) * ech for r in rows], color=C[p], marker=ST[p][0], ls=ST[p][1],
                ms=3.5, lw=1.4, capsize=2, label=NOM[p])

# 1. sans panne : delais, energie, messages de controle
fig, axs = plt.subplots(2, 2, figsize=(6.3, 4.6))
for ax, (k, ech, t, y) in zip(axs.flat, [
        ('delay_al_ms', 1, '(a) Delay of alerts', 'Average delay (ms)'),
        ('delay_be_ms', 1, '(b) Delay of best-effort messages', 'Average delay (ms)'),
        ('tx_energy_mJ', 1, '(c) Estimated transmission energy', 'Energy per run (mJ)'),
        ('msg_control', .001, '(d) Control messages', 'Messages (\u00d71000)')]):
    for p in C:
        courbe(ax, NS, [sel(n, p, ['none']) for n in NS], k, p, ech, -.6 if p == 'aodv' else .6)
    ax.set_title(t, loc='left'); ax.set_ylabel(y); ax.set_xticks(NS); ax.set_ylim(bottom=0)
    ax.set_xlabel('Number of WBANs')
finir(fig, axs[0, 0], 'res_no_failure', .94)

# 2. taux de perte sous pannes
fig, axs = plt.subplots(1, 2, figsize=(6.3, 2.6), sharey=True)
for ax, (k, t) in zip(axs, [('pdr_al', '(a) Alerts'), ('pdr_be', '(b) Best-effort messages')]):
    for p in C:
        r = [sel(n, p, TYPES) for n in NS]
        ax.errorbar(NS, [100 * (1 - moy(v, k)) for v in r], [100 * ic(v, k) for v in r],
                    color=C[p], marker=ST[p][0], ls=ST[p][1], ms=3.5, capsize=2, label=NOM[p])
    ax.set_title(t, loc='left'); ax.set_xticks(NS); ax.set_xlabel('Number of WBANs'); ax.set_ylim(bottom=0)
axs[0].set_ylabel('Messages lost (%)')
finir(fig, axs[0], 'res_loss', .9)

# 3. livraison des alertes selon le taux de panne, 60 WBANs
fig, axs = plt.subplots(1, 3, figsize=(6.3, 2.4), sharey=True)
for ax, ty, t in zip(axs, TYPES, ['(a) Relay failures', '(b) Access point failures', '(c) Link failures']):
    for p in C:
        r = [sel(60, p, ['none'])] + [[x for x in sel(60, p, [ty]) if float(x['rate_per_min']) == q] for q in (1, 3, 6)]
        courbe(ax, [0, 1, 3, 6], r, 'pdr_al', p, 100)
    ax.set_title(t, loc='left'); ax.set_xticks([0, 1, 3, 6]); ax.set_xlabel('Failures per minute'); ax.set_ylim(0, 105)
axs[0].set_ylabel('Alerts delivered (%)')
finir(fig, axs[0], 'res_delivery_rate', .9)

# 4. reprise du service, 60 WBANs
fig, axs = plt.subplots(1, 3, figsize=(6.3, 2.5))
for ax, (k, ech, t, y) in zip(axs, [
        ('recovered_al', 100, '(a) Alert sources recovering', 'Sources (%)'),
        ('outage_al_s', 1, '(b) Interruption, alerts', 'Time (s)'),
        ('outage_be_s', 1, '(c) Interruption, best-effort', 'Time (s)')]):
    for p, dx in (('aodv', -.2), ('irewp', .2)):
        v = [moy(sel(60, p, [ty]), k) * ech for ty in TYPES]
        b = ax.bar([i + dx for i in range(3)], v, .4, color=C[p], label=NOM[p])
        if ech == 100:
            txt = ['100' if x >= 99.95 else (f'{x:.1f}' if x >= 99 else f'{x:.0f}') for x in v]
        else:
            txt = [f'{x:.1f}' for x in v]
        ax.bar_label(b, txt, fontsize=6, padding=1)
    ax.set_title(t, loc='left', fontsize=7.5); ax.set_xticks(range(3), TITRES); ax.set_ylabel(y)
    ax.set_ylim(0, 112 if ech == 100 else 6.5)
finir(fig, axs[0], 'res_recovery', .9)

# 5. WBANs heterogenes
H = [x for x in lire('het_N60_seed500.csv') if x['failure'] == 'none']
ORDRE = ['aodv', 'irewp_nocost', 'irewp_nothermal', 'irewp']
fig, axs = plt.subplots(1, 2, figsize=(6.3, 2.6), sharey=True)
for ax, (k, t) in zip(axs, [('share_weak', '(a) Through weak WBANs'), ('share_hot', '(b) Through hot WBANs')]):
    for i, p in enumerate(ORDRE):
        v = [100 * float(x[k]) for x in H if x['proto'] == p]
        m = sum(v) / len(v)
        e = 2.262 * (sum((x - m) ** 2 for x in v) / (len(v) - 1) / len(v)) ** .5  # 10 repetitions
        ax.bar(i, m, .65, yerr=e, capsize=2, color=C.get(p, '#a5b6c6'))
        ax.annotate(f'{m:.1f}', (i, m + e), xytext=(0, 2), textcoords='offset points', ha='center', fontsize=6)
    ax.axhline(25, color='#555555', ls='--', lw=.8); ax.set_title(t, loc='left'); ax.grid(axis='y', color='#dddddd', lw=.6)
    ax.set_xticks(range(4), ['AODV', 'No cost\nfunction', 'No temp.\nterm', 'IREWP']); ax.set_ylim(0, 55)
axs[0].set_ylabel('Share of relayed hops (%)')
fig.tight_layout(); fig.savefig(f'{OUT}/res_heterogeneous.pdf'); fig.savefig(f'{OUT}/res_heterogeneous.png', dpi=200)
print('Figures ecrites dans', OUT)
