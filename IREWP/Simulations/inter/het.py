"""Heterogeneous WBANs: 1 in 4 with a weak battery (30 %), 1 in 4 hot (SAR x20). usage: python3 het.py N REPS FIRSTSEED"""
import os, sys, subprocess, csv, statistics as st
os.environ["HET"] = "1"
from multiprocessing import Pool
from gen import ini
import fail
from fail import schedule, B, SIM

def run(job):
    proto, kind, rate, n, rep = job
    fails = schedule(kind, rate, n, rep)
    name = f"tmp_het_{proto}_{kind}_{rate}_{rep}"
    open(name + ".ini", "w").write(ini(proto, n, rep))
    open(name + ".fail", "w").write("".join("%s %.3f %.3f %d %d\n" % f for f in fails))
    r = subprocess.run([B, "-u", "Cmdenv", "-f", name + ".ini", f"--seed-set={rep}"], capture_output=True, text=True,
                       env=dict(os.environ, FAILFILE=name + ".fail"), timeout=1200)
    os.remove(name + ".ini"); os.remove(name + ".fail")
    if r.returncode: return dict(job=job, crash=True)
    tx, rx, load, hot_over, e_weak = {}, {}, {0: 0, 1: 0, 2: 0, 3: 0}, 0, []
    for l in r.stdout.splitlines():
        f = l.split(",")
        if f[0] != "EV": continue
        if f[1] == "TX": tx[(int(f[2]), int(f[3]))] = (f[4], float(f[5]))
        elif f[1] == "RX": rx.setdefault((int(f[2]), int(f[3])), float(f[5]))
        elif f[1] == "HOP":
            me, org = int(f[3]), int(f[4])
            if me >= 4 and me != org: load[me % 4] += 1                      # relayed hops, by class of the relay
        elif f[1] == "ST" and proto.startswith("irewp"):
            node = int(f[2])
            if node % 4 == 1 and float(f[3]) - 37 >= 0.00175: hot_over += 1
    nodes = n                                                                  # WBANs 4 .. n+3 : class sizes
    size = {c: sum(1 for i in range(4, n + 4) if i % 4 == c) for c in range(4)}
    out = dict(job=job, crash=False)
    tot = sum(load.values()) or 1
    out["share_weak"] = load[0] / tot; out["share_hot"] = load[1] / tot; out["share_normal"] = (load[2] + load[3]) / tot
    out["per_node_weak"] = load[0] / size[0]; out["per_node_hot"] = load[1] / size[1]; out["per_node_normal"] = (load[2] + load[3]) / (size[2] + size[3])
    out["hot_over_limit"] = hot_over
    for cls, label in (("BE", "be"), ("A1", "al")):
        keys = [k for k, (c, t) in tx.items() if c == cls and t < SIM - 2]
        d = sorted(rx[k] for k in keys if k in rx)
        out[f"pdr_{label}"] = sum(k in rx for k in keys) / len(keys)
        out[f"delay_{label}_ms"] = 1000 * st.mean(d) if d else float("nan")
        out[f"p95_{label}_ms"] = 1000 * d[int(0.95 * (len(d) - 1))] if d else float("nan")
    return out

if __name__ == "__main__":
    n, reps, first = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3])
    protos = os.environ.get("PROTOS", "irewp").split(",")
    jobs = [(p, k, r, n, rep) for p in protos for (k, r) in (("none", 0), ("relay", 3)) for rep in range(first, first + reps)]
    with Pool(2) as pool: res = pool.map(run, jobs, chunksize=1)
    print("crashed:", [x["job"] for x in res if x["crash"]])
    ok = [x for x in res if not x["crash"]]
    keys = [k for k in ok[0] if k != "job" and k != "crash"]
    with open(f"het_N{n}_seed{first}.csv", "w", newline="") as f:
        w = csv.writer(f); w.writerow(["proto", "failure", "rate", "N", "rep"] + keys)
        for x in ok: w.writerow(list(x["job"]) + [x[k] for k in keys])
