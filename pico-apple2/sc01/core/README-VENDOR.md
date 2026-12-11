# The SC-01 core

| | |
|---|---|
| Files | `sc01.c`, `sc01.h`, `sc01_fxtab.h` |
| Origin | a plain-C port of MAME's `src/devices/sound/votrax.cpp` at `b6b3f41`, kept in `../vendor/mame-votrax/` |
| Licence | BSD-3-Clause, copyright Olivier Galibert: `LICENSE` in this directory |

The port turns MAME's device timer into a countdown in main-clock ticks and
adds an integer build of the sample path, because the RP2040 has no FPU. The
same `sc01.c` builds three ways:

* the default, in `float`;
* `SC01_DOUBLE`, the reference that `../host/sc01_mktab` derives the tables
  from;
* `SC01_FIXED`, which is what the firmware and the host tools use: signals in
  Q24, coefficients in Q29, 64-bit products.

In `float` the RP2040 would need 263% of a core. The fixed build was checked
against `SC01_DOUBLE` before it ran on the card: 109.0 dB on a line of Tandy's
VOICDEMO and 107.8 dB over 3000 random phonemes, never more than 0.13 of a
16-bit step apart. (The `float` build manages 67.2 dB on the same run.) On the
card, a CRC of the Q24 output matched the PC's, so the host renderer in
`../host/` is the card's output sample for sample.

This firmware also defines `SC01_IN_RAM` (the sample path and its tables in
SRAM) and the SDK's `PICO_INT64_OPS_IN_RAM=1`, since every filter multiply is
64-bit. Measured on this card at 125 MHz: 1401 cycles per 40 kHz sample,
44.8% of one core; 58.4% at the 96 MHz the PWM build runs at.

## Regenerating `sc01_fxtab.h`

It is generated; do not edit it. `../host/sc01_mktab` includes `sc01.c` in
`double`, calls the same `set_f1`/`set_f2`/`set_f3` the chip calls for every
value the parameters can take, rewrites each filter into the form the fixed
build runs, checks each rewrite and rounds to Q29. Anything that does not
check out stops it.

```bash
cd ../host
make tables-check     # regenerate into a temporary file and compare
make tables           # regenerate in place
```
