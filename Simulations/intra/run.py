import subprocess, statistics as st, csv, os
B = os.path.abspath("../../CastaliaBin")
REPL = {14: 2, 15: 11}
rows, cover = [], {}
for proto in ("lator", "health", "irawp"):
    for scen in ("nofail", "critical", "sink"):
        for rep in range(5):
            extra = {"nofail": "", "critical": "SN.node[2].Application.failTime = 50\nSN.node[11].Application.failTime = 50\n",
                     "sink": "SN.node[0].Application.failTime = 50\n"}[scen]
            head, sep, tail = open("omnetpp.ini").read().partition("\n[Config ")
            open("tmp.ini", "w").write(head + "\n" + extra + sep + tail)
            r = subprocess.run([B, "-u", "Cmdenv", "-f", "tmp.ini", "-c", proto, f"--seed-set={rep}"], capture_output=True, text=True, timeout=900)
            if r.returncode: raise SystemExit(f"{proto} {scen} crashed:\n" + r.stdout[-1500:] + r.stderr[-1500:])
            tx, rx, act = {}, {}, []
            for l in r.stdout.splitlines():
                if not l.startswith("EV,"): continue
                f = l.split(",")
                if f[1] == "TX": tx[(int(f[2]), int(f[3]))] = (f[4], float(f[5]))
                elif f[1] == "RX": rx.setdefault((int(f[2]), int(f[3])), float(f[5]))
                elif f[1] == "ACT": act.append(float(f[5]))
            if scen == "critical":   # samples of the two critical measurements received after the failure (node or replica)
                got = sum(1 for k in rx if k in tx and tx[k][1] >= 50 and REPL.get(k[0], k[0]) in (2, 11))
                cover.setdefault(proto, []).append(got / 200)
            for cls, types in (("best-effort", ("BE",)), ("alert", ("A1", "A2"))):
                keys = [k for k, v in tx.items() if v[0] in types and (scen == "nofail" or v[1] >= 50)]
                got = [rx[k] for k in keys if k in rx]
                rows.append(dict(proto=proto, scen=scen, rep=rep, cls=cls, sent=len(keys),
                                 pdr=len(got) / len(keys) if keys else float("nan"),
                                 delay_ms=1000 * st.median(got) if got else float("nan"), activations=len(act)))
with open("results.csv", "w", newline="") as fh:
    w = csv.DictWriter(fh, rows[0]); w.writeheader(); w.writerows(rows)
print(f"{'proto':7}{'scenario':10}{'class':12}{'PDR':>7}{'+-':>6}{'med delay ms':>14}{'sent':>7}{'act':>5}")
for p in ("lator", "health", "irawp"):
    for s in ("nofail", "critical", "sink"):
        for c in ("best-effort", "alert"):
            x = [r for r in rows if (r["proto"], r["scen"], r["cls"]) == (p, s, c)]
            v = [r["pdr"] for r in x]; d = [r["delay_ms"] for r in x if r["delay_ms"] == r["delay_ms"]]
            print(f"{p:7}{s:10}{c:12}{st.mean(v):7.3f}{2.776*st.stdev(v)/len(v)**.5:6.3f}{(st.mean(d) if d else float('nan')):14.1f}{st.mean(r['sent'] for r in x):7.0f}{st.mean(r['activations'] for r in x):5.1f}")

print("critical-data coverage after failure:", {p: round(st.mean(v), 3) for p, v in cover.items()})
