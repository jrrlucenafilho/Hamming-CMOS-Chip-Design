#!/usr/bin/env python3
"""
plot_pat.py - desenha as formas de onda de um arquivo .pat (entrada ou
resultado do asimut) com matplotlib.

Uso (a partir de build/):
    ../scripts/pat/plot_pat.py hamming_res_zd.pat --from 1940 --to 2090 \
                  --signals din emask dout err_single err_double syn \
                  --out ../figuras/sim_simples.png
"""

import sys
import re
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

LINE = re.compile(r"^<\s*(\d+)\s*(ps|ns)>\s*\S*\s*:\s*(.*?)\s*;\s*$")


def parse(path):
    """retorna (nomes, formatos, pontos)"""
    nomes = []
    formatos = {}
    pontos = []
    for line in open(path, errors="replace"):
        if line.startswith(("in ", "out ")):
            f = line.replace(";", " ").split()
            if len(f) >= 2:
                nomes.append(f[1])
                # ultimo campo antes do ';;;' e' o formato (X ou B)
                fmt = [x for x in f if x in ("X", "B", "O", "x", "b", "o")]
                formatos[f[1]] = (fmt[0].upper() if fmt else "X")
            continue
        m = LINE.match(line)
        if m:
            t = int(m.group(1)) / (1000.0 if m.group(2) == "ns" else 1e6)
            if m.group(2) == "ps":
                t = int(m.group(1)) / 1000.0
            vals = m.group(3).split()
            pontos.append((t, vals))
    return nomes, formatos, pontos


def valor(v, fmt="X"):
    """converte '?A5' (hex) ou '?101' (bin) em inteiro (None = don't care)"""
    v = v.lstrip("?*")
    if "*" in v or not v:
        return None
    try:
        return int(v, 2) if fmt == "B" else int(v, 16)
    except ValueError:
        return None


def main():
    path = sys.argv[1]
    t0 = float(sys.argv[sys.argv.index("--from") + 1]) if "--from" in sys.argv else 0
    t1 = float(sys.argv[sys.argv.index("--to") + 1]) if "--to" in sys.argv else 1e9
    sigs = None
    if "--signals" in sys.argv:
        i = sys.argv.index("--signals") + 1
        sigs = []
        while i < len(sys.argv) and not sys.argv[i].startswith("--"):
            sigs.append(sys.argv[i])
            i += 1
    out = "pat.png"
    if "--out" in sys.argv:
        out = sys.argv[sys.argv.index("--out") + 1]

    nomes, formatos, pontos = parse(path)
    pontos = [(t, v) for t, v in pontos if t0 <= t <= t1]
    if not pontos:
        print("sem pontos no intervalo")
        sys.exit(1)

    if not sigs:
        sigs = [n for n in nomes if n not in ("vdd", "vss")]

    idx = {n: i for i, n in enumerate(nomes)}

    n = len(sigs)
    fig, axes = plt.subplots(n, 1, figsize=(7.4, 0.85 * n + 0.8), sharex=True,
                             gridspec_kw={"hspace": 0.55})
    if n == 1:
        axes = [axes]

    for ax, s in zip(axes, sigs):
        if s not in idx:
            continue
        k = idx[s]
        ts, vs = [], []
        for t, vals in pontos:
            if k >= len(vals):
                continue
            v = valor(vals[k], formatos.get(s, "X"))
            if v is None:
                continue
            if ts:
                ts.append(t)
                vs.append(vs[-1])
            ts.append(t)
            vs.append(v)
        ax.step(ts, vs, where="post", lw=1.5, color="#1f4e79")
        ax.set_title(s, loc="left", fontsize=8, family="monospace", pad=3)
        lo, hi = min(vs), max(vs)
        if lo == hi:
            ax.set_ylim(lo - 1, lo + 1)
            ax.set_yticks([lo])
            ax.set_yticklabels([f"{lo:#x}"], fontsize=6)
        else:
            ax.set_ylim(lo - 0.45 * (hi - lo), hi + 0.45 * (hi - lo))
            ax.set_yticks([lo, hi])
            ax.set_yticklabels([f"{lo:#x}", f"{hi:#x}"], fontsize=6)
        ax.grid(alpha=0.25, lw=0.4, axis="x")
        for sp in ("top", "right"):
            ax.spines[sp].set_visible(False)

    axes[-1].set_xlabel("tempo (ns)")
    fig.subplots_adjust(left=0.09, right=0.985, top=0.955, bottom=0.075)
    fig.savefig(out)
    print(f"{out}: {len(sigs)} sinais, {len(pontos)} padrões ({t0}-{t1} ns)")


if __name__ == "__main__":
    main()
