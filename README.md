# Hamming (7,4) SECDED in CMOS

![circuit layout](docs/img/banner.png)

![VHDL](https://img.shields.io/badge/VHDL-dataflow-1f6feb?style=flat-square)
![Alliance](https://img.shields.io/badge/Alliance-5.0-6e7781?style=flat-square)
![DRC](https://img.shields.io/badge/DRC-clean-2da44e?style=flat-square)
![LVS](https://img.shields.io/badge/LVS-identical-2da44e?style=flat-square)
![delay](https://img.shields.io/badge/t_pd-3.34%20ns-d29922?style=flat-square)
![fmax](https://img.shields.io/badge/f_max-300%20MHz-d29922?style=flat-square)

An error-correcting circuit written in VHDL, synthesized onto the `sxlib` cell
library, placed, routed and verified in Alliance 5.0. From source to layout with
a clean DRC and LVS, measuring the critical path delay with two independent
methods.

Final project for the Introduction to Microelectronics course (DSC/CI, UFPB).
The [report](relatorio/relatorio.pdf) has 15 pages and walks through every step.

Huge thanks to the Alliance developers for making the chip design toolchain open-source.

## What the circuit does

It takes 4 data bits, transmits 8 bits and returns the corrected data when a
single bit arrives flipped. It flags, without correcting, any combination of two
errors. The error position comes along as a 3-bit syndrome.

| situation | `dout` | `err_single` | `err_double` | `syn` |
|---|---|---|---|---|
| no error | correct | 0 | 0 | 000 |
| 1 bit flipped (8 positions) | **corrected** | 1 | 0 | position |
| 2 bits flipped (28 pairs) | undefined | 0 | **1** | ≠ 000 |
| 3 bits flipped | undefined | 1 | 0 | — |

Classic Hamming (7,4) corrects one error but cannot see two. The extra global
parity bit (`p0`) fixes that. With it the code is SECDED, *single error
correction, double error detection*.

## Results

| quantity | value |
|---|---|
| cells in the final netlist | 89 |
| cell area | 2,300.4 µm² |
| core | 51 µm × 54 µm, 83.5 % utilization |
| load extracted from the layout | 10.9 pF |
| DRC / LVS | 0 errors / *netlists identical* |
| test patterns | 1,191 (595 vectors), 0 errors |
| critical path `t_pd` | 3.34 ns (mapper estimate) |
| `f_max` | 300 MHz |

## Flow

![flow](docs/img/fluxo.png)

`boog` maps the circuit onto the `sxlib`, `asimut` simulates the netlist with
the tabulated delay of each cell, and `cougar` extracts the capacitance from the
routed layout. Everything runs from the command line, inside `build/`.

## Architecture

The encoder computes three Hamming parities plus a global parity, then assembles
the 8-bit word in positions 1 to 7 with the global bit at the end.

```vhdl
p1 <= d(0) xor d(1) xor d(3);
p2 <= d(0) xor d(2) xor d(3);
p3 <= d(1) xor d(2) xor d(3);

-- paridade global: número par de 1s na palavra de 8 bits
p0 <= d(0) xor d(1) xor d(2) xor d(3) xor p1 xor p2 xor p3;
```

The decoder recomputes the syndrome, turns the 7 positions into one-hot signals
and applies the correction only when the received parity is odd. On a double
error the syndrome points at an arbitrary position, and flipping that bit would
be worse than leaving the word alone.

```vhdl
s(0) <= r(0) xor r(2) xor r(4) xor r(6);
s(1) <= r(1) xor r(2) xor r(5) xor r(6);
s(2) <= r(3) xor r(4) xor r(5) xor r(6);

rc(0) <= r(0) xor (f0 and par);
```

The project uses a **single entity**, no components. `vasy` does not flatten
hierarchy, and `boog` consumes a `.vbe` for the whole circuit. A flat entity is
the direct path for the optimizer to see the full cone, including the parity
that crosses the encoder/decoder boundary.

## Verification

The pattern generator computes the same equations in C, independently of the
circuit. That gives 595 vectors, 1,191 patterns counting transitions, covering
all 16 data words and every single and double error position.

<table>
<tr>
<td width="50%"><img src="docs/img/xpat_simples.png" alt="single error"></td>
<td width="50%"><img src="docs/img/xpat_duplo.png" alt="double error"></td>
</tr>
<tr>
<td align="center"><em>single error, corrected</em></td>
<td align="center"><em>double error, detected</em></td>
</tr>
</table>

All four simulation setups report 0 errors over the 1,191 patterns, from the
behavioural VHDL down to the netlist with tabulated delays.

## Layout

<img src="docs/img/graal_layout.png" width="720" alt="layout in graal">

Routing goes through `ocp` and `nero`, checking through `druc` (DRC) and `lvx`
(LVS), and load extraction through `cougar`. LVS compares the synthesized netlist
with the extracted layout and reports *netlists are identical*, with 89 instances
and 465 connectors.

Besides the 89 logic cells, the `.ap` holds 66 fill cells (60 `tie_x0` and 6
`rowend_x0`, 454 µm²) and 36 connectors, which complete the rows without any
logic function.

## Timing

<img src="docs/img/esquematico.png" width="360" alt="schematic of the synthesized netlist">

`boog` computes the longest path with its internal model when it finishes
mapping. For this netlist the result is 3,339 ps, from `din(2)` to `dout(0)`,
which corresponds to 300 MHz. It also writes `hamming_top_boog4.xsc`, with the
arrival time of every net, which `xsch` loads to color the schematic.

| method | model | `t_pd` | `f_max` |
|---|---|---|---|
| `boog` (estimate) | internal, simplified | 3.34 ns | 300 MHz |

The number comes with a *no warranty* note. The model gives one delay per gate,
with no load and no input transition, so it is meant to compare synthesis
variants. It is the only timing value the Alliance flow produces on its own.

## Pad ring

The core ends at the abutment box connectors. To make a chip, the flow adds 42
pads from the `padlib` (12 input, 25 output, 4 supply and 1 clock), plus the
power rings and the corner cells. `ocp -ring` places the core connectors, `nero`
routes them, a small genlib program builds the chip netlist and `ring` places
the pads and routes core to ring.

```bash
export MBK_CATA_LIB="$MBK_CATA_LIB:$ALLIANCE_TOP/cells/padlib"
export MBK_CATAL_NAME=CATAL
cp ../padring/hamming_top_chip.c ../padring/hamming_top.ioc \
   ../padring/hamming_top_chip.rin .
cp hamming_top_boog4.vst hamming_top_core.vst
ocp -ring -ioc hamming_top hamming_top_core hamming_top_core_pos
nero -p hamming_top_core_pos hamming_top_core hamming_top_core
CFLAGS="-O2 -std=gnu11" genlib hamming_top_chip   # gcc 16
ring hamming_top_chip hamming_top_chip_full
```

<img src="docs/img/padring_chip.png" width="420" alt="chip with the pad ring">

The core keeps its 89 cells and 2,300.4 µm². The pad-limited die measures about
349 µm × 368 µm, roughly 0.13 mm², and the placement of the core connectors is
random, so the box varies a few percent between runs.

## Repository layout

```
vhdl/       the 3 VHDL files, commented
padring/    chip description (genlib C), .ioc and .rin
genpat/     pattern generators in C
synth/      boog and loon parameters (.lax)
figuras/    report figures
docs/img/   images used in this README
relatorio/  LaTeX source and PDF
proof/      numeric check of the worked examples and a hex/bin converter
build/      flow artifacts (.vbe, .vst, .ap, .pat)
```

## How to reproduce

The Alliance tools read and write in the current directory, so the flow runs
inside `build/`. The commands are for `sh`. Fish has no `VAR=value command`
form, so the load extraction uses `env VAR=value command`, which works in both.

```bash
source ../alliance/env.sh
cd build
rm -f *.vbe
cp ../vhdl/*.vhd .
cp ../synth/*.lax .

vasy -V -I vhd -a hamming_top
boom -A -d 100 hamming_top hamming_top_boom
boog hamming_top_boom hamming_top_boog4 hamming_top
xsch -l hamming_top_boog4        # schematic of the netlist

genpat ../genpat/gen_hamming_pat
asimut -zd hamming_top_boog4 hamming_all hamming_res_zd    # 0 errors

ocp  -v hamming_top_boog4 hamming_top_boog4
graal -l hamming_top_boog4        # placement, before routing
nero -v -2 hamming_top_boog4 hamming_top_r
druc -v hamming_top_r
lvx vst al hamming_top_boog4 hamming_top_r -a
```

<details>
<summary>Full sequence, with figures and delay measurement</summary>

```bash
# 1) synthesis (boog reads the .lax named in the last argument)
vasy -V -I vhd -a hamming_top
boom -A -d 100 hamming_top hamming_top_boom
boog hamming_top_boom hamming_top_boog4 hamming_top        # delay mode (#M{4})
xsch -l hamming_top_boog4                                  # schematic of the netlist
loon hamming_top_boog4 hamming_top_loon                    # optional, made it worse

# 2) test patterns and simulation
genpat ../genpat/gen_hamming_pat
asimut -zd hamming_top_boog4 hamming_all hamming_res_zd    # 0 errors

# 2b) figure patterns and xpat captures
genpat ../genpat/gen_hamming_demo
genpat ../genpat/gen_hamming_demo2
asimut hamming_top_boog4 hamming_demo hamming_demo_res
asimut hamming_top_boog4 hamming_demo2 hamming_demo2_res
xpat -l hamming_demo_res      # single error
xpat -l hamming_demo2_res     # double error

# 3) physical layout, DRC, LVS and load extraction
env MBK_OUT_LO=al cougar -v -ar hamming_top_r
graal -l hamming_top_r        # layout in the symbolic editor
```

</details>

## Report

[`relatorio/relatorio.pdf`](relatorio/relatorio.pdf) — 17 pages, in Portuguese,
with the design decisions, the measurements and the flow listings.

[`proof/proof.pdf`](proof/proof.pdf) — one page that redoes the single and
double error examples with the formulas from the report, next to the values
the simulation returns. `proof/build` holds the patterns for those two cases.

`proof/conversor/conversor.py` is a small converter between hexadecimal and
binary, made to follow the bit strings of the report. A checkbox flips the
binary display to the opposite bit order without changing the value. It needs
PySide6.

```bash
python3 proof/conversor/conversor.py             # window
python3 proof/conversor/conversor.py --selftest  # checks without a screen
```

## Environment

Alliance 5.0 built from source (the current tree needs `-std=gnu11` under
gcc 16). The cell library is `sxlib`, with a 5 V nominal supply.
