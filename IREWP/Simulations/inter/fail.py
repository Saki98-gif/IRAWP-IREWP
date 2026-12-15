"""Fault-tolerance study. usage: python3 fail.py N REPS"""
import subprocess, random, math, os, sys, csv, statistics as st
from multiprocessing import Pool
from gen import ini
B = os.path.abspath("../../CastaliaBin")
DUR, SIM, HELLO_TIMEOUT = 15.0, 100.0, 3.0
PROTOS = tuple(os.environ.get("PROTOS", "aodv,irewp").split(","))
APS = [(7.5, 7.5), (22.5, 7.5), (7.5, 22.5), (22.5, 22.5)]

def positions(n, rep):
    rng = random.Random(1000 * n + rep)
    return APS + [(rng.uniform(0, 30), rng.uniform(0, 30)) for _ in range(n)]

def schedule(kind, rate, n, rep):
    if rate == 0: return []
    rng = random.Random(f"{kind}-{rate}-{n}-{rep}")
    pos, t, out = positions(n, rep), 10.0, []
    links = [(a, b) for a in range(len(pos)) for b in range(max(a + 1, 4), len(pos)) if math.dist(pos[a], pos[b]) < 7]
    while True:
        t += rng.expovariate(rate / 60.0)
        if t > SIM - 5: return out
        if kind == "relay": out.append(("N", t, t + DUR, rng.randrange(4, len(pos)), 0))
        elif kind == "ap": out.append(("N", t, t + DUR, rng.randrange(0, 4), 0))
        else: out.append(("L", t, t + DUR) + rng.choice(links))

def run(job):
    proto, kind, rate, n, rep = job
    fails = schedule(kind, rate, n, rep)
    name = f"tmp_{proto}_{kind}_{rate}_{rep}"
    open(name + ".ini", "w").write(ini(proto, n, rep))
    open(name + ".fail", "w").write("".join("%s %.3f %.3f %d %d\n" % f for f in fails))
    r = subprocess.run([B, "-u", "Cmdenv", "-f", name + ".ini", f"--seed-set={rep}"], capture_output=True, text=True,
                       env=dict(os.environ, FAILFILE=name + ".fail"), timeout=1200)
    os.remove(name + ".ini"); os.remove(name + ".fail")
    if r.returncode: return dict(job=job, crash=True)
    tx, rx, det, hops = {}, {}, [], []
    for l in r.stdout.splitlines():
        f = l.split(",")
        if f[0] != "EV": continue
        if f[1] == "TX": tx[(int(f[2]), int(f[3]))] = (f[4], float(f[5]))
        elif f[1] == "RX": rx.setdefault((int(f[2]), int(f[3])), float(f[5]))
        elif f[1] == "DET": det.append((int(f[2]), int(f[3]), float(f[4])))
        elif f[1] == "HOP": hops.append((int(f[2]), int(f[3]), int(f[4]), float(f[6])))
    down = lambda node, t: any(k == "N" and a == node and s <= t < e for k, s, e, a, b in fails)
    out = dict(job=job, crash=False)
    out["msg_control"] = r.stdout.count("EV,MSG,0")
    out["msg_data"] = r.stdout.count("EV,MSG,1")
    air, energy = 0.0, []
    for l in r.stdout.splitlines():
        f = l.split(",")
        if f[:2] == ["EV", "MSG"]: air += (int(f[3]) + 15) * 8 / 1024e3          # + about 15 bytes of MAC/PHY header
        elif f[:2] == ["EV", "EN"]: energy.append(float(f[3]))
    out["tx_energy_mJ"] = 3.0 * air                                              # 3 mW transmit power (BANRadio)
    out["node_energy_J"] = st.mean(energy) if energy else float("nan")
    detect, outage, affected = [], {"BE": [], "A1": []}, {"BE": [0, 0], "A1": [0, 0]}
    for k, s, e, a, b in fails:
        hit = [t for o, x, t in det if s <= t < e + 1 and ((x == a and o != a) if k == "N" else {o, x} == {a, b})]
        if hit: detect.append(min(hit) - s)
        # sources whose data crossed the failed element during the 10 s before the failure
        src = {o for u, v, o, t in hops if s - 10 <= t < s and (a in (u, v) if k == "N" else {u, v} == {a, b})}
        src.discard(a if k == "N" else None)
        for o in src:
            for cls in ("BE", "A1"):
                got = [t + rx[(o, q)] for (oo, q), (c, t) in tx.items() if oo == o and c == cls and s <= t < e and (o, q) in rx]
                affected[cls][0] += 1
                if got: affected[cls][1] += 1; outage[cls].append(min(got) - s)
    out["detect_s"] = st.mean(detect) if detect else float("nan")
    out["detected"] = len(detect) / len(fails) if fails else float("nan")
    for cls, label in (("BE", "be"), ("A1", "al")):
        keys = [k for k, (c, t) in tx.items() if c == cls and t < SIM - 2 and not down(k[0], t)]
        d = sorted(rx[k] for k in keys if k in rx)
        out[f"intime_{label}"] = sum(k in rx and rx[k] <= 0.1 for k in keys) / len(keys)   # delivered within 100 ms
        out[f"pdr_{label}"] = sum(k in rx for k in keys) / len(keys)
        out[f"delay_{label}_ms"] = 1000 * st.mean(d) if d else float("nan")
        out[f"p95_{label}_ms"] = 1000 * d[int(0.95 * (len(d) - 1))] if d else float("nan")
        out[f"outage_{label}_s"] = st.mean(outage[cls]) if outage[cls] else float("nan")
        out[f"recovered_{label}"] = affected[cls][1] / affected[cls][0] if affected[cls][0] else float("nan")
    return out

if __name__ == "__main__":
    n, reps = int(sys.argv[1]), int(sys.argv[2])
    first = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    cfg = [("none", 0)] + [(k, r) for k in ("relay", "ap", "link") for r in (1, 3, 6)]
    jobs = [(p, k, r, n, i) for k, r in cfg for p in PROTOS for i in range(first, first + reps)]
    with Pool(os.cpu_count()) as pool: res = pool.map(run, jobs, chunksize=1)
    print("crashed runs:", [x["job"] for x in res if x["crash"]])
    cols = [c for c in next(x for x in res if not x["crash"]) if c not in ("job", "crash")]
    with open(f"failures_N{n}_seed{first}.csv", "w", newline="") as fh:
        w = csv.writer(fh); w.writerow(["proto", "failure", "rate_per_min", "N", "runs"] + cols + [c + "_ci95" for c in cols])
        for k, r in cfg:
            for p in PROTOS:
                grp = [x for x in res if not x["crash"] and x["job"][:3] == (p, k, r)]
                mean, ci = [], []
                for c in cols:
                    v = [x[c] for x in grp if x[c] == x[c]]
                    mean.append(round(st.mean(v), 4) if v else "")
                    ci.append(round(1.96 * st.stdev(v) / len(v) ** .5, 4) if len(v) > 1 else "")
                w.writerow([p, k, r, n, len(grp)] + mean + ci)
    
