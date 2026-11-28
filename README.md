# Hamming (7,4) SECDED em CMOS

![layout do circuito](docs/img/banner.png)

![VHDL](https://img.shields.io/badge/VHDL-dataflow-1f6feb?style=flat-square)
![Alliance](https://img.shields.io/badge/Alliance-5.0-6e7781?style=flat-square)
![DRC](https://img.shields.io/badge/DRC-0%20erros-2da44e?style=flat-square)
![LVS](https://img.shields.io/badge/LVS-id%C3%AAntico-2da44e?style=flat-square)
![atraso](https://img.shields.io/badge/t_pd-8%2C0%20ns-d29922?style=flat-square)
![fmax](https://img.shields.io/badge/f_max-125%20MHz-d29922?style=flat-square)

Circuito corretor de erros escritos em VHDL, sintetizado na biblioteca `sxlib`,
roteado e verificado no Alliance 5.0. Do código ao layout com DRC e LVS limpos,
medindo o atraso do caminho crítico em duas abordagens independentes.

Este é o trabalho final da disciplina de Introdução à Microeletrônica
(DSC/CI, UFPB). O [relatório](relatorio/relatorio.pdf) tem 14 páginas e
explica cada etapa.

## O que o circuito faz

Recebe 4 bits de dado, transmite 8 bits e devolve o dado corrigido quando um
único bit chega trocado. Detecta, sem corrigir, qualquer combinação de dois
erros. A posição do erro vai junto, em uma síndrome de 3 bits.

| situação | `dout` | `err_single` | `err_double` | `syn` |
|---|---|---|---|---|
| sem erro | correto | 0 | 0 | 000 |
| 1 bit trocado (8 posições) | **corrigido** | 1 | 0 | posição |
| 2 bits trocados (28 pares) | indefinido | 0 | **1** | ≠ 000 |
| 3 bits trocados | indefinido | 1 | 0 | — |

O Hamming (7,4) clássico corrige um erro mas não vê dois. O bit extra de
paridade global (`p0`) resolve isso. Com ele o código é SECDED, *single error
correction, double error detection*.

## Resultados

| grandeza | valor |
|---|---|
| células no netlist final | 89 |
| área de célula | 2 300,4 µm² |
| núcleo | 51 µm × 54 µm, 83,5 % de ocupação |
| carga extraída do layout | 10,9 pF |
| DRC / LVS | 0 erros / *netlists identical* |
| padrões de teste | 1 191 (595 vetores), 0 erros |
| `t_pd` do caminho crítico | 8,0 ns (atrasos da biblioteca) |
| `f_max` | 125 MHz |

## Fluxo

![fluxo](docs/img/fluxo.png)

O `boog` mapeia o circuito para a `sxlib`, o `asimut` simula o netlist com os
atrasos tabelados de cada célula, e o `cougar` extrai a carga do layout
roteado. Tudo comandado por linha de comando, dentro de `build/`.

## Arquitetura

O codificador calcula três paridades de Hamming e uma paridade global, e monta
a palavra de 8 bits nas posições 1 a 7 mais o bit global no fim.

```vhdl
p1 <= d(0) xor d(1) xor d(3);
p2 <= d(0) xor d(2) xor d(3);
p3 <= d(1) xor d(2) xor d(3);

-- paridade global: número par de 1s na palavra de 8 bits
p0 <= d(0) xor d(1) xor d(2) xor d(3) xor p1 xor p2 xor p3;
```

O decodificador recalcula a síndrome, decodifica as 7 posições em sinais
*one-hot* e aplica a correção só quando a paridade recebida é ímpar. Num erro
duplo a síndrome aponta para uma posição qualquer, e corrigir ali seria pior
que não fazer nada.

```vhdl
s(0) <= r(0) xor r(2) xor r(4) xor r(6);
s(1) <= r(1) xor r(2) xor r(5) xor r(6);
s(2) <= r(3) xor r(4) xor r(5) xor r(6);

rc(0) <= r(0) xor (f0 and par);
```

O projeto usa **uma única entidade**, sem componentes. O `vasy` não achata a
hierarquia, e o `boog` consome o `.vbe` do circuito inteiro. Uma entidade
plana é o caminho direto para que o otimizador enxergue o cone completo,
inclusive a paridade que atravessa a fronteira entre codificador e
decodificador.

## Verificação

O gerador de padrões calcula em C as mesmas equações do VHDL, de forma
independente do circuito. São 595 vetores, 1 191 padrões contando as
transições, cobrindo todas as 16 palavras de dado e todas as posições de erro
simples e duplo.

<table>
<tr>
<td width="50%"><img src="docs/img/xpat_simples.png" alt="erro simples"></td>
<td width="50%"><img src="docs/img/xpat_duplo.png" alt="erro duplo"></td>
</tr>
<tr>
<td align="center"><em>erro simples, corrigido</em></td>
<td align="center"><em>erro duplo, detectado</em></td>
</tr>
</table>

As mesmas janelas, redesenhadas a partir do arquivo de resultado do `asimut`:

<table>
<tr>
<td width="50%"><img src="docs/img/sim_simples.png" alt="simulação de erro simples"></td>
<td width="50%"><img src="docs/img/sim_duplo.png" alt="simulação de erro duplo"></td>
</tr>
</table>

As quatro configurações de simulação dão 0 erros nos 1 191 padrões, do VHDL
comportamental ao netlist com os atrasos tabelados.

## Layout

<img src="docs/img/graal_layout.png" width="720" alt="layout no graal">

O roteamento passa por `ocp` e `nero`, a verificação por `druc` (DRC) e `lvx`
(LVS), e a extração de carga por `cougar`. O LVS compara o netlist sintetizado
com o layout extraído e conclui *netlists are identical*, com 89 instâncias e
465 conectores.

Além das 89 células lógicas, o `.ap` traz 66 células de preenchimento
(60 `tie_x0` e 6 `rowend_x0`, 454 µm²) e 36 conectores, que completam as linhas
sem função lógica.

## Temporização

<img src="docs/img/esquematico.png" width="360" alt="esquemático do netlist sintetizado">

O caminho crítico tem oito portas, todas XOR menos uma XNOR e uma NOR.

```
xr2_x1 (canal, emask(5) → r(5))
  → 4 × xr2_x1 (paridade)
  → nxr2_x1 (not_par)
  → no2_x1 (f6 ∧ par)
  → xr2_x1 (dout(3))
```

A soma dos atrasos tabelados dá 8 000 ps, o mesmo valor que o `asimut` mede
com os sinais de saída em *spy*.

| método | modelo | `t_pd` | `f_max` |
|---|---|---|---|
| `boog` (estimativa) | interno, simplificado | 3,34 ns | 300 MHz |
| `asimut` | atrasos tabelados da `sxlib` | **8,00 ns** | **125 MHz** |

O número conservador é o da biblioteca. É o que o Alliance usa e o que vale
para uma interface real.

## Estrutura do repositório

```
vhdl/       os 3 arquivos VHDL, comentados
genpat/     geradores de padrões em C
synth/      parâmetros do boog e do loon (.lax)
scripts/    análise dos .pat e do caminho crítico
figuras/    figuras do relatório
docs/img/   imagens deste README
relatorio/  fonte LaTeX e PDF
build/      artefatos do fluxo (.vbe, .vst, .ap, .pat)
```

## Como reproduzir

As ferramentas do Alliance leem e gravam no diretório atual, então o fluxo
roda dentro de `build/`.

```bash
source ../alliance/env.sh
cd build
cp ../vhdl/*.vhd . && cp ../synth/*.lax .

vasy -V -I vhd -a hamming_top
boom -A -d 100 hamming_top hamming_top_boom
boog hamming_top_boom hamming_top_boog4 hamming_top

genpat ../genpat/gen_hamming_pat
asimut -zd hamming_top_boog4 hamming_all hamming_res_zd    # 0 erros

ocp  -v hamming_top_boog4 hamming_top_boog4
nero -v -2 hamming_top_boog4 hamming_top_r
druc -v hamming_top_r
lvx vst al hamming_top_boog4 hamming_top_r -a
```

<details>
<summary>Sequência completa, com figuras e medição de atraso</summary>

```bash
# 1) sintese (o boog le o .lax com o nome dado no ultimo argumento)
vasy -V -I vhd -a hamming_top
boom -A -d 100 hamming_top hamming_top_boom
boog hamming_top_boom hamming_top_boog4 hamming_top        # modo atraso (#M{4})
loon hamming_top_boog4 hamming_top_loon                    # opcional, piorou

# 2) padroes de teste e simulacao
genpat ../genpat/gen_hamming_pat && genpat ../genpat/gen_hamming_delay
asimut -zd hamming_top_boog4 hamming_all hamming_res_zd    # 0 erros
asimut hamming_top_boog4 hamming_delay hamming_delay_res    # mede t_pd

# 2b) capturas do xpat e graficos em Python
../scripts/pat/make_demo.py hamming_res_zd.pat
xpat -l hamming_demo          # erro simples
xpat -l hamming_demo2         # erro duplo
../scripts/pat/plot_pat.py hamming_res_zd.pat --from 1940 --to 2090 \
    --signals din emask dout err_single err_double syn \
    --out ../figuras/sim_simples.png

# 3) layout fisico, DRC, LVS e extracao de carga
MBK_OUT_LO=al cougar -v -ar hamming_top_r
graal -l hamming_top_r        # layout no editor simbolico

# 4) temporizacao
../scripts/pat/measure_tpd.py hamming_delay_res.pat
../scripts/timing/critical_path.py hamming_top_boog4.vst
```

</details>

## Relatório

[`relatorio/relatorio.pdf`](relatorio/relatorio.pdf) — 14 páginas, em
português, com as decisões de projeto, as medições e as listagens do fluxo.

## Ambiente

Alliance 5.0 compilado do código-fonte (o pacote atual precisa de
`-std=gnu11` no gcc 16). A biblioteca de células é a `sxlib`, com tensão
nominal de 5 V.
