/* Perfect Paul ][ -- Votrax SC-01 firmware: the Apple II byte protocol.
   SPDX-License-Identifier: GPL-3.0-or-later

   Free of any Pico SDK dependency, like the SP0256 firmware's pp2_sp0256.h,
   so the host renderer in host/ parses the identical byte stream the card
   will see.

   THE PROTOCOL
   ============
   One write register: the Apple II POKEs bytes at $C0n0 and they arrive
   here one at a time. It is the SP0256 firmware's protocol with the SC-01's
   phonemes in place of the AL2's allophones, plus the one thing the SC-01
   has that the AL2 does not: inflection, two bits of pitch.

     byte        meaning
     ----------  ----------------------------------------------------------
     $C0..$FF    RAW PHONEME. Code = byte & $3F, at the current inflection,
                 queued at once, no terminator. POKE SP,192+P -- the same
                 POKE as the SP0256 firmware's raw allophone.
     $B2 xx      RAW CHIP WORD: the next byte, whatever it is, goes to the
                 chip as written -- bits 0-5 the phoneme, bits 6-7 the
                 inflection, the layout a Mockingboard's 6522 drives. For
                 phoneme tables written for real SC-01 hardware.
     $B4..$B7    INFLECTION 0..3 from now on (POKE SP,180+I). Sticky; it
                 applies to raw phonemes, to phoneme lines and to text.
     $20..$7E    text, buffered into a line
     $0D $0A $0B CR / LF / VT: speak the buffered line
     $08 $7F     backspace
     $B0         TEXT mode for every line from now on      (POKE SP,176)
     $B1         PHONEME mode for every line from now on   (POKE SP,177)
     $03 $90     immediate stop: STOP to the chip, drop everything queued
     anything    ignored
     else

   TEXT mode, the default: the line is English, through the NRL rules
   (../sp0256/nrl.c) and text_sc01.c's mapping to SC-01 phonemes.

   PHONEME mode: the line is whitespace- or comma-separated tokens, each one
   of the data sheet's 64 names (EH3 PA0 A1 ... STOP, any case) or a decimal
   0..63, optionally followed by ":n" for that phoneme's inflection 0..3.
   The names carry digits of their own (A1, I3, UH2), which is why the
   inflection needs the colon. So these say "hello":

       H EH1 L O U1 PA1
       27 2 24 38 55 62
       H:1 EH1:2 L:2 O:1 U1:0 PA1

   THE CHIP DOES NOT GO QUIET BY ITSELF
   ------------------------------------
   A real SC-01 holds its last phoneme until it is given another: that is
   why Votrax's own examples end on PA0 or STOP. The card does the same, for
   PP2_SC_HOLD_MS, and then writes STOP itself, so a program that forgets
   the pause does not leave the card buzzing. A queue that runs dry in the
   middle of a word is held the same way, which is also what the chip does.

   NO STATUS, SO NO HANDSHAKE
   --------------------------
   The slot is write-only, so the chip's A/R line cannot be polled. Depth
   stands in for flow control, as in the SP0256 firmware: PP2_SC_STAGE_LEN
   phonemes are buffered ahead of the chip, about five minutes of speech. */
#ifndef PP2_SC01_H
#define PP2_SC01_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Phonemes buffered ahead of the chip, one chip word each. Power of two. */
#define PP2_SC_STAGE_LEN  4096u
#define PP2_SC_LINE_MAX   128u

/* How long a phoneme is held when nothing follows it, before the card
   writes STOP. */
#define PP2_SC_HOLD_MS    50u

/* The chip's own rate: 720 kHz main clock / 18. pp2_sc_sample() returns one
   sample at this rate. */
#define PP2_SC_MAINCLOCK   720000u
#define PP2_SC_SAMPLE_RATE (PP2_SC_MAINCLOCK / 18u)

/* Per-input parser state. One for the slot and one for USB CDC, so a
   half-typed bench line cannot splice itself into the Apple II's. */
typedef struct {
    char    line[PP2_SC_LINE_MAX];
    uint8_t len;
    uint8_t raw_next;   /* $B2 seen: the next byte is a chip word */
} pp2_sc_input_t;

typedef enum { PP2_SC_TEXT = 0, PP2_SC_PHONEME = 1 } pp2_sc_mode_t;

void          pp2_sc_set_mode(pp2_sc_mode_t mode);
pp2_sc_mode_t pp2_sc_get_mode(void);
void          pp2_sc_set_inflection(uint8_t infl);   /* 0..3 */
uint8_t       pp2_sc_get_inflection(void);

/* Producer side -- the Apple II / USB core. */
void pp2_sc_init(void);
void pp2_sc_feed(pp2_sc_input_t *in, uint8_t raw);
int  pp2_sc_stop_pending(void);   /* 1 until the consumer has flushed */

/* Consumer side -- whoever fills audio buffers. pp2_sc_service() applies a
   pending stop; call it once per audio buffer. pp2_sc_sample() feeds the
   chip from the stage whenever it asks for a phoneme and returns one sample
   at PP2_SC_SAMPLE_RATE, scaled to 16 bits. */
void    pp2_sc_service(void);
int16_t pp2_sc_sample(void);

/* True when nothing is queued and the chip has gone quiet: the stage is
   empty, the chip wants a phoneme, and the last one was a pause or STOP. */
int pp2_sc_idle(void);

/* Diagnostics, printed over USB CDC rather than acted on. */
uint32_t pp2_sc_staged(void);     /* chip words waiting in the stage   */
uint32_t pp2_sc_dropped(void);    /* lost to a full stage               */
uint32_t pp2_sc_rejected(void);   /* tokens that were not a phoneme     */
uint32_t pp2_sc_spoken(void);     /* chip words accepted since reset    */
uint32_t pp2_sc_holds(void);      /* times the card wrote STOP itself   */

/* Queue one chip word (phoneme | inflection << 6) directly. */
int pp2_sc_push(uint8_t word);

/* Queue a line of phoneme names or numbers, without the transport. */
int pp2_sc_say(const char *text);

/* Queue a line of English. */
int pp2_sc_say_english(const char *text);

/* Host tests only: called with every word written to the chip, the card's
   own STOPs included, and the 40 kHz sample number it was written at. */
#ifdef PP2_SC_TRACE
extern void (*pp2_sc_trace)(uint8_t word, uint32_t sample);
#endif

/* The data sheet's name for a phoneme code, for the console. */
const char *pp2_sc_name(uint8_t code);

#ifdef __cplusplus
}
#endif
#endif
