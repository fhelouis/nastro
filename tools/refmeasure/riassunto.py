#!/usr/bin/env python3
# FCP NASTRO - riassunto delle misure (JSON di refmeasure o di "nastro suite")
#   python3 -I tools/refmeasure/riassunto.py misure/riferimenti/*.json
import json
import sys


def at(curve, f):
    for x, y in curve:
        if abs(x - f) < 1e-6:
            return y
    return None


def summary(path):
    d = json.load(open(path))
    fr = d["fr_m20"]
    ref = at(fr, 1000)
    rel = [(f, g - ref) for f, g in fr]
    low = [p for p in rel if p[0] <= 300]
    bump = max(low, key=lambda p: p[1])
    out = [f"== {d.get('plugin', path)}  (latenza {d.get('latency_ms', 0):.1f} ms, 1k {ref:+.2f} dB)"]
    out.append("  FR -20: " + " ".join(f"{int(f) if f >= 100 else f:g}:{g:+.1f}" for f, g in rel))
    out.append(f"  bump {bump[1]:+.2f} dB a {bump[0]:g} Hz | 20 Hz {at(fr,20)-ref:+.1f} | 10k {at(fr,10000)-ref:+.1f} | "
               f"16k {at(fr,16000)-ref:+.1f} | 20k {at(fr,20000)-ref:+.1f}")
    fr6 = d.get("fr_m6")
    r6 = at(fr6, 1000) if fr6 else None
    if fr6: out.append(f"  FR -6 rispetto a -20: 100 {at(fr6,100)-r6-(at(fr,100)-ref):+.1f}  5k {at(fr6,5000)-r6-(at(fr,5000)-ref):+.1f}  "
               f"10k {at(fr6,10000)-r6-(at(fr,10000)-ref):+.1f}  16k {at(fr6,16000)-r6-(at(fr,16000)-ref):+.1f}")
    for key in ("thd_100", "thd_1000", "thd_5000"):
        rows = d[key]
        sel = [r for r in rows if r["in"] in (-24, -18, -12, -6, 0, 6, 12)]
        out.append(f"  {key:9s} " + " | ".join(f"{r['in']:+.0f}: g{r['gain']:+.1f} H2{r['h2']:.0f} H3{r['h3']:.0f}" for r in sel))
    if "noise_thirds" not in d:
        return "\n".join(out)
    th = d["noise_thirds"]
    out.append(f"  rumore {d['noise_rms']:.1f} dBFS | 100 {at(th,100):.0f} 1k {at(th,1000):.0f} 5k {at(th,5000):.0f} 10k {at(th,10000):.0f}")
    w = d["wow"]
    out.append(f"  wow/flutter pp {w['pp_pct']:.3f}% rms {w['rms_pct']:.3f}% (f {w['freq']:.2f})")
    env = d["env"]
    a = [g for t, g in env if 1.0 <= t < 1.004]
    b = [g for t, g in env if 1.5 <= t < 1.6]
    c = [g for t, g in env if 2.0 <= t < 2.004]
    e2 = [g for t, g in env if 2.3 > t >= 2.2]
    if a and b and c and e2:
        out.append(f"  inviluppo: salto a 0 dBFS {a[0]:+.1f} -> {sum(b)/len(b):+.1f} dB; ritorno a -24 {c[-1]:+.1f} -> {sum(e2)/len(e2):+.1f}")
    return "\n".join(out)


for p in sys.argv[1:]:
    try:
        print(summary(p))
    except Exception as ex:  # noqa
        print(f"== {p}: {ex}")
