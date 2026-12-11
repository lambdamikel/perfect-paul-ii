# Perfect Paul ][

#### Project Page: [www.michael-wessel.info/hardware.html](https://www.michael-wessel.info/hardware.html#perfect-paul)

A speech synthesizer card for the Apple II, built on a Raspberry Pi Pico.
Named for DECtalk's default voice, `[:np]`.

**One card, three voices.** Flash any of the firmwares; the hardware is
identical and cannot tell which it is running.

| | |
|---|---|
| **DECtalk** | plain text, and singing in DECtalk's phoneme mode. The 1980s DEC voice the card is named for. |
| **SP0256-AL2** | an emulated General Instrument SP0256-AL2 — the chip in the Amstrad **SSA-1** and the Radio Shack **Speech/Sound Cartridge** — with **English text-to-speech** in firmware via the 1976 Naval Research Laboratory letter-to-sound rules, *and* a **native allophone mode** for writing speech by hand the way the 1980s listings do. |
| **Votrax SC-01** | a simulated Votrax SC-01-A — the chip in the **Mockingboard**, the **Type 'N Talk** and Tandy's **TRS-80 Voice Synthesizer** — built from the die by MAME and run here in fixed point. English through the same NRL rules, the chip's 64 phonemes by name or number, and its **four pitches** of inflection. |

Drive any of them from BASIC with `POKE`. The SP0256 and SC-01 firmwares are
the ones you can simply download and flash: they are GPL-3, so ready images
live in [`firmware/`](firmware/) — see
[The SP0256-AL2 firmware](#the-sp0256-al2-firmware) and
[The Votrax SC-01 firmware](#the-votrax-sc-01-firmware).

**And it has a face.** [The vector head](#the-vector-head) is the 1985 CPC
wireframe head ported to the Apple II, lip-synced to the SP0256 and SC-01
firmwares and speaking whatever you type.

![Perfect Paul II, final revision 2 board](images/perfect-paul-ii-v2.jpg)

**Status: finished.** The final revision 2 board has been fabricated,
assembled and tested in an Apple II, and everything works — on the DECtalk and
SP0256 firmwares, and the new SC-01 firmware runs its demo disk on the I2S
build.
The card announces itself out loud at power-up, and both audio paths — I2S
through a MAX98357A and PWM through a PAM8403 — are on the board, selected with
a jumper.
**The Gerbers are published:** [`pcb/gerbers-v2.zip`](pcb/gerbers-v2.zip).

## Latest News

### December 11th 2026

**A third voice: the Votrax SC-01.** Same card, another `.uf2`, and the Apple
II gets the chip from the Mockingboard, the Type 'N Talk and Tandy's TRS-80
Voice Synthesizer. See [The Votrax SC-01 firmware](#the-votrax-sc-01-firmware).

**[There is a video](https://youtu.be/51w0VuRXDJE)**, with Tandy's 1980
TRS-80 Voice Synthesizer demo running on the Apple II.

Nothing is sampled. The voice is MAME's simulation of the chip, built from
its die by Olivier Galibert: the SC-01-A's own 512-byte phoneme ROM, played
through models of its switched-capacitor filters. In floating point that
would need 263% of the RP2040's core, so it was ported to plain C and then
to fixed point, which now takes 46% at 125 MHz and stays within 0.13 of a
16-bit step of the same maths done in `double`.

It speaks English through the same 1976 NRL rules as the SP0256 firmware,
the chip's 64 phonemes by name or number, and the raw chip word a
Mockingboard writes, with the SC-01's two bits of inflection. Ready images
are in [`firmware/`](firmware/). The demo disk [`disk/sc01.dsk`](disk/)
brings Tandy's own 1980 demo, a phoneme tour with the data sheet's example
words, and the talking ELIZA.

**The vector head speaks with the SC-01's voice too.** The same head, built a
second time: stage 2 of its 6502 rules now matches the SC-01 firmware's,
and its durations and mouth shapes are the SC-01's. `RUN VHEAD` on
`disk/sc01.dsk`. Checked on a simulated 6502 against the firmware over 4000
words and 500 sentences, and it runs on the card in a real Apple II, the mouth
in step with the Votrax voice.

**Fixed: the SP0256 PWM images played twice too fast.** If you flashed
`firmware/perfectpaul2-sp0256-pwm.uf2` onto a PWM card, flash the new one: the
old build lacked a setting that halves the PWM library's output rate, so every
word came out at double speed and an octave up. The I2S images were never
affected by that. All four SP0256 images are now rebuilt from the current
source, which also makes a lone allophone hold until the next one, as the
real chip does.

### October 15th 2026

**The card now has a face.** The 1985 CPC
[vector head](https://github.com/lambdamikel/animated-speaking-cpc-vector-head)
is ported to the Apple II and lip-synced to the SP0256 firmware: type a
sentence, and the head says it. See [The vector head](#the-vector-head).

![The head speaking a typed sentence](images/vhead-talking.png)

It only works with this card. A real SP0256 can be asked what it is doing —
the CPC version polls `LRQ` — but the slot here is write-only, so the sync is
open loop off durations measured out of the emulation, and the letter-to-sound
rules had to be ported to the 6502 as well so the Apple II knows what the card
is about to say. Those are generated from the firmware's own `nrl.c` and
checked against it over 4000 dictionary words.


### October 14th 2026

**A second voice: the card now also runs an emulated SP0256-AL2.** Same board,
same slot interface, a different `.uf2` — and it speaks **English text**,
converted in firmware by the 1976 Naval Research Laboratory letter-to-sound
rules, as well as allophones. See
[The SP0256-AL2 firmware](#the-sp0256-al2-firmware).

**[There is a video](https://youtu.be/zNYNel9VgRk).**

It is also **the first Perfect Paul ][ firmware that can be distributed**:
unlike DECtalk it is GPL-3 throughout, so [`firmware/`](firmware/) holds ready
UF2s you can simply flash. Working on real hardware, with `SP.ELIZA` talking
back through a chip that was discontinued decades ago.

Bringing it up found a deadlock in the upstream SP0256 emulation that silenced
the card after its first sentence; fixed, with the reproducer, and sent
upstream as [GmEsoft/SP0256_CTS256A-AL2#8](https://github.com/GmEsoft/SP0256_CTS256A-AL2/pull/8).

### September 23rd 2026

**Perfect Paul ][ meets S.A.M.** &mdash; a head-to-head with the 1982
Software Automatic Mouth on the same Apple II, both speaking the same phrases:

[![Perfect Paul II versus S.A.M. on the Apple II](https://i.ytimg.com/vi/PsvA-_zbLwo/hqdefault.jpg)](https://youtu.be/PsvA-_zbLwo)

**[Battle of The Vintage Speech Synths: Perfect Paul \]\[ vs. S.A.M. on the Apple II &mdash; Two Legends Meet!](https://youtu.be/PsvA-_zbLwo)**

### September 14th 2026

Perfect Paul ][ made the **Hackaday front page**:
[*It's the speech synthesiser you wanted, for the computer you had*](https://hackaday.com/2026/09/14/its-the-speech-synthesiser-you-wanted-for-the-computer-you-had/),
by Jenny List.

<img src="images/hackaday-1.png" width="700" alt="Perfect Paul II on the Hackaday front page">

<img src="images/hackaday-2.png" width="345" alt="The Hackaday article"> <img src="images/hackaday-3.png" width="345" alt="The Hackaday article, with the demo video">

## Contents

- [Latest News](#latest-news)
- [Watch it](#watch-it)
- [Talking to it](#talking-to-it)
  - [Any slot works](#any-slot-works)
- [How it works](#how-it-works)
- [The card](#the-card)
  - [Gerbers](#gerbers)
  - [Bill of materials](#bill-of-materials)
- [Schematic](#schematic)
  - [Electrical approach](#electrical-approach)
  - [Bus interface](#bus-interface)
  - [U2: 74LVC245 pin by pin](#u2-74lvc245-pin-by-pin)
  - [U1: 74LVC32 pin by pin](#u1-74lvc32-pin-by-pin)
  - [Pico connections](#pico-connections)
  - [Power](#power)
  - [Reset button](#reset-button)
  - [Connectors](#connectors)
- [Build](#build)
  - [Talking to it from a terminal](#talking-to-it-from-a-terminal)
  - [If the build fails to link](#if-the-build-fails-to-link)
  - [The spoken ready message](#the-spoken-ready-message)
- [Audio](#audio)
  - [PWM output filter](#pwm-output-filter)
  - [Selecting the amplifier](#selecting-the-amplifier)
  - [The gain selector](#the-gain-selector)
  - [Clock and supply notes](#clock-and-supply-notes)
- [Demo programs](#demo-programs)
  - [The VCF West 2025 demos](#the-vcf-west-2025-demos)
  - [Pacing, and why these need it](#pacing-and-why-these-need-it)
  - [Getting a demo off a TRS-80 disk](#getting-a-demo-off-a-trs-80-disk)
  - [Adding a song to the disk](#adding-a-song-to-the-disk)
  - [What the translator handles](#what-the-translator-handles)
  - [A note on what to translate](#a-note-on-what-to-translate)
  - [Rebuilding the disk image](#rebuilding-the-disk-image)
  - [Changing the slot](#changing-the-slot)
  - [Nothing to change in the firmware](#nothing-to-change-in-the-firmware)
  - [Inline command gotcha](#inline-command-gotcha)
- [The SP0256-AL2 firmware](#the-sp0256-al2-firmware)
  - [Why it is a separate build, and why it can be shipped](#why-it-is-a-separate-build-and-why-it-can-be-shipped)
  - [Flashing it](#flashing-it)
  - [Talking to it](#talking-to-it-1)
  - [Text to speech](#text-to-speech)
  - [The demo disk](#the-demo-disk)
  - [The self test](#the-self-test)
  - [Testing it without hardware](#testing-it-without-hardware)
  - [The bug that cost an evening](#the-bug-that-cost-an-evening)
  - [Known limits](#known-limits)
- [The Votrax SC-01 firmware](#the-votrax-sc-01-firmware)
  - [What makes it shippable](#what-makes-it-shippable)
  - [Flashing the SC-01 images](#flashing-the-sc-01-images)
  - [Talking to the SC-01](#talking-to-the-sc-01)
  - [The chip does not go quiet by itself](#the-chip-does-not-go-quiet-by-itself)
  - [English on the SC-01](#english-on-the-sc-01)
  - [The SC-01 demo disk](#the-sc-01-demo-disk)
  - [Testing the SC-01 firmware](#testing-the-sc-01-firmware)
  - [Floating point would need 263% of a core](#floating-point-would-need-263-of-a-core)
  - [SC-01 limits](#sc-01-limits)
- [The vector head](#the-vector-head)
  - [Running it](#running-it)
  - [The rules run on the 6502 as well](#the-rules-run-on-the-6502-as-well)
  - [Keeping the mouth with the voice](#keeping-the-mouth-with-the-voice)
- [Assembly and first power-up](#assembly-and-first-power-up)
- [Validation status](#validation-status)
  - [Software exercised on the card](#software-exercised-on-the-card)
  - [Not measured](#not-measured)
  - [How this was verified](#how-this-was-verified)
- [Possible future changes](#possible-future-changes)
- [Historical record](#historical-record)
- [Licensing](#licensing)

## Watch it

[![Perfect Paul II speaking with the Votrax SC-01 firmware](https://i.ytimg.com/vi/51w0VuRXDJE/hqdefault.jpg)](https://youtu.be/51w0VuRXDJE)

**[Votrax SC-01 Core for Perfect Paul \]\[ - And TRS-80 Voice Synthesizer Demonstration on the Apple \]\[](https://youtu.be/51w0VuRXDJE)**
— the third voice: the Votrax SC-01-A, simulated from its die, running
Tandy's 1980 TRS-80 Voice Synthesizer demo on the Apple II.

Earlier: **[Perfect Paul II with the SP0256-AL2 firmware](https://youtu.be/zNYNel9VgRk)**
— the second voice: the emulated SSA-1 chip, speaking English through
the 1976 NRL letter-to-sound rules and in native allophone mode.

Earlier: **[Perfect Paul II on real hardware](https://youtu.be/QXe7LpF3Q8w)** —
the DECtalk firmware.

Earlier: **[Perfect Paul II - A New Speech Synthesizer For The Apple II](https://youtu.be/u6aQdsFBBXw)**
— the card talking, singing *Daisy Bell*, and running ELIZA.

## Talking to it

```basic
10 DR = -16192 : REM SLOT 4
20 T$ = "HELLO FROM DECTALK"
30 FOR I = 1 TO LEN(T$): POKE DR,ASC(MID$(T$,I,1)): NEXT I
40 POKE DR,13
```

That is the entire interface. Bytes written to the card's slot window are
queued as text; a carriage return (`13`) speaks the line. Byte `144` (`$90`)
stops speech already in progress, as does `3` (Ctrl-C). DECtalk inline commands
are printable text, so `"[:np]HELLO"` is sent exactly the same way.

### Any slot works

The card decodes no address lines. It relies entirely on `/DEVSEL`, which the
motherboard asserts for whichever slot the card is in, so it works in **any slot
from 1 to 7** with no jumpers and no firmware change. Only the `DR` constant in
BASIC changes:

| Slot | Address | `DR` | | Slot | Address | `DR` |
|---:|---:|---:|---|---:|---:|---:|
| 1 | `$C090` | `-16240` | | 5 | `$C0D0` | `-16176` |
| 2 | `$C0A0` | `-16224` | | 6 | `$C0E0` | `-16160` |
| 3 | `$C0B0` | `-16208` | | 7 | `$C0F0` | `-16144` |
| 4 | `$C0C0` | `-16192` | | | | |

The window is `$C080 + 16 × slot`. A0-A3 are intentionally not decoded, so all
16 addresses in it are mirrors of the same write-only register.

On an Apple II+ note that slot 0 holds the Language Card and slot 6 is almost
certainly your Disk II, so 2, 4 or 5 are the practical choices.

## How it works

Core 0 receives bytes from an Apple II slot write cycle using RP2040 PIO. Core 1
runs DECtalk synthesis and feeds the audio path. There is no slot ROM, no status
register, and no read cycle — the card is write-only, which is what keeps the
hardware down to two logic chips.

```
Apple D0-D7      ->  U2 74LVC245  ->  Pico GP0-GP7
/DEVSEL OR R/W   ->  U1 74LVC32   ->  Pico GP8   (/WRSEL)
```

Both logic chips run from the **Pico's 3.3 V rail**, not the Apple's +5 V. LVC
inputs carry no clamp diode to V<sub>CC</sub> and are specified to 5.5 V
independent of V<sub>CC</sub>, so feeding them 5 V Apple TTL is the
datasheet-supported case rather than a tolerated one. That is what removes the
need for series resistors, and it means power sequencing does not matter.

The PIO program keeps the newest data sample taken wholly inside the `/WRSEL`
low pulse and pushes it when the strobe rises. This matters: a 6502 does not
drive valid data until well after `/DEVSEL` falls, so sampling at the start of
the window would latch garbage. Sampling at the end is what conventional
Apple II cards do with a '374.

The bus state machine runs on **PIO1** and the I2S implementation on **PIO0**,
so the two never contend for a state machine. The firmware disables the internal
pulls on GP0-GP7 and enables a pull-up only on GP8.

## The card

Left to right across the top: the speaker, the **I2S GAIN** DIP switch `SW2`
above the MAX98357A I2S amplifier, the **PAM VOLUME** trimmer `RV1` above the
HW-104 PAM8403 class-D module, and the Raspberry Pi Pico with the reset button
`SW1` beside it. Along the bottom: the speaker selector `J7` with its two
shunts at the far left, the PWM filter and gain resistors, `U2` (74LVC245, the
wide SOIC-20) and `U1` (74LVC32, SOIC-14), and the supply Schottky `D1` at the
right-hand end. The slot edge connector is `J1`.

The Pico and both amplifier modules plug into pin headers; everything else is
soldered to the board, the two logic chips directly as SOIC parts.

### Gerbers

[`pcb/gerbers-v2.zip`](pcb/gerbers-v2.zip) is the fabricated revision 2 board,
exported from KiCad:

| | |
|---|---|
| Size | 149.9 × 77.4 mm |
| Layers | 2, 1.6 mm |
| Minimum track and clearance | 0.2 mm |
| Smallest drill | 0.3 mm |
| Files | copper, mask, paste and silkscreen for both sides, edge cuts, PTH and NPTH drill, KiCad job file |

The job file leaves the surface finish unspecified. The card seats in an
Apple II slot, so a hard-wearing finish on the edge fingers is worth choosing
when ordering.

### Bill of materials

Designators match the board silkscreen and `perfectpaul2.net`.

| Ref | Qty | Value | Part / footprint | Function |
|---|---:|---|---|---|
| `A1` | 1 | Raspberry Pi Pico | on 2 × 20 pin headers | RP2040 module |
| `U1` | 1 | `74LVC32` | SOIC-14, 3.9 mm body | `/WRSEL` strobe gate |
| `U2` | 1 | `74LVC245` | SOIC-20, 7.5 mm wide body | data bus buffer |
| `D1` | 1 | `1N5817` | DO-41 Schottky | Apple +5 V into the card's own rail |
| `R1`, `R2` | 2 | 10 kΩ | axial | pull-ups on `R/W` and `/DEVSEL` |
| `R3`, `R4` | 2 | 1 kΩ | axial | PWM low-pass, series elements |
| `R5`, `R6` | 2 | 100 kΩ | axial | gain selector legs |
| `R7` | 1 | 1 kΩ | axial | gain selector current limit |
| `RV1` | 1 | 20 kΩ | Piher PT-6 vertical trimmer | PAM8403 volume |
| `C1`, `C2` | 2 | 22 nF | ceramic disc, 5 mm pitch | PWM low-pass, shunt legs |
| `C3` | 1 | 10 µF | radial electrolytic, 5 mm | PWM DC block, `+` toward the filter |
| `C4`, `C5` | 2 | 100 nF | ceramic disc | decoupling at `U1` and `U2` |
| `C6` | 1 | 100 nF | ceramic disc | reset debounce, across `SW1` |
| `C7` | 1 | 10 µF | radial electrolytic, 5 mm | reservoir on the 5 V card rail |
| `C8` | 1 | 100 nF | ceramic disc | decoupling on the 5 V card rail |
| `SW1` | 1 | — | 6 mm tactile push button | reset |
| `SW2` | 1 | — | 4-position DIP slide switch | MAX98357A gain |
| `J1` | 1 | — | Apple II card-edge fingers | slot connector |
| `J2`, `J3`, `J4` | 3 | — | 1 × 7 pin header, 2.54 mm | amplifier module sockets |
| `J5`, `J6` | 2 | — | 1 × 2 pin header | speaker, MAX98357A speaker output |
| `J7` | 1 | — | 2 × 3 pin header + 2 shunts | speaker source selector |

Modules and off-board parts:

| Qty | Part | Notes |
|---:|---|---|
| 1 | MAX98357A I2S amplifier breakout | Adafruit pinout; plugs into `J2` |
| 1 | PAM8403 class-D module (HW-104) | plugs into `J4` and `J3` |
| 1 | Small 4–8 Ω speaker | to `J5`; keep speaker power modest when drawn from the slot |

Both amplifiers can stay fitted; `J7` chooses which one drives the speaker. A
card built for one backend only needs just that module.

## Schematic

### Electrical approach

Everything on the card except the Apple bus itself and the amplifier supply
runs at **3.3 V**, taken from the Pico's `3V3_OUT` pin (physical pin 36): `U1`
and `U2` are both powered from it.

The LVC family is the right part for this job for one specific reason: its
inputs have **no clamp diode to V<sub>CC</sub>**. The datasheet specifies the
I/O pins to 5.5 V independent of V<sub>CC</sub>, including V<sub>CC</sub> = 0
(the `Ioff` partial-power-down specification). Feeding 5 V Apple TTL into a
3.3 V-powered LVC input is therefore the manufacturer-supported case. 74HC or
74LV parts would not do: their input clamp diodes would conduct Apple +5 V into
the 3.3 V rail.

What that buys:

- **No series resistors.** `U2`'s B outputs are push-pull CMOS on the same
  3.3 V rail as the Pico's inputs, so there is no overvoltage to limit.
- **No power-sequencing hazard.** The 5 V tolerance holds at V<sub>CC</sub> = 0,
  so it does not matter whether the Apple's +5 V or the Pico's 3.3 V comes up
  first.
- **A light load on the Apple data bus** — a few microamps per line.

Voltage thresholds line up with no translation trick. LVC at
V<sub>CC</sub> = 3.0–3.6 V specifies V<sub>IH</sub> = 2.0 V and
V<sub>IL</sub> = 0.8 V, and Apple TTL levels (≥ 2.4 V high, ≤ 0.5 V low) sit
comfortably inside them.

### Bus interface

```
Apple II slot                    3.3 V logic                         Pico

D0 (pin 49) ---------------> U2 A0     U2 B0 ------------------------> GP0
D1 (pin 48) ---------------> U2 A1     U2 B1 ------------------------> GP1
  ...                                    ...
D7 (pin 42) ---------------> U2 A7     U2 B7 ------------------------> GP7

/DEVSEL (pin 41) --+-- R2 10k --> 3V3
                    \
                     U1 gate 1, 74LVC32 OR --------------------------> GP8
                    /
R/W (pin 18) ------+-- R1 10k --> 3V3

/WRSEL = /DEVSEL OR R/W
```

`/WRSEL` is low only for a write to the selected slot's `$C0n0-$C0nF` device
window. The Pico only receives bus signals and never drives the Apple II data
bus. The data pins run backwards on the slot: D7 is pin 42 and D0 is pin 49.

**`R1` and `R2` are not optional.** `U1` runs from the Pico's 3.3 V rail, so it
is live whenever the Pico is — on the bench over USB, and with the card
installed while the Apple II is switched off. In that state `/DEVSEL` and `R/W`
float, two floating CMOS inputs can settle low, `/WRSEL` asserts on its own, and
the synthesiser speaks noise. 10 kΩ to 3V3 holds them high when the Apple is not
driving them, and is invisible when it is.

No address lines are decoded: A0–A15, `/IOSEL`, `/IOSTROBE`, `/RES` and the
interrupt and DMA daisy chains on `J1` are all unconnected.

### U2: 74LVC245 pin by pin

| Pin | Name | Connection |
|---:|---|---|
| 1 | DIR | 3.3 V — A to B, permanently Apple to Pico |
| 2–9 | A0–A7 | Apple D0–D7, slot pins 49 down to 42 |
| 10 | GND | ground |
| 11–18 | B7–B0 | Pico GP7 down to GP0 |
| 19 | /OE | ground — always enabled |
| 20 | VCC | 3.3 V, decoupled by 100 nF |

`/OE` low is intentional. Direction is fixed Apple-to-Pico, so the A side is
always an input and `U2` cannot drive the Apple bus; the PIO only captures while
`/WRSEL` is low.

### U1: 74LVC32 pin by pin

| Pin | Name | Connection |
|---:|---|---|
| 1 | 1A | Apple `/DEVSEL`, slot pin 41, and `R2` 10 kΩ to 3.3 V |
| 2 | 1B | Apple `R/W`, slot pin 18, and `R1` 10 kΩ to 3.3 V |
| 3 | 1Y | Pico GP8, directly |
| 4, 5, 9, 10, 12, 13 | unused inputs | ground |
| 6, 8, 11 | unused outputs | no connection |
| 7 | GND | ground |
| 14 | VCC | 3.3 V, decoupled by 100 nF |

The unused inputs are grounded deliberately: a floating CMOS input can sit near
mid-rail, drawing crowbar current and oscillating.

### Pico connections

These are the only Pico pins the card uses.

| Function | GPIO | Physical pin | Connection |
|---|---:|---:|---|
| D0–D7 | GP0–GP7 | 1, 2, 4, 5, 6, 7, 9, 10 | `U2` B0–B7 |
| `/WRSEL` | GP8 | 11 | `U1` pin 3 |
| I2S LRCLK / WS | GP21 | 27 | `J2` pin 1, MAX98357A LRC |
| I2S BCLK | GP20 | 26 | `J2` pin 2, MAX98357A BCLK |
| I2S data | GP22 | 29 | `J2` pin 3, MAX98357A DIN |
| PWM audio | GP28 | 34 | `R3`, into the low-pass filter |
| Reset | RUN | 30 | `SW1` and `C6` to ground |
| 3.3 V out | 3V3_OUT | 36 | `U1`, `U2`, `R1`, `R2`, `C4`, `C5` |
| Card power in | VSYS | 39 | the 5 V card rail, `D1` cathode |
| Ground | GND | 3, 8, 13, 18, 23, 28, 38 | all seven tied to ground |

Left unconnected: `VBUS` (pin 40), `3V3_EN` (37), `ADC_VREF` (35), `AGND` (33),
and GP9–GP19, GP26, GP27. GP25 is the on-board LED, which the firmware uses as a
ready indicator.

Two pins are worth never touching by hand:

- **VBUS, pin 40**, is USB +5 V. The card feeds `VSYS`, pin 39, one pin away;
  feeding `VBUS` instead would defeat `D1` and back-feed the Apple's +5 V rail
  from USB.
- **3V3_EN, pin 37.** Grounding it disables the Pico's regulator, which also
  takes `U1` and `U2` down.

Nothing else may drive GP0–GP7: `U2` drives all eight push-pull, with nothing in
series. GP0 and GP1 are UART0's default pins, so `CMakeLists.txt` disables UART
stdio and `main.c` fails the build if it is ever re-enabled. Debug output goes
over USB CDC.

### Power

```
Apple +5 V (slot pin 25) --->|--- VCC, the card's 5 V rail ---+--> Pico VSYS (pin 39)
                           D1 1N5817                          +--> J2 pin 7, MAX98357A Vin
                                                              +--> J4 pin 6, PAM8403 5 V
                                                              +--> R6, R7 (gain selector)
                                                              +--> C7 10 uF + C8 100 nF

Pico 3V3_OUT (pin 36) -------------------------------------------> U1, U2, R1, R2, C4, C5

Apple GND (slot pin 26) -----------------------------------------> common ground
```

`D1` stops USB power applied to the Pico from feeding back into the Apple II's
+5 V rail. It is a Schottky because its drop lands directly on the amplifier
supply, and 0.4 V costs less output power than a 1N400x's 0.7 V. **Everything
the card powers is on the cathode side**, so the amplifiers also work when the
card runs from USB on the bench. On the board, the band on `D1` — the cathode —
faces away from the slot connector.

`C7` and `C8` sit beside the amplifier headers, where the current is drawn. `C8`
handles the amplifiers' switching frequency; `C7` covers the audio range, so the
rail does not sag on loud passages. The logic load on `3V3_OUT` is well under a
milliamp, nowhere near the Pico regulator's budget.

**Never connect Apple +5 V to `3V3_OUT`.**

### Reset button

`SW1` grounds the Pico's `RUN` pin; release it and the card reboots and speaks
its ready message again. `C6`, 100 nF, is in parallel with the button and
debounces it against `RUN`'s internal pull-up of about 50 kΩ (a 5 ms time
constant). No external pull-up is needed.

Hold `BOOTSEL`, tap `SW1`, release `BOOTSEL`, and the Pico comes up as its USB
bootloader drive — reflashing without pulling the card or the cable. The Apple
II's own reset does **not** reach the card: slot pin 31 (`/RES`) is not wired,
so Ctrl-Reset leaves the Pico running.

### Connectors

| Ref | Pins | Connection |
|---|---|---|
| `J1` | card edge | Apple II slot |
| `J2` | 1 × 7 | MAX98357A: 1 LRC, 2 BCLK, 3 DIN, 4 GAIN, 5 SD, 6 GND, 7 Vin |
| `J6` | 1 × 2 | MAX98357A speaker output: 1 `−`, 2 `+` |
| `J4` | 1 × 7 | PAM8403 input and power: 1 L in, 2 GND, 3 R in, 6 5 V, 7 GND |
| `J3` | 1 × 7 | PAM8403 speaker output: 6 `+`, 7 `−` |
| `J7` | 2 × 3 | speaker source selector, see [Selecting the amplifier](#selecting-the-amplifier) |
| `J5` | 1 × 2 | the speaker: 1 `+`, 2 `−` |

`J2` follows the Adafruit MAX98357A breakout's own pinout, so the module drops
straight on. `J4` pins 1 and 3 carry the same mono signal, since the PAM8403 is
a stereo part fed one channel. `J3` and `J4` are seven-pin headers because that
is the module's pin spacing; the unlisted pins are unconnected. `SD` on `J2`
pin 5 is left open, so the MAX98357A is always enabled.

## Build

The firmware is a target for [DECtalkMini](https://github.com/dectalk/DECtalkMini).
**This repository deliberately does not vendor that tree** — see
[Licensing](#licensing). Fetch it yourself and drop this target in:

```bash
git clone https://github.com/dectalk/DECtalkMini
cp -r pico-apple2 DECtalkMini/platforms/

export PICO_SDK_PATH=/path/to/pico-sdk
export PICO_EXTRAS_PATH=/path/to/pico-extras
cd DECtalkMini/platforms/pico-apple2
cmake --preset pico-pwm-release        # or pico-i2s-release
cmake --build --preset pico-pwm-release
```

Requires Pico SDK 2.x and pico-extras. Two executables are produced:

- `dectalk_apple2.uf2` — the card firmware
- `dectalk_selftest.uf2` — speaks a phrase loop with no Apple II and no slot
  wiring attached, for bringing up the audio path on its own

Build the self test with the **same preset as the firmware**. It follows
`DECTALK_AUDIO_I2S`, so a self test built for the other backend is silent by
construction and tells you nothing about the one you are actually using.

### Talking to it from a terminal

The firmware keeps USB CDC as a bench input using the same line protocol as the
slot, so you can drive the card with no Apple II attached. `tools/paul-say.sh`
wraps that:

```bash
./tools/paul-say.sh "Hello from the terminal."
./tools/paul-say.sh                 # interactive, Ctrl-D to quit
./tools/paul-say.sh -l              # just listen to the card's output
```

It is the fastest way to audition DECtalk phrasing, including phoneme
spellings, without rebuilding and reflashing. If you would rather use minicom:
turn **hardware flow control off**. It defaults to on, the Pico's CDC never
asserts CTS, and the card then ignores everything you type and looks dead.
Never open the port at 1200 baud either - that is the Pico's BOOTSEL-reset
trigger.

### If the build fails to link

Older DECtalkMini checkouts fail on every `NO_FILESYSTEM` target with
`region RAM overflowed` — the 390 KB dictionary lands in `.data` and overflows
the RP2040's 264 KB of SRAM. This was
[issue #40](https://github.com/dectalk/DECtalkMini/issues/40), fixed upstream in
August 2026. If you hit it, update DECtalkMini. Verify with
`arm-none-eabi-size -A`: `main_dict` belongs in `.rodata`, and `.data` should be
about 25 KB, not about 424 KB.

### The spoken ready message

The card says **"Perfect Paul Two ready."** when the Apple II is switched on.
`DECTALK_SPEAK_STARTUP_BANNER` is `ON` by default; build with
`-DDECTALK_SPEAK_STARTUP_BANNER=OFF` for a silent boot. The wording lives in
`DECTALK_STARTUP_BANNER_TEXT` at the top of `main.c`.

That string spells "perfect" phonemically, as
`[:phone arpa speak on][prrfihkt][:phone arpa speak off]`, and **should not be
simplified back to plain text**. `perfect` has no entry in `dic/dtalk_us.dic`,
so it falls through to the letter-to-sound rules and is stressed as the verb,
per-FECT — nearly every other English `-ect` word takes final stress (affect,
collect, correct, detect). `paul`, `two` and `ready` all have dictionary
entries and stay as ordinary text. Keep the trailing `\x0b`, which is what
tells DECtalk to speak the buffer.

It is spoken after core 1 signals readiness, so the card is already accepting
slot writes while it announces itself. Note this is a **power-up** message, not
a reset message: slot pin 31 (`/RES`) is not wired to the Pico's `RUN` pin, so
Ctrl-Reset does not re-trigger it.

## Audio

**Both paths work on the card.** PWM is GP28 through a filter into the
PAM8403; I2S is GP20/21/22 into the MAX98357A. Audio quality is
indistinguishable between them. Which one the firmware drives is chosen at
build time (`pico-pwm-release` or `pico-i2s-release`); which one reaches the
speaker is chosen with `J7`.

GP28 **cannot drive a speaker directly** — the PWM path always needs an
amplifier behind its filter.

### PWM output filter

DECtalk here is an 11025 Hz stream with nothing above 5.5 kHz, while
`pico_audio_pwm` carries a ~353 kHz 1-bit carrier. That gap is enormous, so
filtering hard costs nothing. Two poles near 7 kHz, then a DC block into the
volume trimmer:

```
GP28 --[R3 1k]--+--[R4 1k]--+--|(--+
                |           |  C3  |
             C1 22nF     C2 22nF  10uF      RV1 20k ---> PAM8403 L and R in
                |           |  + on the      |
               GND         GND  filter side GND
```

| Ref | Value | Function |
|---|---|---|
| `R3`, `R4` | 1 kΩ | series elements of the two-pole low-pass |
| `C1`, `C2` | 22 nF | shunt legs, 1/(2π·1k·22n) = 7.2 kHz per section |
| `C3` | 10 µF, **`+` toward the filter** | DC block; the PWM node idles around 1.65 V |
| `RV1` | 20 kΩ | volume trimmer, wiper into the PAM8403 |

`C3`'s orientation follows from the two DC potentials: the filter side sits at
the PWM output's average, about 1.65 V at idle, while `RV1` holds the other side
at 0 V. So `+` faces the filter — the opposite of the usual rule of thumb that a
coupling capacitor's `+` faces the amplifier input.

`RV1` at 20 kΩ is high enough not to disturb the filter. The two RC sections are
unbuffered and load each other, so the real response is not a textbook
two-pole, but it still suppresses the carrier far better than a single pole. That
matters most with a class-D amplifier, which switches at a few hundred kHz itself
and would intermodulate with any surviving carrier.

### Selecting the amplifier

**Both are bridge-tied-load class-D amplifiers**: on both, the speaker `−`
terminal is not ground but a second switching output driven antiphase to `+`.
So:

- **Never ground a speaker output** on either module. It shorts a half-bridge.
- **Never tie the two modules' `−` outputs together.** That parallels two active
  drivers.

Both speaker leads are therefore switched, by `J7`, a 2 × 3 header carrying two
shunts. The middle row is the speaker and each outer row is one amplifier:

```
        left column      right column
 row 1   1  I2S-          2  I2S+       MAX98357A
 row 2   3  SPK-          4  SPK+       to the speaker
 row 3   5  PAM-          6  PAM+       PAM8403
```

| To select | Fit shunts |
|---|---|
| **I2S** (MAX98357A) | 1–3 and 2–4 |
| **PWM** (PAM8403) | 3–5 and 4–6 |

**Both shunts go vertically, one per column.** Every horizontal position is
destructive: 1–2 shorts the MAX98357A's two outputs, 5–6 the PAM8403's, and 3–4
shorts the speaker leads across whichever amplifier is selected. Never fit four
shunts. Unlike a DPDT switch, the header has no make-before-break moment that
could bridge both amplifiers on the way past. Leaving the unselected amplifier
powered into an open circuit is harmless.

### The gain selector

The MAX98357A picks one of five gains from what its `GAIN` pin is tied to. `SW2`
is a 4-position DIP; position *N* bridges pin *N* to pin *9−N*:

| Position | Connects `GAIN` to | Gain |
|---:|---|---|
| 1 | ground via `R5` 100 kΩ | 15 dB |
| 2 | ground directly | 12 dB |
| 3 | 5 V via `R7` 1 kΩ | 6 dB |
| 4 | 5 V via `R6` 100 kΩ | 3 dB |
| *none closed* | floating | 9 dB |

Close **at most one** — the silkscreen reads *SELECT ONE!*. Four positions cover
all five gains, because "floating" is simply every switch open.

`R7` makes a wrong setting harmless rather than destructive. Without it, closing
positions 2 and 3 together would short the 5 V rail straight to ground through
two switch contacts. With 1 kΩ in that leg the worst case is 5 mA, and no
combination of positions can short the rail. 1 kΩ is small enough against the
MAX98357A's internal `GAIN` bias network that position 3 still reads as "tied to
5 V".

### Clock and supply notes

The **I2S** build runs the RP2040 at the default 125 MHz, because
`pico_audio_i2s` derives its own dividers from `clk_sys`. The **PWM** build runs
at **96 MHz**: `pico_audio_pwm`'s PIO program assumes a 48 MHz PIO clock and the
library never sets a divider, so at 125 MHz everything plays 2.6× too fast. 96 MHz
with an exact ÷2 keeps DECtalk twice the CPU budget that
`set_sys_clock_48mhz()` would leave it. The bus interface works at both clocks.

Keep speaker power modest when drawing it from the slot: an amplifier at volume
can pull most of an amp from +5 V, which is acute on an Apple II+ whose supply
is already loaded by its DRAM and a Language Card.

## Demo programs

In [`basic/`](basic/), all verified on hardware. Renderings of what they should
sound like are in [`audio/`](audio/), produced from the DECtalk native build so
you can listen without an Apple II.

A ready-to-boot 140 KB image with all of them installed is in
[`disk/perfect-paul.dsk`](disk/perfect-paul.dsk) - boot it and `RUN` any of the
names below. It is a **ProDOS** disk, so it carries Apple's `PRODOS.SYS` and
`BASIC.SYSTEM` alongside the programs; those are Apple's, are not covered by
this repository's licence, and are there only to make the disk bootable. The
listings in [`basic/`](basic/) are the source of record, and
[Rebuilding the disk image](#rebuilding-the-disk-image) below shows how to
regenerate the disk from them.

| Program | What it does |
|---|---|
| `SPEAK.bas` / `APPLESPEECH.bas` / `PERFPAUL.bas` | Type a line, hear it spoken |
| `DAISY.bas` | Sings *Daisy Bell* in phoneme mode, ~23 s |
| `ELIZA.bas` | A talking Weizenbaum-style therapist |
| `SINGCOMP.bas` | Nine voices hold a singing competition, then argue about it |
| `YELSUB.bas` | Sings *Yellow Submarine*, 59 s of music in 23 phrases |
| `VOICES.bas` | A sung four-part greeting, then all nine voices introduce themselves |
| `HAL.bas` | Paul reshaped into HAL 9000 |
| `MANGER.bas` | *Away in a Manger*, 58 s |
| `ANGELS.bas` | *Angels We Have Heard on High*, 35 s |
| `BLOWMAN.bas` | *Blow the Man Down*, 14 s |

`DAISY` uses `[:phone arpa speak on]` with explicit `<duration,pitch>` on each
phoneme. The arrangement comes from the author's own `sing_daisy()` in
[Talker-80](https://github.com/lambdamikel/Talker-80). DECtalk note *n* maps to
MIDI note *n*+35, so n=10 is A2 at 110 Hz if you want to transpose it.

`ELIZA` has 21 keywords with rotating responses, pronoun reflection, and generic
fallbacks, and speaks every reply. It reads input with `GET` rather than
`INPUT`, because `INPUT` splits on commas and prints `EXTRA IGNORED` the moment
anyone types one.

### The VCF West 2025 demos

`SINGCOMP`, `YELSUB`, `VOICES` and `HAL` are translated from the **DECtalk
DTC01 demos** on the Talker/80 Model III disk shown at VCF West 2025, in
[Talker-80](https://github.com/lambdamikel/Talker-80). Those demos drive a real
DTC01 over a serial port; the TRS-80 side is a loop that pushes the bytes of a
text file out through `USR` calls. The transport has nothing in common with a
`POKE` to a slot register, but **the DECtalk payload is identical**, which is
what makes them portable at all.

The Talker/80 demos on the same disk are *not* directly portable, but not
because they use some other synthesiser family. Talker/80 drives an **Epson
S1V30120**, which carries a **DECtalk version 5** image - the same part, and the
same image, as the Emic 2. So both sides of that disk speak DECtalk. The gap is
one of *version*, not of language.

DECtalkMini is a different and older DECtalk generation; its `[:version]`
response reports `4.99`, and its command set is closer to the DTC01's than to
V5's. That is precisely why the DTC01 demos carried over with no command changes
at all, while the Talker/80 demos assume V5-era syntax and would need adapting
phrase by phrase.

(If you have met Talker/80 or LambdaSpeak's SP0256-AL2 mode, note that is an
*emulation* layered on DECtalk, not an SP0256 part. There is no SP0256 anywhere
in this story.)

Two things had to change beyond the transport:

- `VOICES` used `[:nv]`, a user-defined voice this DECtalk build does not have,
  which would have spoken an error. Dennis and Wendy replace that line - which
  makes the count genuinely nine, where the original narration promised nine and
  delivered eight.
- `YELSUB` arrives as two bracketed groups of 39 s and 20 s. Both are far past
  the 254-character limit on one utterance, so they are split at the `,<100,20>`
  phrase markers into 23 utterances.

### Pacing, and why these need it

The card is write-only. There is no status register and no flow control, and its
line queue holds **8 utterances**. When that queue fills, the firmware blocks
core 0, which stops draining the bus FIFO, and further writes are **silently
dropped** - you hear speech garble rather than an error.

`DAISY` never hits this because it sends only five utterances. `SINGCOMP` sends
23 and `YELSUB` 23, so both have to pace themselves. Each `DATA` item carries
its own length in milliseconds, exact for sung phrases because the durations are
in the notation:

```basic
2000  DATA "[IH<250,24>N DHAX<150,25> TAW<750,27>N ...]",2350
```

and the wait is

```basic
950 WT = MS * .9 * PF -  LEN (S$) * SD
```

`MS * .9` converts milliseconds to loop iterations, since about 900 empty
Applesoft `FOR`/`NEXT` iterations take a second. The second term matters more
than it looks: `POKE DR, ASC ( MID$ (S$,I,1))` over a 140-character phrase takes
roughly half a second on a 1 MHz 6502, which was **63% of the gap** before it
was accounted for.

Two knobs, both at the top of each program:

| | Default | Raise it if | Lower it if |
|---|---|---|---|
| `PF` | `.9` | speech garbles | you want it tighter still |
| `SD` | `3` | long phrases lag but short ones do not | long phrases run ahead |

`PF = .9` deliberately runs slightly *ahead* of real time, letting the 8-deep
queue absorb the lead so phrases play back to back. That turns the queue from a
hazard into the thing that makes singing gapless. `.8` still only reaches about
4 utterances deep; `.7` gets close to filling it and risks dropped characters.

`SD` is an estimate of the Applesoft send loop, not a measurement, so it is the
one to reach for if the gap scales with phrase length.

### Getting a demo off a TRS-80 disk

The DTC01 demos started life on a Model III floppy.
[`tools/trs80-extract.py`](tools/trs80-extract.py) reads a JV3 image, lists its
TRSDOS directory, and pulls files out - detokenizing Level II BASIC on the way:

```bash
tools/trs80-extract.py VOICDEMO.jv3 --list
tools/trs80-extract.py VOICDEMO.jv3 --cat 'SINGCOMP/TXT'            # a text file
tools/trs80-extract.py VOICDEMO.jv3 --cat 'SEND FILE' --detok       # a BASIC program
tools/trs80-extract.py VOICDEMO.jv3 --raw > flat.img                # ordered sectors
```

Extraction is a content scan over the ordered sector image rather than a walk of
TRSDOS granule chains, which is enough for the contiguous files these demo disks
use. One wrinkle it handles for you: a search string often appears **twice** -
once inside a tokenized BASIC program and once in the standalone data file - so
for a text extract it takes whichever occurrence yields the longest clean run,
and stops at the first non-text byte rather than running on into the rest of the
disk.

### Adding a song to the disk

End to end, a DECtalk song file becomes a program on the disk in three steps.
`ANGELS` is used throughout as the example; substitute your own name, up to 15
characters, letters and digits, starting with a letter.

```bash
# 1. translate: DECtalk song file -> paced Applesoft listing
tools/dt2applesoft.py "ANGELS WE HAVE HEARD ON HIGH.txt" \
    --title "ANGELS WE HAVE HEARD ON HIGH" \
    --credit "traditional, public domain" > basic/ANGELS.bas

# 2. import: listing -> tokenized Applesoft on the disk
java -jar AppleCommander-ac.jar -bas disk/perfect-paul.dsk ANGELS < basic/ANGELS.bas

# 3. verify: read it back and confirm nothing was mangled
java -jar AppleCommander-ac.jar -l disk/perfect-paul.dsk | grep ANGELS
java -jar AppleCommander-ac.jar -e disk/perfect-paul.dsk ANGELS | diff - basic/ANGELS.bas
```

**Do not skip step 3.** The `diff` will show cosmetic reformatting from the
detokenizer - `.9` prints as `0.9`, `-16192` as `- 16192`, spacing shifts - so
what you are looking for is a *line going missing*, which is what the bare-`REM`
bug does. See [Rebuilding the disk image](#rebuilding-the-disk-image).

Then `RUN ANGELS` from the `]` prompt. On real hardware the disk image also has
to reach the machine, which on a Floppy Emu means copying it to the SD card as
well - editing the image in place is not enough.

### What the translator handles

Together with `trs80-extract.py` above, these two cover the whole path from a
TRS-80 floppy to a program on an Apple II disk. **AppleCommander is the one
piece not vendored here** - it is a separate GPL project with its own releases,
linked below.

[`tools/dt2applesoft.py`](tools/dt2applesoft.py) exists so none of this has to
be redone by hand.

It handles the parts that are easy to get wrong:

- **Splitting.** A song often arrives as one bracketed group of several hundred
  characters; the firmware truncates an utterance at 254 and Applesoft will not
  accept a line over 239. Both ceilings are hard limits.

  **Words are never split.** In this notation a word like `IH<250,24>N` is one
  unit meaning "in" - the timing rides on the first phoneme and the rest of the
  word follows inside the same unit - so whitespace is the only word boundary.
  Breaking between `IH<250,24>` and `N` puts half a word in the next utterance,
  which is plainly audible. Some files carry no whitespace at all, the whole
  song being a single enormous word; only then does the splitter fall back to
  cutting at phoneme tokens, because there is nothing else to cut at.

  *Where* inside the budget it breaks decides how the rest sounds. Among the
  break points in the last 45% of a full chunk it breaks after the word carrying
  the **longest duration**: a long note usually ends a sung phrase, so the seam
  falls where a singer would breathe. On the carols here that lifted the mean
  note at a seam from about 300 ms to about 730 ms.
- **Timing.** Each utterance's length is summed from its `<duration>` fields and
  written into the `DATA` line, so the pacing is derived rather than guessed.
- **Voices.** Some files ask for `[:nv]`, a user-defined voice this build does
  not have and which would speak an error. The tool substitutes a real one and
  records the substitution in a `REM`.
- **Command spelling.** Files in the wild use `[:phone on]`,
  `[:phoneme arpabet on]` and other variants; all are normalised to
  `[:phone arpa speak on]`, the spelling `DAISY` proved on hardware.
- **`[:dv]` voice shaping** is dropped unless you pass `--keep-dv`, because
  support for it here is unverified and an unrecognised command is *spoken*
  rather than ignored.

It refuses to emit rather than produce a listing that would fail: over-long
lines, over-long utterances, or a bare `REM` line.

### A note on what to translate

The three carols above are traditional and long out of copyright, which is why
they are here. Much of the DECtalk song archive is not - it is largely recent
popular music, and a phoneme transcription is still the lyric. Translating
whatever you like for your own disk is one thing; publishing it is another. The
tool works on any input, and that choice is yours to make.

### Rebuilding the disk image

[AppleCommander](https://github.com/AppleCommander/AppleCommander) imports a
listing as tokenized Applesoft:

```bash
java -jar AppleCommander-ac.jar -bas disk/perfect-paul.dsk SINGCOMP < basic/SINGCOMP.bas
```

**Never leave a bare `REM` line in a listing you import.** AppleCommander's
tokenizer makes it swallow the following line, so

```
140  REM
150 DR =  - 16192
```

becomes one comment, `DR` is never assigned, and every `POKE DR,...` goes to
zero page. It looks exactly like a dead card. Verify any import by exporting it
again with `-e` and diffing the quoted literals; the detokenizer reformats
numbers (`.9` prints as `0.9`, `-16192` as `- 16192`), so compare literals
rather than whole lines.

### Changing the slot

**Every demo program ships set to slot 4.** Each one sets `DR` on exactly one
line, so switching slots is a one-line edit — no other change is needed
anywhere:

| Program | Line to change |
|---|---|
| `DAISY.bas` | `30 DR = -16192: REM SLOT 4  ($C0C0)` |
| `ELIZA.bas` | `30 DR = -16192: REM SLOT 4  ($C0C0)` |
| `SPEAK.bas`, `APPLESPEECH.bas`, `PERFPAUL.bas` | `10 DR = -16192` |

Substitute the value for your slot from the [table above](#any-slot-works). For
a card in slot 5, for instance:

```basic
]LOAD ELIZA
]30 DR = -16176: REM SLOT 5  ($C0D0)
]SAVE ELIZA
]RUN
```

If you would rather not edit anything, compute it at run time from a slot
number — `$C080` is `-16256`, and each slot is 16 bytes further on:

```basic
10 S = 5 : DR = -16256 + 16 * S
```

That form is worth using in your own programs, since it makes the slot a single
obvious constant at the top rather than a magic negative number.

### Nothing to change in the firmware

Slot selection is *only* a BASIC concern. The card decodes no address lines, so
the same `.uf2` runs unmodified in any slot — there is no build option, jumper,
or constant to set. Moving the card between slots needs no reflash.

### Inline command gotcha

DECtalkMini lists voices **by name only** — `np`, `nb`, `nh`, `nf`, and so on.
The numeric form `[:n0]` that some other DECtalk implementations accept is
rejected, **and the rejection is spoken aloud** as a ~1.5 second error while the
rest of the utterance still works.

That failure mode generalises: an unrecognised command does not fail silently or
visibly, it just adds speech. Comparing two renders that both contain the error
will never reveal it. Render with the native `say` build and compare duration
against a known-good baseline instead.

## The SP0256-AL2 firmware

An **alternative firmware for the same card**. Flash
[`firmware/perfectpaul2-sp0256-i2s.uf2`](firmware/) instead of the DECtalk
build and the Apple II gains a **General Instrument SP0256-AL2** — the chip in
the Amstrad **SSA-1**, the Radio Shack **Speech/Sound Cartridge** and a
generation of 1980s allophone add-ons — emulated by LPC synthesis from its mask
ROM, not played back from samples.

No hardware change. Same slot interface, same 74LVC245, same audio stage, same
stop byte. The card cannot tell which firmware it is running.

It speaks two ways:

* **English text**, converted in firmware by the **NRL letter-to-sound rules**
  (NRL Report 7948, 1976). POKE a sentence, hear a sentence.
* **Allophones**, by name (`HH1 EH LL OW`) or by number — the authentic SP0256
  interface, and what every 1980s allophone listing is written in.

Source and full documentation: [`pico-apple2/sp0256/`](pico-apple2/sp0256/).

### Why it is a separate build, and why it can be shipped

The SP0256 core is **GPL-3**. The DECtalk core carries affirmative proprietary
notices from DEC, Fonix and Force. A single binary holding both could not be
distributed **by anybody**, because GPL-3 requires complete corresponding
source for the whole work and that source cannot be given for DECtalk.

So two executables is not a convenience, it is the only lawful arrangement —
and it has an upside. This repository has never been able to publish a
firmware binary. **This one it can**, source and `.uf2` together, under GPL-3.
It needs no DECtalkMini checkout at all; everything it compiles is in
`pico-apple2/sp0256/`.

### Flashing it

| file | |
|---|---|
| `firmware/perfectpaul2-sp0256-i2s.uf2` | the card firmware, I2S audio (GP20/21/22) |
| `firmware/perfectpaul2-sp0256-pwm.uf2` | the card firmware, PWM audio (GP28) |
| `firmware/perfectpaul2-sp0256-selftest-i2s.uf2` | self test, I2S — needs no Apple II |
| `firmware/perfectpaul2-sp0256-selftest-pwm.uf2` | self test, PWM |

Hold `BOOTSEL`, connect USB, copy the file to the RP2 volume. Pick the one
matching the audio stage you built — an image for the other backend is silent
by construction.

### Talking to it

One write register, as before. `SP = -16192` for slot 4, or
`SP = -16256 + 16 * SL`.

| byte | meaning | BASIC |
|---|---|---|
| `$B0` 176 | **English text** mode for every line from now on (the default) | `POKE SP,176` |
| `$B1` 177 | **allophone** mode for every line from now on | `POKE SP,177` |
| `$20`–`$7E` | text, buffered | `POKE SP,ASC(C$)` |
| `$0D` 13 | speak the buffered line | `POKE SP,13` |
| `$C0`–`$FF` | **one raw allophone**, code = byte AND 63, spoken at once | `POKE SP,192+A` |
| `$03`, `$90` 144 | immediate stop, queue dropped | `POKE SP,144` |

The mode byte is **sticky, not first-byte-only**, so a program can narrate in
English and drop into allophones for an effect without resetting the card. The
raw `$C0` channel works in **either** mode, because it is a separate channel
rather than a line — and it needs no CR, which is what a `POKE` loop over a
`DATA` table wants:

```basic
10 SP = -16192
20 POKE SP,176: REM ENGLISH
30 A$ = "HELLO THERE": GOSUB 100
40 POKE SP,177: REM ALLOPHONES
50 A$ = "HH1 EH LL OW": GOSUB 100
60 POKE SP,192+27: REM ONE ALLOPHONE, NO CR
70 END
100 FOR I = 1 TO LEN(A$): POKE SP,ASC(MID$(A$,I,1)): NEXT
110 POKE SP,13: RETURN
```

English text is the default on purpose: it makes this a drop-in for the
DECtalk firmware for any program that simply POKEs a sentence.
`basic/SP.ELIZA.bas` is `basic/ELIZA.bas` with four lines changed, and three of
those are comments — it only ever sent plain text.

In allophone mode a line is space- or comma-separated tokens, each either one
of the 64 datasheet mnemonics (any case) or a decimal number 0–63. Mixing is
fine: `HH1 7 LL 53` is the same as `HH1 EH LL OW`.

**There is no status register.** The slot interface is write-only — the PIO
program captures writes and the card never drives the data bus — so unlike the
real chip there is no LRQ or SBY to poll. Depth substitutes for flow control:
**4096 allophones**, about five minutes, are buffered ahead of the chip.
Applesoft pokes faster than the chip speaks, so a long unbroken passage can get
roughly fifteen seconds ahead before it starts dropping; `SP.PHRASES` shows the
pacing pattern.

### Text to speech

`pico-apple2/sp0256/nrl.c` implements NRL Report 7948, *Automatic Translation
of English Text to Phonetic Codes* (Elovitz, Johnson, McHugh and Shore, 1976) —
a US Government work. It is written from the report's own notation, not lifted
from a binary: the version Amstrad shipped in 1985 as the SSA-1's `|SAY` is a
self-relocating Z80 blob with no licence attached.

Two stages. First letter-to-sound, producing ARPAbet: longest-match rules
scanned by first letter, each with a left and right context in the report's
classes. Then phoneme-to-allophone, which is where the chip's positional
variants get chosen — `KK1`/`KK2`/`KK3`, `TT1`/`TT2`, and the vowel+r
allophones. Three decisions in that second stage carry most of the
intelligibility:

* **The vowel+r allophones.** `OR` `AR` `YR` `XR` exist because /r/ after a
  vowel is what the chip is worst at. They are used when the r **closes** the
  syllable; an r between two vowels is the next syllable's onset and stays a
  real `RR1`, or `VERY` comes out "vairy" and `SORRY` "sarry".
* **A pause in front of every plosive**, or its burst is inaudible.
* **Geminate collapse.** The exception table forces short vowels by doubling
  the following consonant — `BIZZY`, `WIMMIN` — which also asks the chip to say
  that consonant twice, and it audibly does.

The 1976 rules have no dictionary, so a small table of respellings runs first.
It began as the 35 words measured against the 1985 engine in
[animated-speaking-cpc-vector-head](https://github.com/lambdamikel/animated-speaking-cpc-vector-head),
then **seventeen of them turned out to be unnecessary or harmful** here,
because that engine held a cut-down ruleset in 5170 bytes of Z80 and this is
the full one. `HEAD BROUGHT SAID DOES MOTHER WHO GREAT BUILD THOUGHT THROUGH`
the rules get right unaided. `ONCE WHERE PEOPLE AGAIN DIGITAL DIGITIZE
DIGITIZED` the rules also get right and the respelling made **worse** — `WUNS`
voices the final s to a z, `WAIR` loses the `WH`. `nrl.c` records the reasoning
for every entry it keeps, and the five it adds.

It will mispronounce things. That is the trade for fitting in a few kilobytes,
and `host/nrl_test` plus the exception table are how a specific word gets fixed.

### The demo disk

[`disk/sp0256.dsk`](disk/) is a bootable 140K ProDOS disk, volume `/SP0256/`,
that starts in a menu. Listings are in [`basic/`](basic/) as `SP.*.bas`.

| program | |
|---|---|
| `SP.HELLO` | says hello three ways: names, raw POKEs, numbers. The smoke test |
| `SP.TALK` | type English, hear English |
| `SP.TYPE` | type allophones, hear allophones |
| `SP.SWEEP` | all 64 allophones with name, datasheet example word and duration, paced so the screen keeps up |
| `SP.PHRASES` | the same six sentences twice — hand-written allophones, then the rules |
| `SP.ELIZA` | Weizenbaum 1966, out loud |

The same programs are also on `disk/perfect-paul.dsk`, which has the room — but
the two firmwares are mutually exclusive, so the dedicated disk is the one to
reach for.

### The self test

The self test images need **no Apple II, no 74LVC245 and no slot traffic**.
They speak an eight-item script in a loop and name each item on the USB
console. **Flash one first on a new board** — if it is silent, the fault is in
the audio path rather than the bus interface.

Items 2 and 3 are the same sentence through the rules and then from allophones
written by hand, which is the comparison worth hearing, and item 8 is every
allophone the chip has, named as it sounds. That tour runs on the first pass
only, so the loop afterwards settles to about twenty seconds of sentences.

It compiles the firmware's **own** audio code rather than a copy, so a self
test that makes a sound is a firmware that makes the same sound.

### Testing it without hardware

`pico-apple2/sp0256/host/` builds the firmware's own protocol and voice code on
a PC, so a mistake shows up in a WAV rather than in a slot.

```bash
cd pico-apple2/sp0256/host && make
./pp2_render -o hi.wav "HELLO THERE"       # English, the default mode
./pp2_render -a -o hi.wav "HH1 EH LL OW"   # allophone mode
./pp2_render -p 219,199,237,245            # raw POKEs, byte for byte
./nrl_test HEAD LIVE BROUGHT               # what do the rules make of it
./nrl_test -x HEAD LIVE BROUGHT            # without the exception table
./run_tests.sh                             # the whole suite
```

`nrl_test -x` is the interesting one. A ruleset that gets `HEAD` and `HI` right
with the exception table **off** is not the NRL ruleset: it is documented to
read them as "heed" and "hih", and this implementation does. That, rather than
sounding plausible, is the evidence the rules are the real ones.

### The bug that cost an evening

Worth recording, because the shape of it is more instructive than the fix.

On hardware the card spoke its startup banner and then went **permanently
silent**. The self test did the same: item 1, then nothing. Every host test
passed. Sanitizers found nothing. The rule engine was briefly suspected and
cleared — it queued its 30 allophones correctly on the Pico.

Reading the chip's own state over USB gave it away:

```
hb item=1 wait=85 stage=0 chipq=29 lrq=0000 halted=1
```

29 allophones queued behind an ALD that could never be fetched.
`sp0256_micro()`'s HALT branch parks the chip with `filt.rpt = 1`, and
`sp0256_getNextSample()` returns early whenever `halted` is set **without
running the filter**, so nothing ever decrements `rpt` again. Since `micro()`
is gated on `rpt <= 0 && cnt <= 0`, it is never re-entered — so the *next*
allophone written can never be picked up. One utterance works; everything after
it is silence.

The fix is three lines in `ivoice_wr()`, and the first utterance renders
bit-identically before and after. Sent upstream as
[GmEsoft/SP0256_CTS256A-AL2#8](https://github.com/GmEsoft/SP0256_CTS256A-AL2/pull/8).

**The lesson is about the test harness, not the chip.** Both renderers — this
one and LambdaSpeak 4's — queue every allophone up front and stop as soon as
the chip goes idle. That is the natural way to write one, and it means neither
ever asked the chip to speak **twice**. A bug behind that assumption was
invisible to every test, on both projects, until real hardware spoke a second
sentence. `host/second_utterance` now guards it, under the heading "the chip
must speak more than once".

### Known limits

* **No status register.** No LRQ, no SBY, so nothing can ask whether the card
  is still talking. Depth and pacing instead.
* **A fixed pitch.** The SP0256-AL2 has no pitch control through the allophone
  interface. It cannot sing, and no amount of rule work changes that — the
  DECtalk firmware is the one that sings *Daisy*.
* **`AH` and `AX` are one sound.** The AL2 has no distinct /ʌ/, so "up" and "a"
  share a vowel.
* **1976 rules, no dictionary.** They will get words wrong.

## The Votrax SC-01 firmware

A **third firmware for the same card**. Flash
[`firmware/perfectpaul2-sc01-i2s.uf2`](firmware/) and the Apple II gains a
**Votrax SC-01-A**: the chip in the **Mockingboard**, the **Type 'N Talk** and
Tandy's **TRS-80 Voice Synthesizer**. It greets you at power-up with "Hello.
This is Perfect Paul two, with a Votrax voice."

No hardware change. Same slot interface, same 74LVC245, same audio stage,
same stop byte, and the same way to send English (`POKE` the text, then
`POKE 13`).

The voice is a simulation of the chip built from its die: MAME's `votrax`
device by Olivier Galibert, which runs the SC-01-A's own 512-byte phoneme ROM
through models of its switched-capacitor filters — F1, F2, F3, F4, the noise
shaper and the glottal wave — from capacitor areas measured on the die.
Nothing is sampled.

Source and full documentation: [`pico-apple2/sc01/`](pico-apple2/sc01/).

### What makes it shippable

It is the SP0256 arrangement again, with a third licence in the mix:

* **The core is BSD-3.** `pico-apple2/sc01/core/` is a plain-C port of MAME's
  `votrax.cpp`, copyright Olivier Galibert, and keeps that licence. MAME's
  original sits beside it in `vendor/mame-votrax/`, unmodified.
* **The firmware is GPL-3**, because its text mode uses the SP0256 firmware's
  `nrl.c`. BSD-3 code may be part of a GPL-3 work, and the BSD notice travels
  with the images in [`firmware/README.md`](firmware/README.md).
* **The phoneme ROM is included.** `rom/sc01a.bin` is a 512-byte dump of
  Votrax's mask ROM, checked against the hashes MAME lists. It ships for the
  same reason the AL2's mask ROM does: without it nobody can rebuild the
  firmware, and the UF2s contain it anyway.

There is no DECtalk anywhere in it. It builds as its own CMake project from
`pico-apple2/sc01/` plus two shared files, `pico-apple2/sp0256/nrl.c` and
`pico-apple2/apple2_slot_rx.pio`.

### Flashing the SC-01 images

| file | |
|---|---|
| `firmware/perfectpaul2-sc01-i2s.uf2` | the card firmware, I2S audio (GP20/21/22) |
| `firmware/perfectpaul2-sc01-pwm.uf2` | the card firmware, PWM audio (GP28) |
| `firmware/perfectpaul2-sc01-selftest-i2s.uf2` | self test, I2S — needs no Apple II |
| `firmware/perfectpaul2-sc01-selftest-pwm.uf2` | self test, PWM |

Hold `BOOTSEL`, connect USB, copy the file to the RP2 volume. As with the
SP0256 images, pick the one matching the audio stage you built: an image for
the other backend is silent, while every counter on the USB console looks
healthy.

### Talking to the SC-01

The SP0256 firmware's protocol, with the SC-01's phonemes in place of the
allophones. It adds the one thing the SC-01 has and the AL2 lacks:
**inflection**, two bits of pitch, where 3 is the highest.
`SP = -16192` for slot 4, or `SP = -16256 + 16 * SL`.

| byte | meaning | BASIC |
|---|---|---|
| `$B0` 176 | **English text** mode for every line from now on (the default) | `POKE SP,176` |
| `$B1` 177 | **phoneme** mode for every line from now on | `POKE SP,177` |
| `$20`–`$7E` | text, buffered | `POKE SP,ASC(C$)` |
| `$0D` 13 | speak the buffered line | `POKE SP,13` |
| `$08`, `$7F` | backspace | |
| `$C0`–`$FF` | **one raw phoneme**, code = byte AND 63, at the current inflection | `POKE SP,192+P` |
| `$B4`–`$B7` 180–183 | **inflection** 0–3 from now on; sticky | `POKE SP,180+I` |
| `$B2` 178, *xx* | the next byte goes to the chip **as written**: bits 0–5 the phoneme, bits 6–7 the inflection, the word a Mockingboard's 6522 writes | `POKE SP,178: POKE SP,W` |
| `$03`, `$90` 144 | immediate stop, queue dropped | `POKE SP,144` |

```basic
10 SP = -16192
20 A$ = "HELLO THERE": GOSUB 100: REM ENGLISH, THE DEFAULT
30 POKE SP,177: REM PHONEMES
40 A$ = "H EH1 L O U1 PA1": GOSUB 100
50 POKE SP,183: REM INFLECTION 3, THE HIGHEST
60 A$ = "H EH1 L O U1 PA1": GOSUB 100
70 POKE SP,180: POKE SP,176: REM PITCH 0, ENGLISH AGAIN
80 END
100 FOR I = 1 TO LEN(A$): POKE SP,ASC(MID$(A$,I,1)): NEXT
110 POKE SP,13: RETURN
```

In phoneme mode a line is the data sheet's 64 names (`EH3 PA0 A1 … STOP`, any
case) or decimal codes 0–63, separated by spaces, commas or semicolons. Each
may end in `:n` for an inflection of its own. The names carry digits of their
own (`A1`, `I3`, `UH2`), which is why the inflection needs the colon. These all
say "hello":

    H EH1 L O U1 PA1
    27 2 24 38 55 62
    H:0 EH1:1 L:2 O:2 U1:3 PA1:3

`$B2` exists for programs written for the real chip: a Mockingboard speech
listing writes one byte per phoneme with the pitch in its top bits, and that
byte can go to the card unchanged.

As on the SP0256 firmware, **there is no status register** and depth stands in
for flow control: 4096 phonemes, about five minutes of speech, are buffered
ahead of the chip.

### The chip does not go quiet by itself

A real SC-01 holds its last phoneme until it is given another, which is why
Votrax's examples all end on `PA0` or `STOP`. The card does the same for 50 ms
and then writes STOP itself, so a program that forgets the pause does not
leave it buzzing. A queue that runs dry in the middle of a word is held the
same way, which is also what the chip does. English lines always end on a
pause, so they never need it.

### English on the SC-01

Text mode runs the line through the SP0256 firmware's
[NRL rules](#text-to-speech) and then maps the result to SC-01 phonemes. The
SC-01 has its vowels in up to four lengths (`EH`, `EH1`, `EH2`, `EH3`), and
the 1976 rules mark no stress, so the length is chosen from the word's vowel
count. The whole line is spoken at the current inflection.

The rules will mispronounce things, and the firmware's own greeting is the
first example: they read VOTRAX as "VAH-trax", so the greeting spells it
`VOWTRAX`. That is the fix available to any program, too.

### The SC-01 demo disk

[`disk/sc01.dsk`](disk/) is a bootable 140K ProDOS disk, volume `/SC01/`,
that starts in a menu. Listings are in [`basic/`](basic/) as `SC.*.bas`.

| program | |
|---|---|
| `SC.HELLO` | the smoke test: every input channel says "hello", and the last one rises in pitch |
| `SC.TALK` | type English, hear English; `0`–`3` on its own sets the pitch |
| `SC.TYPE` | type phonemes, hear phonemes. Keys go to the card as typed, so `:` and `,` survive (Applesoft's `INPUT` eats both) |
| `SC.SWEEP` | all 64 phonemes with the data sheet's example words and the lengths the card plays |
| `SC.TANDY` | the TRS-80 Voice Synthesizer's VOICDEMO, 1980, with the screen kept in step with the voice |
| `SC.PITCH` | inflection: one word at each pitch, then a statement against a question |
| `SC.ELIZA` | the SP0256 disk's ELIZA, which only ever sends English |
| `VHEAD` | [the vector head](#the-vector-head), speaking with the SC-01's voice |

### Testing the SC-01 firmware

The self test images speak a script in a loop with no Apple II: Tandy's own
VOICDEMO lines, four lines of English through the rules, one word at all four
inflections, and on the first pass only all 64 phonemes, named on the USB
console as they sound. Every five seconds they print a meter: load, the
slowest buffer, and the rate the audio output actually takes samples at.

On the card firmware, the USB console takes the same protocol as the slot.
**Ctrl-E** prints the counters (spoken, staged, dropped, rejected, holds,
mode, inflection) and core 1's load, and the first 24 bytes off the slot are
traced there.

`pico-apple2/sc01/host/` builds the firmware's own protocol code and the same
fixed-point core on a PC:

```bash
cd pico-apple2/sc01/host && make
./pp2_render -o hi.wav "HELLO THERE"          # English, the default mode
./pp2_render -P -v -q "H EH1 L O U1 PA1"      # phonemes, every chip write timed
./pp2_render -p 180,219,194,216,230,247       # raw POKEs, byte for byte
./sc01_text "HELLO THERE"                     # what the text mode makes of it
./run_tests.sh                                # the whole suite
```

`run_tests.sh` checks every word that reaches the chip, the card's own STOPs
included, the same "hello" by name, number and raw POKE, inflection, rejected
tokens, and that `core/sc01_fxtab.h` is exactly what its generator,
`host/sc01_mktab`, makes from MAME's formulas.

### Floating point would need 263% of a core

The SC-01 is the heaviest thing this card has run, and the RP2040 has no FPU.
MAME's float filters measured 263% of a core on the card, so the core was
ported to fixed point: signals in Q24, coefficients in Q29, 64-bit products,
MAME's cubic filters rewritten as biquads. Checked against the same code in
`double` before it ran on the card, it scores 109.0 dB on a line of Tandy's
demo and 107.8 dB over 3000 random phonemes, never more than 0.13 of a 16-bit
step apart. The same code in `float`, MAME's own arithmetic, manages 67.2 dB.

It makes 40 kHz samples at 1401 cycles each, with the sample path, its tables
and the SDK's 64-bit multiply in SRAM. A linear resampler takes that to
22.05 kHz, and linear is enough because the SC-01 band-limits itself: above
5.5 kHz its output is 42 dB down.

| measured on the cards | PWM, 96 MHz | I2S, 125 MHz |
|---|---|---|
| SC-01 core + resampler | 60.1–60.6% of core 1 | 46.3–46.5% |
| output (PWM dither / I2S hand-over) | ≥ 3.5% | ≈ 0% |
| slowest 128-sample buffer, of 5.8 ms | 3.67 ms | 2.80 ms |

### SC-01 limits

* **No status register**, as on the SP0256 firmware. Depth and pacing instead.
* **Four pitches.** The SC-01 can lilt but not sing — DECtalk is still the one
  that sings *Daisy*.
* **English is a first cut.** Vowel lengths come from a proxy rather than
  stress, and a line has one pitch: no sentence intonation yet.
* **Tested on one machine, with the I2S build.** The PWM images are the same
  source with the other audio backend; the PWM self test has been heard on a
  PWM card.

## The vector head

![The head speaking a typed sentence](images/vhead-talking.png)

A talking wireframe head, lip-synced to the card. Type a sentence; the card
says it and the mouth moves with it, in the SP0256's voice or the SC-01's.

It is a port of the CPC
[vector head](https://github.com/lambdamikel/animated-speaking-cpc-vector-head)
— same 1985 digitised model, same moving groups, same ten mouth shapes, same
three eyelid states. The model and the anchoring are unchanged; this is a new
emitter and a new renderer, not a new head.

**It lives here rather than in a repository of its own, because it will only
work with this card.** The CPC version also ran on an Amstrad SSA-1: a real
SP0256 can be asked what it is doing — `LRQ` says when it has taken the next
allophone, `SBY` when it has finished. Here the 74LVC245 faces one way and the
slot is write-only, so there is nothing to ask, and everything about the way
this one keeps time follows from that.

Sources, a much longer write-up and the tests are in
[`pico-apple2/vector-head/`](pico-apple2/vector-head/).

### Running it

[`disk/vhead.dsk`](disk/vhead.dsk) is the SP0256 demo disk with the head added
to its menu. It needs the **SP0256-AL2 firmware**, not the DECtalk one, and the
card in **slot 4**. With the **SC-01 firmware**, the head is on its own demo
disk, [`disk/sc01.dsk`](disk/sc01.dsk), under the same name; see
[the SC-01 head](pico-apple2/vector-head/README.md#the-sc-01-head).

```
RUN VHEAD
```

The head is drawn once, says a line of its own, and then prompts. Return on an
empty line quits; any key during a sentence stops it and silences the card.

```
SAY WHAT? (RETURN ALONE TO STOP)
>THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG
```

![Four seconds of a sentence](images/vhead-talking.gif)

Ten mouth shapes, one per class of allophone:

![The ten mouth shapes](images/vhead-visemes.png)

and three eyelid states, so it blinks — while it speaks *and* while it waits:

![The three eyelid states](images/vhead-eyes.png)

### The rules run on the 6502 as well

For the head to lip-sync text you type, it has to know the allophones, and it
cannot ask the card. So the NRL letter-to-sound rules run on the Apple II too:
320 rules, the context-class language, the exception table, digit expansion and
all of stage 2's positional variants.

Two implementations of the same rules would drift, so they are not really two.
[`tools/mknrl_a2.py`](pico-apple2/vector-head/tools/mknrl_a2.py) generates the
6502 tables **from the firmware's own
[`nrl.c`](pico-apple2/sp0256/nrl.c)** — rules, exceptions, digit words,
phoneme numbering, AL2 codes. A rule fixed in the firmware is fixed here by
rebuilding; only the matcher is written twice. And the matcher is a literal
transcription *including where `nrl.c` departs from the 1976 report*, because
the card speaks what `nrl.c` decides and the mouth has to agree with the card.

`test/nrltest.py` runs both over **4000 dictionary words** and requires
identical allophone streams.

It costs 3508 bytes of tables and about 15 ms a word, so a ten-word sentence
pauses roughly 150 ms between Return and the first sound.

### Keeping the mouth with the voice

Three things, none of them obvious:

**The durations are measured, not read off the data sheet.** The sheet is
nominal for a real chip; the emulation plays the AL2 ROM's own frame repeat
counts, and those are shorter — OY is 291 ms against the sheet's 420. One
sentence came to 3.86 s of audio where the sheet made it 5.18 s, so the mouth
was 34% slow before a pixel was drawn. `pp2_render -q` gives the truth.

**The whole sentence goes across in one burst.** The firmware's stage holds
4096 allophones, so the chip speaks to its own clock and the animation cannot
stretch it. Before that, the drawing time was being spent *before* each
allophone was sent and never taken off the delay that followed, so the card ran
dry between allophones and the speech came out stretched and lagging.

**Nothing is drawn at run time.** The mouth used to be plotted with Bresenham,
which is **279 ms a change** — 12.6 s of drawing against 3.9 s of speech. The
thirteen shapes are rasterised on the PC instead and kept as HGR bytes, so a
change is a block copy: 8.70 ms for the mouth, 3.98 ms for the eyes, into the
page that is not being displayed.

Measured on a simulated 6502 with the real delay loops running: **worst
per-shape error +5.9 ms** over a 4.2 s sentence, and +3.0 ms for the SC-01
head. An earlier +4.5 ms had been measured on a sentence with the wrong vowels:
the test skipped the rules' initialisation. The head's README has the story.

## Assembly and first power-up

The final board passed all of these. Run them on any new build.

**Before power:**

1. Check `U1` and `U2` orientation. SOIC parts often have no notch: with the
   marking reading normally, pin 1 is lower left.
2. Check `D1`: the band faces away from the slot connector.
3. Check `C3`'s and `C7`'s polarity against the silkscreen.
4. Fit exactly one `J7` shunt pair, vertically, and at most one `SW2` position.

**A genuine LVC part matters.** With a multimeter on diode test, black probe on
`VCC` and red on any input, a real 74LVC part reads **open** — LVC omits the
upper clamp diode, which is exactly the 5 V tolerance this design relies on. A
reading near 0.6 V means an HC, HCT or LV part, which would inject Apple +5 V
into the 3.3 V rail.

**With power:**

1. With the Apple II on and the card installed, `U1` and `U2` VCC sit at about
   3.3 V, not 5 V.
2. The 5 V card rail reaches Pico **VSYS, not VBUS**, about one Schottky drop
   below the Apple +5 V.
3. `U2`'s A-side pins swing to about 5 V and its B-side pins to about 3.3 V.
   Equal swings mean the buffer is not translating.
4. GP8 is normally high and pulses low only during a write to the card's
   `$C0nX` window.
5. With the Apple II off and the Pico on USB, GP8 still reads high. If it sits
   low, `R1` or `R2` is missing.
6. GP0–GP7 match the written byte while GP8 is low.

## Validation status

**The final revision 2 card works in a real Apple II**, assembled from the
published Gerbers and the bill of materials above. A `POKE` to the card's
device window produces intelligible speech, the card announces itself at
power-up, and the demo programs run.

What bring-up established about the design, and what the final board confirms:

- **The 74LVC interface.** 5 V Apple TTL into `74LVC245` and `74LVC32` powered
  from the Pico's `3V3_OUT`, with no series resistors anywhere, translating
  correctly in a live machine.
- **The PIO capture protocol** in `apple2_slot_rx.pio`. This was the one thing
  that could not be settled analytically: at the end of a write cycle the 6502's
  data-hold time (spec minimum 10 ns) races the decoder's `/DEVSEL` de-assert
  delay, so the last sample inside the low pulse could in principle catch a
  released bus. It does not. Slot bus capacitance holds the byte well past the
  datasheet minimum — the same reason a conventional '374-latched card works.
- **Slot wiring**, including the data pins running backwards.
- **The core-0 receive / core-1 synthesis split** under real bus traffic, and
  the `\r` to `\x0b` line protocol. PWM and I2S each run their DMA IRQ on core 1
  beside the synthesis callback, leaving core 0's slot poll uninterrupted.
- **`/WRSEL = /DEVSEL OR R/W`** correctly ignoring read cycles to the same
  window.
- **The bus at both system clocks**, 96 MHz and 125 MHz. `apple2_slot_rx.pio` is
  fully asynchronous — no delay cycles and no clock divider — so a faster clock
  only samples more often inside the `/WRSEL` window.
- **Both speech self tests** (`dectalk_selftest.uf2` from each preset) speak
  their phrase loop at the correct pitch with no Apple II attached, covering
  DECtalk synthesis, the embedded dictionary and each audio path on its own.

### Software exercised on the card

Two Applesoft programs run correctly from ProDOS on the real machine, and
between them they cover the three ways the card gets used:

- **`DAISY`** sings Daisy Bell. This exercises DECtalk's phoneme/singing mode:
  `[:phone arpa speak on]` plus explicit `<duration,pitch>` on every phoneme,
  in five utterances totalling about 23 seconds. It confirms that inline
  bracketed commands survive the slot transport intact, which plain text does
  not prove — a single corrupted byte inside `[...]` would derail the parser.
- **`ELIZA`** is interactive. This is the stronger test: sustained back-and-forth
  across a whole session rather than one scripted burst, with variable-length
  replies, and an Applesoft `GET`-based input loop running alongside the `POKE`
  stream. It exercises the firmware's line queue and the core-0/core-1 handoff
  under realistic traffic.

On the SP0256 firmware, the `SP.*` programs on
[`disk/sp0256.dsk`](disk/sp0256.dsk) cover the same ground — including
`SP.ELIZA`, interactive, through a chip discontinued decades ago. On the SC-01
firmware, the `SC.*` programs on [`disk/sc01.dsk`](disk/sc01.dsk) run on the
I2S card.

- **The vector head** is the hardest thing the card has been asked to do, and
  it works. It is 6502 machine code rather than Applesoft, so it writes to the
  slot roughly two hundred times faster than a `POKE` loop; it hands over a
  whole sentence in one burst rather than a line at a time; and it depends on
  the firmware's 4096-allophone stage absorbing that burst and then speaking it
  back at exactly the rate the animation assumes. A dropped or late allophone
  would show as the mouth drifting out of step, which is far easier to see than
  to hear. It does not drift. See [The vector head](#the-vector-head).
  The SC-01 build of the head runs on the card as well, in step with the
  Votrax voice.

Together with the earlier self test, the card is now exercised on plain text,
phoneme/singing mode, interactive use, allophones, and a timed burst from
machine code.

### Not measured

The card works; these have not been instrumented:

- Logic-analyzer timing of `/DEVSEL`, `R/W`, `/WRSEL` and D0–D7. The margin at
  the end of the write window is inferred, not measured.
- Signal integrity on the board, long-run stability, thermal behaviour, and slot
  current with a particular amplifier and speaker.
- Audio quality, beyond listening.
- Other machines. The five signals used are common to the II, II+ and IIe, so
  the design should be model-independent, but it has been tested in one
  machine.

There is no hardware flow control. PIO captures each selected write into an
eight-word FIFO, which is ample for `POKE` traffic; a tightly optimised 6502
loop writing a continuous stream can overrun it. The vector head is exactly
that loop, and paces itself at about 200 µs a byte for this reason — which
gives the receiver 1.6 ms of slack and still puts a whole sentence across in
under 40 ms. That pacing has not been narrowed down experimentally: nobody has
established how fast it could actually go, only that this is comfortable.

### How this was verified

The development record behind the claims above:

- Audited the GPIO and PIO setup against the 74LVC interface: pins are inputs,
  pulls disabled on GP0-GP7, pull-up retained on GP8, `wait 0 pin 8` resolves
  to GP8 via the IN base and `jmp pin` to absolute GP8. No functional change
  was required.
- Confirmed `LIB_PICO_STDIO_UART` is absent from the compiled definitions, so
  the GP0/GP1 contention guard reflects the build as configured, and verified
  the guard fires when UART stdio is forced on.
- Cross-built both CMake presets for RP2040 with the Arm GNU toolchain.
- Compared the adapter target with the supplied DECtalkMini Pico SDK target and
  retained its core-1 synthesis/audio arrangement.
- Reviewed the PIO program instruction by instruction. It uses one state
  machine and a joined eight-word RX FIFO.
- Confirmed against the native build that DECtalk's dictionary lookup, its
  inline `[:xx]` commands, and arpabet phoneme symbols are all case-insensitive,
  so Applesoft's uppercase-only text needs no special handling.
- Measured the singing pitch scale against the native build: DECtalk note *n*
  maps to MIDI note *n*+35, so n=10 is A2 at 110 Hz.
- Established that DECtalkMini **rejects the numeric voice form `[:n0]`** and
  speaks a ~1.5 second error while otherwise working normally. The command
  table in `include/c_us_cde.h` lists voices by name only (`np`, `nb`, `nh`,
  ...). Use `[:np]` for Perfect Paul. Abbreviated forms such as
  `[:phone arpa speak on]` and `[:rate 200]` are accepted.
- Verified every `DATA` string in both BASIC programs by reading it back out of
  the ProDOS image and rendering from the read-back copy, not from the local
  source.
- Validated the Eliza engine as a Python transliteration — keyword priority,
  pronoun reflection, response rotation — before emitting the Applesoft.

## Possible future changes

None of these is needed; the board works as published.

- **A true gain selector** — a six-pin header with one shunt, or a rotary
  switch — would make an invalid setting unreachable rather than harmless.
- **A non-polarised `C3`** would remove its orientation constraint. Anything
  from 1 µF upward keeps the high-pass corner into `RV1` below DECtalk's
  roughly 80 Hz floor.
- **Slot `/RES` to `RUN`** through one of `U1`'s spare gates, if the ready
  message should repeat on Ctrl-Reset. Keep any reset button on the gate's
  input side, or it shorts the gate output.

## Historical record

The card went through two builds before the final board. Every photograph of
them is kept here; none of these is a supported design.

### Hand-wired prototype

The first working card, on an Apple II prototyping board. The first PWM speech
came from this board.

![Hand-wired prototype in an Apple II slot](images/card-in-slot.jpg)

![Hand-wired prototype, component side](images/card-component-side.jpg)

![Hand-wired prototype, solder side](images/card-solder-side.jpg)

<img src="images/card-running.jpg" width="300" alt="Hand-wired prototype running in an Apple II">

How it differs from revision 2:

- **Point-to-point wiring** on perfboard, with the slot fingers wired by hand,
  and the two SOIC logic chips on SOIC-to-DIP breakout adapters.
- **PWM only**, through a PAM8403 module. No I2S amplifier.
- **No output filter**: two 100 kΩ resistors in series as a divider, no
  capacitors.
- **No supply diode, no reset button and no reservoir capacitor.**
- Speaker on flying leads, with no selector.

### Revision 1 PCB

The first fabricated board, and the one both audio paths were brought up on.

<img src="images/card-pcb.jpg" width="700" alt="Revision 1 PCB">

How it differs from revision 2:

- **No `D1`.** Apple +5 V reached the Pico's `VSYS` undiode, so USB power could
  back-feed the Apple's rail.
- **No speaker selector.** Both amplifiers were fitted with the speaker on
  flying leads, moved by hand between them.
- **A 5-position gain DIP with two directly tied legs**, one pair of which
  shorted 5 V to ground. The silkscreen said *SET ONLY ONE*; revision 2's
  4-position `SW2` with `R7` makes any combination safe.
- **No reset button**; reflashing meant unplugging USB.
- **No capacitor on the 5 V rail** at the amplifier headers.
- **`C3` reverse biased** by about 1.65 V.
- Schematic values that did not match the fitted parts: `RV1` said 50 kΩ, the
  logic was valued as 74LS parts, and several passives had no value at all.

## Licensing

**`pico-apple2/sp0256/` is GPL-3 and self-contained**, with its own `LICENSE`
and `vendor/README-VENDOR.md`. It builds a separate executable containing no
DECtalk at all, which is what makes the UF2s in `firmware/` distributable —
GPL-3 obliges the distributor to provide complete corresponding source for the
whole work, and that source is here. A binary linking both cores could not be
shipped by anyone, which is why the two firmwares are two independent CMake
projects that never share object code. See [`LICENSE-NOTE.md`](LICENSE-NOTE.md).


**`pico-apple2/sc01/` is GPL-3 around a BSD-3 core.** Its `core/` is a port of
MAME's Votrax SC-01 simulation, copyright Olivier Galibert, under BSD-3 (text
in `core/LICENSE`, MAME's original in `vendor/mame-votrax/`); the firmware
around it uses `pico-apple2/sp0256/nrl.c` and so is GPL-3 as a whole. It
contains no DECtalk. `rom/sc01a.bin` is a dump of Votrax's 512-byte mask ROM,
covered by no licence here, and ships so that the firmware can be rebuilt.

**`pico-apple2/vector-head/` is GPL-3 as well**, because it is generated from
`pico-apple2/sp0256/` — its letter-to-sound tables come out of that project's
`nrl.c` — and because the head is a port of the GPL-3 CPC
[vector head](https://github.com/lambdamikel/animated-speaking-cpc-vector-head).
The 1985 BASIC it is digitised from and the digitisation are Michael Wessel's
own work. The 1976 NRL rules are a US Government work. **No third-party binary
is involved**: the CPC version calls Amstrad's 1985 SSA-1 driver for its rules
and so cannot ship them, but nothing here needs a byte of it.

**The rest of the files in this repository are MIT licensed** — see
[LICENSE](LICENSE). That covers the firmware adapter, the PIO program, the
build files, the PCB Gerbers, the documentation, the BASIC programs, and the
photographs.

**It does not cover DECtalk.** The DECtalkMini core carries affirmative
proprietary notices from Force, Fonix Corporation, and Digital Equipment
Corporation, with no repository-wide license grant. That is why this repository
contains no DECtalk source and **no compiled `.uf2`** — any firmware binary
embeds the core and its 390 KB dictionary. Build your own from your own
DECtalkMini checkout, and read [LICENSE-NOTE.md](LICENSE-NOTE.md) before
redistributing anything you build.

**Nor does it cover Apple's system files.** The demo disks in
[`disk/`](disk/) are ProDOS disks, so they carry Apple's
`PRODOS.SYS` and `BASIC.SYSTEM`, which are there only to make them bootable.
The listings in [`basic/`](basic/) and the sources in
[`pico-apple2/vector-head/src/`](pico-apple2/vector-head/src/) are the source
of record.
