# Hamming (7,4) SECDED in CMOS

![circuit layout](docs/img/banner.png)

![VHDL](https://img.shields.io/badge/VHDL-dataflow-1f6feb?style=flat-square)
![Alliance](https://img.shields.io/badge/Alliance-5.0-6e7781?style=flat-square)
![DRC](https://img.shields.io/badge/DRC-clean-2da44e?style=flat-square)
![LVS](https://img.shields.io/badge/LVS-identical-2da44e?style=flat-square)
![delay](https://img.shields.io/badge/t_pd-8.0%20ns-d29922?style=flat-square)
![fmax](https://img.shields.io/badge/f_max-125%20MHz-d29922?style=flat-square)

An error-correcting circuit written in VHDL, synthesized onto the `sxlib` cell
library, placed, routed and verified in Alliance 5.0. From source to layout with
a clean DRC and LVS, measuring the critical path delay with two independent
methods.

Final project for the Introduction to Microelectronics course (DSC/CI, UFPB).
The [report](relatorio/relatorio.pdf) has 14 pages and walks through every step.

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
| critical path `t_pd` | 8.0 ns (library delays) |
| `f_max` | 125 MHz |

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

The critical path has eight gates, all XOR except one XNOR and one NOR.

```
xr2_x1 (channel, emask(5) → r(5))
  → 4 × xr2_x1 (parity)
  → nxr2_x1 (not_par)
  → no2_x1 (f6 ∧ par)
  → xr2_x1 (dout(3))
```

The tabulated delays add up to 8,000 ps, the same value `asimut` measures with
the outputs declared as spy signals.

| method | model | `t_pd` | `f_max` |
|---|---|---|---|
| `boog` (estimate) | internal, simplified | 3.34 ns | 300 MHz |
| `asimut` | tabulated `sxlib` delays | **8.00 ns** | **125 MHz** |

The conservative number is the library one. It is what Alliance uses and what
holds for a real interface. The 8.00 ns is the difference between the input
change and the last output event written by `asimut` in
`hamming_delay_res.pat`. `measure_tpd.py` only automates that subtraction, so
the number can be checked by hand.

## Repository layout

```
vhdl/       the 3 VHDL files, commented
genpat/     pattern generators in C
synth/      boog and loon parameters (.lax)
scripts/    delay measurement and critical path
figuras/    report figures
docs/img/   images used in this README
relatorio/  LaTeX source and PDF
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
loon hamming_top_boog4 hamming_top_loon                    # optional, made it worse

# 2) test patterns and simulation
genpat ../genpat/gen_hamming_pat
genpat ../genpat/gen_hamming_delay
asimut -zd hamming_top_boog4 hamming_all hamming_res_zd    # 0 errors
asimut hamming_top_boog4 hamming_delay hamming_delay_res    # measures t_pd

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

# 4) timing
../scripts/pat/measure_tpd.py hamming_delay_res.pat
../scripts/timing/critical_path.py hamming_top_boog4.vst
```

</details>

## Report

[`relatorio/relatorio.pdf`](relatorio/relatorio.pdf) — 14 pages, in Portuguese,
with the design decisions, the measurements and the flow listings.

## Environment

Alliance 5.0 built from source (the current tree needs `-std=gnu11` under
gcc 16). The cell library is `sxlib`, with a 5 V nominal supply.
