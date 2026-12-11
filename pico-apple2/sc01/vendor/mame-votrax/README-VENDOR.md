# Vendored: MAME's Votrax SC-01 simulation

| | |
|---|---|
| Files | `votrax.cpp`, `votrax.h`, unmodified |
| Source | [mamedev/mame](https://github.com/mamedev/mame), `src/devices/sound/` |
| Commit | `b6b3f419a7eceb47bf35fb7770a77105c496caa7` (2026-10-10, "Fix SC-01 closure timing and noise balance") |
| Licence | BSD-3-Clause, copyright Olivier Galibert (file headers); the text is in `../../core/LICENSE` |

A simulation of the SC-01 and SC-01-A built from the die: the chip's own
512-byte phoneme ROM run through its timing and interpolation, and the
switched-capacitor filters (F1, F2, F2Q, F3, F4, noise shaper, glottal wave)
from capacitor areas measured on the die, turned into digital filters with
the bilinear transform. A few values are tuned to recordings; the comments
say which.

These two files are the reference, kept as fetched, and are not compiled.
The firmware runs `../../core/sc01.c`, a port to plain C and then to fixed
point, whose header says what it changed. The long derivation of the filter
formulas is only here.

MAME does not ship the ROM; its `votrax` device names `sc01a.bin` and checks
it by hash. This firmware's copy is in `../../rom/`.
