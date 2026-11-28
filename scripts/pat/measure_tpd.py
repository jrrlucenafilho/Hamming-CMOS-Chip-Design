#!/usr/bin/env python3
"""
measure_tpd.py - mede o atraso de propagacao a partir do arquivo de
resultado do ASIMUT com sinais "spy".

Uso (a partir de build/):
    ../scripts/pat/measure_tpd.py hamming_delay_res.pat [--csv saida.csv]

O arquivo de resultado do asimut tem duas especies de linhas:

    <    3900000 ps>                                : 1 0 6 42 ...
    <    3907000 ps>spy34_spy22                     : 1 0 6 42 ...

As linhas SEM rotulo sao as trocas de entrada (padroes do .pat de
estimulo); as linhas COM rotulo sao eventos de saida observados (spy).
Para cada troca de entrada em T, o atraso de propagacao e'
    t_pd = (data do ultimo evento de saida antes da proxima troca) - T
"""

import re
import sys
import csv

LINE = re.compile(r"^<\s*(\d+)\s*ps>\s*(\S*)\s*:")


def parse(path):
    padroes = []      # (tempo_ps, rotulo)
    eventos = []      # (tempo_ps, rotulo)
    with open(path, errors="replace") as f:
        for line in f:
            m = LINE.match(line)
            if not m:
                continue
            t = int(m.group(1))
            rot = m.group(2)
            (eventos if "spy" in rot else padroes).append((t, rot))
    return padroes, eventos


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)

    path = sys.argv[1]
    padroes, eventos = parse(path)

    # tempo de cada troca de entrada (as linhas de padrao sao os estimulos)
    tempos = sorted({t for t, _ in padroes})
    if not tempos:
        print("nenhum padrao encontrado")
        sys.exit(1)

    resultados = []
    for i, t in enumerate(tempos):
        t_fim = tempos[i + 1] if i + 1 < len(tempos) else t + 10 ** 12
        ev = [(te, r) for te, r in eventos if t < te < t_fim]
        if not ev:
            continue
        t_ultimo, rot = max(ev)
        resultados.append((t, t_ultimo - t, t_ultimo, rot))

    if not resultados:
        print("nenhum evento de saida encontrado")
        sys.exit(1)

    print(f"arquivo: {path}")
    print(f"transicoes analisadas: {len(resultados)}")
    print()
    print(f"{'T (ns)':>10} {'t_pd (ns)':>10}  ultimo evento")
    print("-" * 55)
    for t, d, tu, rot in resultados:
        print(f"{t / 1000.0:10.1f} {d / 1000.0:10.3f}  {tu / 1000.0:10.1f} ns  {rot}")

    t_max = max(resultados, key=lambda r: r[1])
    print()
    print(f"t_pd MAXIMO = {t_max[1] / 1000.0:.3f} ns "
          f"(entrada em {t_max[0] / 1000.0:.1f} ns, saida em {t_max[2] / 1000.0:.1f} ns)")
    print(f"f_max = 1/t_pd = {1000.0 / (t_max[1] / 1000.0):.1f} MHz")

    if "--csv" in sys.argv:
        out = sys.argv[sys.argv.index("--csv") + 1]
        with open(out, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["t_entrada_ns", "t_pd_ns", "ultimo_evento", "sinal"])
            for t, d, tu, rot in resultados:
                w.writerow([t / 1000.0, d / 1000.0, tu / 1000.0, rot])
        print(f"\nCSV: {out}")


if __name__ == "__main__":
    main()
