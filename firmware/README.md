# Firmware

Ready-to-flash images for the **SP0256-AL2** and **Votrax SC-01**
firmwares. Hold `BOOTSEL`, connect USB, copy the file to the RP2 volume.

| file | |
|---|---|
| `perfectpaul2-sp0256-i2s.uf2` | SP0256-AL2 card firmware, I2S audio (GP20/21/22) |
| `perfectpaul2-sp0256-pwm.uf2` | SP0256-AL2 card firmware, PWM audio (GP28) |
| `perfectpaul2-sp0256-selftest-i2s.uf2` | SP0256-AL2 self test, I2S — needs no Apple II |
| `perfectpaul2-sp0256-selftest-pwm.uf2` | SP0256-AL2 self test, PWM |
| `perfectpaul2-sc01-i2s.uf2` | Votrax SC-01 card firmware, I2S audio (GP20/21/22) |
| `perfectpaul2-sc01-pwm.uf2` | Votrax SC-01 card firmware, PWM audio (GP28) |
| `perfectpaul2-sc01-selftest-i2s.uf2` | Votrax SC-01 self test, I2S — needs no Apple II |
| `perfectpaul2-sc01-selftest-pwm.uf2` | Votrax SC-01 self test, PWM |

You can tell them apart by ear at power-up. The SP0256 firmware says
"Perfect Paul Two ready". The SC-01 firmware says "Hello. This is Perfect
Paul two, with a Votrax voice."

**Pick the one matching the audio stage you built.** An image for the other
backend is silent by construction and tells you nothing.

On a new board, flash a **self test** first and listen: it speaks a script in a
loop with no Apple II, no 74LVC245 and no slot traffic, so if it is silent the
fault is in the audio path rather than the bus interface.

## Why these can be here at all, and why there is no DECtalk image

The SP0256 images are built from
[`../pico-apple2/sp0256/`](../pico-apple2/sp0256/), which is **GPL-3
throughout**. The SC-01 images are built from
[`../pico-apple2/sc01/`](../pico-apple2/sc01/), which is GPL-3 around a
BSD-3 core (a port of MAME's `votrax` device). Distributing a GPL-3 binary
obliges the distributor to provide the complete corresponding source, and
that source is in this repository, so these images are distributable. That
includes the SC-01's 512-byte phoneme ROM, which the build embeds; see
[`../pico-apple2/sc01/rom/README.md`](../pico-apple2/sc01/rom/README.md).

**The DECtalk firmware is not, and never will be here.** That core carries
affirmative proprietary notices from DEC, Fonix and Force, so no binary
containing it can be published. The repository's `.gitignore` ignores `*.uf2`
blanket for exactly that reason; the exception that admits these files is
written narrowly enough that it cannot match a DECtalk build. See
[`../LICENSE-NOTE.md`](../LICENSE-NOTE.md).

## Provenance

**SP0256-AL2.** All four images were rebuilt on 2026-12-11 from the current
tree, both presets clean with no warnings, and both card firmwares were heard
on their cards. Everything here passes `pico-apple2/sp0256/host/run_tests.sh`.
When the firmware was added, its audio was checked byte-identical to
LambdaSpeak 4's independently validated renderer; that comparison predates
the sustain change below.

**The PWM images were rebuilt on 2026-12-11. The earlier ones played twice too
fast.** `pico_audio_pwm` always plays at 22058 Hz, and the SP0256 build fills
at 11025 Hz without the `AUDIO_HALF_FREQ` that makes the library repeat each
sample, so every word came out at double speed and an octave up. The I2S
images were never affected. The rebuilt card firmware was heard on the PWM
card at the right speed.

**All four also include the 2026-10-21 change that lets a halted SP0256-AL2
keep sounding, as the real part does.** An allophone sent with nothing after
it holds until the next one or the stop byte, rather than cutting to silence.
English lines end on a pause, so they are unaffected. Heard on both cards:
the I2S and PWM firmware each hold a lone `AA` until `$90` stops it.

**Votrax SC-01.** Built from `pico-apple2/sc01/` exactly as committed, both
presets clean (the one warning is an unused helper in the shared
`sp0256/nrl.c`). The I2S card firmware is byte-identical to the image on the
author's card, which runs [`../disk/sc01.dsk`](../disk/) on an Apple II. The
PWM card firmware is the same source built for PWM; its self test has been
heard on a PWM card, but this image has not been flashed yet. The self tests
differ from the flashed ones only in the build time they print. Everything
passes `pico-apple2/sc01/host/run_tests.sh`.

## Notice for the SC-01 images

The `perfectpaul2-sc01-*.uf2` images contain a port of MAME's Votrax SC-01
simulation, distributed under this licence:

```
Copyright Olivier Galibert

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT
HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED
TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```
