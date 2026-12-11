# Perfect Paul ][ — Votrax SC-01 firmware

A third firmware for the **same card**. Flash this `.uf2` in place of the
DECtalk or SP0256 one and the card is a Votrax SC-01-A: the chip in the
Mockingboard, the Type 'N Talk and Tandy's TRS-80 Voice Synthesizer. Nothing
on the board changes. The slot interface, the 74LVC245, the audio stage and
the stop byte are all the same, and so is the way a program sends English
(`POKE` the text, then `POKE 13`).

The voice is a simulation of the chip built from its die: MAME's `votrax`
device by Olivier Galibert, ported to plain C and then to fixed point for
the RP2040, which has no FPU. It plays the chip's own 512-byte phoneme ROM
through models of its switched-capacitor filters. Nothing is sampled. See
`core/README-VENDOR.md`; MAME's original is kept beside it in
`vendor/mame-votrax/`.

Ready images are in [`../../firmware/`](../../firmware/):
`perfectpaul2-sc01-i2s.uf2` and `perfectpaul2-sc01-pwm.uf2`, and a self test
for each.

## The protocol

This is the SP0256 firmware's protocol with the SC-01's phonemes in place of
the AL2's allophones. It adds the one thing the SC-01 has and the AL2 lacks:
**inflection**, two bits of pitch.

| byte | meaning | in BASIC |
|---|---|---|
| `$C0`–`$FF` | raw phoneme: code = byte AND 63, at the current inflection | `POKE SP,192+P` |
| `$B2` *xx* | raw chip word: the next byte, whatever it is, goes to the chip as written. Bits 0–5 are the phoneme and bits 6–7 the inflection, the layout a Mockingboard's 6522 drives | `POKE SP,178: POKE SP,W` |
| `$B4`–`$B7` | inflection 0–3 from now on; sticky | `POKE SP,180+I` |
| `$20`–`$7E` | text, buffered into a line | |
| `$0D` `$0A` `$0B` | speak the buffered line | `POKE SP,13` |
| `$08` `$7F` | backspace | |
| `$B0` | text mode for every line from now on (the default) | `POKE SP,176` |
| `$B1` | phoneme mode for every line from now on | `POKE SP,177` |
| `$03` `$90` | stop: STOP to the chip, everything queued dropped | `POKE SP,144` |

All other bytes are ignored. `SP = -16256 + 16 * slot`, which is `$C0C0` in
slot 4.

**Text mode** runs the line through the SP0256 firmware's NRL letter-to-sound
rules (`../sp0256/nrl.c`). `text_sc01.c` then maps the result to SC-01
phonemes, choosing vowel lengths from the word's vowel count, since the
rules mark no stress. The line is spoken at the current inflection.

**Phoneme mode** takes the data sheet's 64 names (`EH3 PA0 A1 … STOP`, in any
case) or decimal codes 0–63, separated by spaces, commas or semicolons. Each
one may end in `:n` for its own inflection. The names carry digits of their
own (`A1`, `I3`, `UH2`), which is why the inflection needs the colon. All
three of these say "hello":

    H EH1 L O U1 PA1
    27 2 24 38 55 62
    H:0 EH1:1 L:2 O:2 U1:3 PA1:3

### The chip does not go quiet by itself

A real SC-01 holds its last phoneme until it is given another. That is why
Votrax's examples all end on `PA0` or `STOP`. The card does the same for
50 ms and then writes STOP itself, so a program that forgets the pause does
not leave it buzzing. A queue that runs dry in the middle of a word is held
the same way, which is also what the chip does. The text mode ends every
line on `PA1`, so it never needs this.

### No status, so no handshake

The slot is write-only, so the chip's A/R line cannot be polled. As in the
SP0256 firmware, depth stands in for flow control. 4096 phonemes are
buffered ahead of the chip, about five minutes of speech, so a program only
needs waits to keep its screen in step with the voice.

## Build

```bash
export PICO_SDK_PATH=/path/to/pico-sdk
export PICO_EXTRAS_PATH=/path/to/pico-extras
cmake --preset pico-pwm-release
cmake --build --preset pico-pwm-release
```

| preset | audio | output directory |
|---|---|---|
| `pico-pwm-release` | PWM, GP28 | `build/pwm-release/` |
| `pico-i2s-release` | I2S, GP20/21/22 | `build/i2s-release/` |

Each preset builds two images:

* `perfectpaul2_sc01.uf2`: the card firmware.
* `perfectpaul2_sc01_selftest.uf2`: speaks a script in a loop by itself,
  with no Apple II and no slot traffic.

| option | default | effect |
|---|---|---|
| `SC01_AUDIO_I2S` | `ON` | I2S backend; `OFF` selects PWM |
| `SC01_SPEAK_STARTUP_BANNER` | `ON` | say "Hello. This is Perfect Paul two, with a Votrax voice." at power-up |
| `SC01_BUILD_SELFTEST` | `ON` | also build the self test |
| `SC01_PWM_GPIO` | `28` | GPIO for PWM audio when I2S is off |

It needs only this directory, `../sp0256/nrl.c` and `../apple2_slot_rx.pio`.
The ROM is `rom/sc01a.bin`, embedded at build time; see `rom/README.md`. As
in the other two firmwares, `pico_enable_stdio_uart(... 0)` is deliberate,
and `main_sc01.c` fails the build if it changes. The 74LVC245 drives
GP0–GP7, and GP0/GP1 are UART0.

## Where the time goes

The SC-01 is the heaviest thing this card has run. The core makes 40 kHz
samples, and one takes 1401 cycles in fixed point, with its sample path,
its tables and the SDK's 64-bit multiply all in SRAM. `pp2_resample.h`
takes that down to 22.05 kHz by linear interpolation. Linear is enough
because the SC-01 band-limits itself: above 5.5 kHz its output is 42 dB
down. Measured on the demo against ideal resampling it is 45 dB, and an
anti-alias FIR in front did no better at up to 23 taps.

Measured on the cards with the self test's meter and the firmware's Ctrl-E.
The PWM image runs the RP2040 at 96 MHz, because pico_audio_pwm needs a
48 MHz PIO clock. The I2S image keeps the SDK's 125 MHz.

| | PWM, 96 MHz | I2S, 125 MHz |
|---|---|---|
| SC-01 core + resampler | 60.1–60.6% of core 1 | 46.3–46.5% |
| output (PWM dither / I2S hand-over) | ≥ 3.5% | ≈ 0% |
| worst 128-sample buffer, of 5.8 ms | 3.67 ms | 2.80 ms |
| output rate actually taken (5 s windows) | 22057–22073 Hz (22058 expected) | 22052–22053 Hz (22050) |

Build for the card's wiring: a PWM image on an I2S card, or the other way
round, is silent while the meter looks perfectly healthy.

**About that rate:** `pico_audio_pwm` plays one sample per 16 carrier
periods, which is 22058 Hz at the 48 MHz PIO clock it assumes. It does no
rate conversion of its own, so whatever goes into the pool plays at that
rate. The DECtalk build defines `AUDIO_HALF_FREQ`, which repeats each
sample and gives 11029 Hz. This build fills at 22058 to match.

## Test it before it touches hardware

`host/` builds the firmware's own protocol code and the same fixed-point
core on a PC:

```bash
cd host && make && make test
./pp2_render -o hi.wav "HELLO THERE"
./pp2_render -P -v -q "H EH1 L O U1 PA1"     # every chip write, timed
./pp2_render -p 180,219,194,216,230,247 -o x.wav   # raw POKEs
./sc01_text "HELLO THERE"                    # what the text mode makes of it
```

`make test` runs `run_tests.sh`: `proto_test`, then the same word by name, by
number and as raw POKEs (one WAV, three ways), inflection, rejected tokens,
stage overflow, and `make tables-check`.

`proto_test` feeds byte streams and checks every word that reaches the chip,
including the card's own STOPs. It covers names, numbers, `:n`, `$B4`–`$B7`
and `$B2` (including `$B2 $90`, which must be a chip word and not a stop), the
50 ms hold, measured against the phoneme's own length, the stop byte,
rejected tokens, backspace, text mode, and a second utterance after idle.

The fixed-point core was checked against the same code in `double` before
it ever ran on the card: 109.0 dB on a line of Tandy's demo, 107.8 dB over
3000 random phonemes. On the card a CRC of its output matched the PC's, so a
`pp2_render` WAV is what the card plays, sample for sample.
`core/sc01_fxtab.h` is generated by `host/sc01_mktab`, and
`make tables-check` proves the copy here is what it makes.

## The self test

Flash `perfectpaul2_sc01_selftest.uf2` and the card speaks in a loop:
Tandy's own VOICDEMO lines, four lines of English through the rules, one
word at all four inflections, and on the first pass only, all 64 phonemes,
named on the USB console as they sound. Every ~5 s it prints its meter:
load, worst buffer and the rate the output takes samples at.

## On the card

`perfectpaul2_sc01.uf2` greets you through the text rules at power-up:
"Hello. This is Perfect Paul two, with a Votrax voice." The SP0256 firmware
says "Perfect Paul Two ready", so you can tell by ear which one a card runs. USB CDC takes the same protocol as the slot: type a line,
press Enter, and Ctrl-C stops. **Ctrl-E** prints the counters (spoken,
staged, dropped, rejected, holds, mode, inflection) and core 1's load. The
slot protocol ignores control bytes, so the Apple II cannot send Ctrl-E by
accident. The first 24 bytes off the slot are traced on the console.

## The demo disk

[`../../disk/sc01.dsk`](../../disk/), volume `/SC01/`, boots into a menu:

| program | what |
|---|---|
| `SC.HELLO` | smoke test: every input channel says "hello"; the last one rises in pitch |
| `SC.TALK` | type English; `0`–`3` alone sets the pitch |
| `SC.TYPE` | type phonemes; keys go to the card as typed, so `:` and `,` survive (Applesoft's `INPUT` eats both) |
| `SC.SWEEP` | all 64 phonemes with the data sheet's example words and the lengths the card plays |
| `SC.TANDY` | the TRS-80 Voice Synthesizer's VOICDEMO, 1980 |
| `SC.PITCH` | inflection: one word at each pitch, a statement against a question |
| `SC.ELIZA` | the SP0256 disk's ELIZA, which only ever sends text |
| `VHEAD` | the vector head (`../vector-head/`), lip-synced to this firmware |

The listings are [`../../basic/SC.*.bas`](../../basic/). Each program's byte
stream was rendered through `pp2_render` (no rejected tokens), and every
import was checked by exporting it again. The same trap as on the SP0256
disk applies if you rebuild it: never leave a bare `REM`, because
AppleCommander's tokenizer swallows the line after it.

## Known limits

* **Four pitches.** Inflection is two bits. The chip can lilt but not sing.
* **Text mode is a first cut.** Vowel lengths come from a proxy, not from
  stress, and the whole line is spoken at one inflection. There is no
  sentence intonation yet.
* **The PWM build spends 64% of core 1** at 96 MHz, synthesis and output
  together. There is room for the slot and USB on core 0, but not for a
  second voice.
* **Tested on one machine.** The demo disk runs on a real Apple II with the
  I2S card. On the PWM card only the self test has been heard so far; the
  slot front end is the SP0256 firmware's, unchanged, and the PWM firmware
  differs from the I2S one only in its audio backend.
