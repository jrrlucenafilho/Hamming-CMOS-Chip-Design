#!/usr/bin/env python3
"""
critical_path.py - analise estatica de atraso de um netlist .vst da Alliance.

Le o netlist (.vst), pega o atraso de cada celula do campo "after <N> ps"
dos arquivos .vbe da biblioteca (sxlib) e calcula o caminho critico
(maior soma de atrasos) das entradas para as saidas.

Uso (a partir de build/):
    ../scripts/timing/critical_path.py hamming_top_boog4.vst [--lib $ALLIANCE_TOP/cells/sxlib]

Saida: tabela com os nos (chegada em cada sinal) e o caminho critico
celula por celula. Serve como contra-prova do tempo medido no asimut.
"""

import os
import re
import sys
from collections import defaultdict

CELL_DELAY = {}
INST_RE = re.compile(r"^\s*([A-Za-z_0-9]+)\s*:\s*([A-Za-z_0-9]+)\s*$")
MAP_RE = re.compile(r"^\s*([A-Za-z_0-9]+)\s*=>\s*(.+?)\s*,?\s*$")


def load_cell_delays(lib):
    """atraso (ps) de cada celula, lido do .vbe da biblioteca"""
    for name in os.listdir(lib):
        if not name.endswith(".vbe"):
            continue
        path = os.path.join(lib, name)
        txt = open(path, errors="replace").read()
        # pega o primeiro "after N ps" (ou ns) do arquivo
        m = re.search(r"after\s+([0-9.]+)\s*(ps|ns)", txt)
        if m:
            v = float(m.group(1))
            if m.group(2) == "ns":
                v *= 1000.0
            CELL_DELAY[name[:-4]] = v


def parse_vst(path):
    """retorna lista de (instancia, celula, {pino: sinal})"""
    insts = []
    cur = None
    in_map = False
    for line in open(path, errors="replace"):
        m = INST_RE.match(line)
        if m:
            cur = {"inst": m.group(1), "cell": m.group(2), "pins": {}}
            insts.append(cur)
            in_map = False
            continue
        if "port map" in line:
            in_map = True
            continue
        if in_map:
            if line.strip().startswith(")"):
                in_map = False
                continue
            m = MAP_RE.match(line)
            if m and cur is not None:
                cur["pins"][m.group(1)] = m.group(2)
    return insts


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)

    vst = sys.argv[1]
    lib = os.environ.get("MBK_TARGET_LIB", ".")
    if "--lib" in sys.argv:
        lib = sys.argv[sys.argv.index("--lib") + 1]

    load_cell_delays(lib)
    insts = parse_vst(vst)

    # chegada em cada sinal (ps) e o "pai" que o gerou
    arr = defaultdict(float)     # sinal -> tempo de chegada
    pai = {}                     # sinal -> (instancia, pino de entrada)
    ordem = []

    # entradas do circuito comecam em 0
    for i in insts:
        for p, s in i["pins"].items():
            i["pins"][p] = s.strip()

    pend = list(insts)
    while pend:
        progrediu = False
        for i in list(pend):
            d = CELL_DELAY.get(i["cell"])
            if d is None:
                print(f"aviso: sem atraso para a celula {i['cell']}")
                d = 0.0
            # saidas = pinos q/nq (as entradas sao i, i0, i1, i2...)
            outs = [p for p in i["pins"] if p in ("q", "nq")]
            ins = [p for p in i["pins"] if p not in ("q", "nq", "vdd", "vss")]
            if not outs:
                pend.remove(i)
                continue
            t_max, pior = 0.0, None
            for p in ins:
                t = arr[i["pins"][p]]
                if t >= t_max:
                    t_max, pior = t, p
            t_out = t_max + d
            for p in outs:
                s = i["pins"][p]
                if t_out > arr[s]:
                    arr[s] = t_out
                    pai[s] = (i["inst"], pior, i["cell"], d)
                    if s not in ordem:
                        ordem.append(s)
            pend.remove(i)
            progrediu = True
        if not progrediu:
            break

    # saidas do circuito: pega a pior
    saidas = [s for s in arr if s.startswith(("dout", "err_", "syn", "code", "rx"))
              and "(" not in s]
    saidas = sorted(((v, k) for k, v in arr.items() if k.startswith(("dout", "err_"))),
                    reverse=True)

    print(f"netlist : {vst}")
    print(f"celulas : {len(insts)}")
    print()
    print("chegada nas saidas (ps):")
    for t, s in saidas[:12]:
        print(f"  {s:14s} {t:8.0f}")

    if not saidas:
        print("nenhuma saida encontrada")
        return

    t_max, s_final = saidas[0]
    print()
    print(f"caminho critico: {t_max:.0f} ps  ({t_max/1000:.2f} ns) ate '{s_final}'")
    print()

    s = s_final
    total = 0.0
    linhas = []
    while s in pai:
        inst, pino, cell, d = pai[s]
        iobj = next((x for x in insts if x["inst"] == inst), None)
        s_in = iobj["pins"][pino]
        linhas.append((cell, d, inst, s_in, s))
        total += d
        s = s_in

    print(f"{'celula':>12} {'atraso':>8}  instancia / sinal")
    print("-" * 62)
    for cell, d, inst, s_in, s_out in reversed(linhas):
        print(f"{cell:>12} {d:6.0f} ps  {inst:20s} {s_in:>10} -> {s_out}")
    print("-" * 62)
    print(f"{'TOTAL':>12} {total:6.0f} ps  ({total/1000:.2f} ns)")


if __name__ == "__main__":
    main()
