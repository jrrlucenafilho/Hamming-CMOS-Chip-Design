#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
make_demo.py - recorta duas janelas de um arquivo de resultado do asimut e
grava os padrões usados nas capturas do xpat (Figuras 3 e 5).

    hamming_demo.pat   1940 a 2090 ns   (erro simples na palavra 0xA)
    hamming_demo2.pat  8770 a 8920 ns   (erro duplo na palavra 0xA)

Uso (a partir de build/):
    ../scripts/pat/make_demo.py [hamming_res_zd.pat]
"""

import re
import sys

ORIGEM = sys.argv[1] if len(sys.argv) > 1 else "hamming_res_zd.pat"

JANELAS = [
    ("hamming_demo.pat", 1940, 2090, "erro simples"),
    ("hamming_demo2.pat", 8770, 8920, "erro duplo"),
]

linhas = open(ORIGEM, errors="replace").read().splitlines()

cabecalho, padroes = [], []
for linha in linhas:
    if linha.startswith("<"):
        padroes.append(linha)
    elif not padroes:
        cabecalho.append(linha)


def tempo_ps(linha):
    m = re.match(r"<\s*(\d+)\s*(ps|ns)>", linha)
    valor = int(m.group(1))
    return valor if m.group(2) == "ps" else valor * 1000


for nome, inicio, fim, descricao in JANELAS:
    selecao = [p for p in padroes if inicio * 1000 <= tempo_ps(p) <= fim * 1000]
    with open(nome, "w") as f:
        f.write("\n".join(cabecalho + [""] + selecao + ["end;"]) + "\n")
    print(f"{nome}: {len(selecao):2d} padroes ({inicio}-{fim} ns, {descricao})")
