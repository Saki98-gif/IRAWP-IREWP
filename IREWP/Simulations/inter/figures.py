import csv, statistics as st, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
N = (30, 60, 90)
R = [r for n in N for r in csv.DictReader(open(f"failures_N{n}_seed500.csv"))]
def val(p, n, groups, c):
    v = [float(r[c]) for r in R if r["proto"] == p and int(r["N"]) == n and r["failure"] in groups and r[c]]
    return st.mean(v) if v else float("nan")
M = [("pdr_al", "Alert delivery ratio (%)", 100), ("pdr_be", "Best-effort delivery ratio (%)", 100),
     ("p95_al_ms", "Alert delay, 95th percentile (ms)", 1), ("outage_al_s", "Alert outage after failure (s)", 1),
     ("msg_control", "Control messages per run", 1), ("tx_energy_mJ", "Transmission energy (mJ)", 1)]
fig, ax = plt.subplots(3, 2, figsize=(10, 11))
for a, (c, title, k) in zip(ax.flat, M):
    for p, label, m in (("aodv", "AODV", "s--"), ("irewp", "IREWP", "o-")):
        a.plot(N, [k * val(p, n, ("relay", "ap", "link"), c) for n in N], m, label=label)
    a.set_title(title); a.set_xticks(N); a.set_xlabel("Number of WBANs"); a.set_ylim(bottom=0); a.grid(alpha=.3); a.legend()
plt.tight_layout(); plt.savefig("comparison_failures.png", dpi=150)
for n in N:
    print("N =", n, "(all failure types, aodv / irewp)")
    for c, *_ in M + [("detect_s",)]:
        g = ("relay", "link") if c == "detect_s" else ("relay", "ap", "link")
        print(f"   {c:13} {val('aodv', n, g, c):.4g} / {val('irewp', n, g, c):.4g}")
