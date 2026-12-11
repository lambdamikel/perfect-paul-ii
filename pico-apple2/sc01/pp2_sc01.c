/* Perfect Paul ][ -- Votrax SC-01 firmware: the Apple II byte protocol.
   SPDX-License-Identifier: GPL-3.0-or-later

   See pp2_sc01.h for the protocol. No Pico SDK here, on purpose. The stage
   and the stop handshake are the SP0256 firmware's (pp2_sp0256.c), which
   ran first and is where they were proven. */

#include "pp2_sc01.h"
#include "sc01.h"
#include "text_sc01.h"

#include <string.h>

#define STAGE_MASK (PP2_SC_STAGE_LEN - 1u)
_Static_assert((PP2_SC_STAGE_LEN & STAGE_MASK) == 0u,
               "PP2_SC_STAGE_LEN must be a power of two");

/* Single producer, single consumer: the Apple II core only advances
   `head`, the audio core only advances `tail`. The fences make the data
   store visible before the index store on the other core. */
#if defined(__GNUC__)
#define RELEASE_FENCE() __atomic_thread_fence(__ATOMIC_RELEASE)
#define ACQUIRE_FENCE() __atomic_thread_fence(__ATOMIC_ACQUIRE)
#else
#define RELEASE_FENCE() do { } while (0)
#define ACQUIRE_FENCE() do { } while (0)
#endif

/* The sample path runs from SRAM on the card, as the core's own does. */
#ifdef SC01_IN_RAM
#define PP2_HOT __attribute__((section(".time_critical.pp2_sc")))
#else
#define PP2_HOT
#endif

extern const uint8_t sc01_rom[512];   /* rom/sc01a.bin, through bin2c.cmake */

static uint8_t           stage[PP2_SC_STAGE_LEN];
static volatile uint32_t stage_head;   /* producer only */
static volatile uint32_t stage_tail;   /* consumer only */
static volatile uint32_t stop_req;     /* producer increments */
static volatile uint32_t stop_ack;     /* consumer copies */

#ifndef PP2_SC_DEFAULT_MODE
#define PP2_SC_DEFAULT_MODE PP2_SC_TEXT
#endif

/* Producer side: only the Apple II / USB core touches these. */
static pp2_sc_mode_t line_mode = PP2_SC_DEFAULT_MODE;
static uint8_t       inflection;

void          pp2_sc_set_mode(pp2_sc_mode_t mode) { line_mode = mode; }
pp2_sc_mode_t pp2_sc_get_mode(void)               { return line_mode; }
void          pp2_sc_set_inflection(uint8_t i)    { inflection = i & 3u; }
uint8_t       pp2_sc_get_inflection(void)         { return inflection; }

/* Consumer side: only the audio core touches these. */
static sc01_t   chip;
static uint8_t  last_code;   /* the phoneme the chip is on */
static uint32_t starved;     /* samples it has asked for one and had none */

#define HOLD_SAMPLES (PP2_SC_SAMPLE_RATE / 1000u * PP2_SC_HOLD_MS)

#ifdef PP2_SC_TRACE
void (*pp2_sc_trace)(uint8_t word, uint32_t sample);
static uint32_t trace_sample;
#define TRACE(w) do { if (pp2_sc_trace) pp2_sc_trace((uint8_t)(w), trace_sample); } while (0)
#else
#define TRACE(w) do { } while (0)
#endif

/* Every write to the chip goes through here, so a trace sees them all. */
static void chip_write(uint8_t word)
{
    TRACE(word);
    sc01_inflection(&chip, (uint8_t)(word >> 6));
    sc01_write(&chip, (uint8_t)(word & 0x3fu));
    last_code = (uint8_t)(word & 0x3fu);
}

static volatile uint32_t n_dropped;
static volatile uint32_t n_rejected;
static volatile uint32_t n_spoken;
static volatile uint32_t n_holds;

enum { CODE_PA0 = 0x03, CODE_PA1 = 0x3e, CODE_STOP = 0x3f };

static int is_silent(uint8_t code)
{
    return code == CODE_PA0 || code == CODE_PA1 || code == CODE_STOP;
}

void pp2_sc_init(void)
{
    stage_head = stage_tail = 0u;
    stop_req = stop_ack = 0u;
    n_dropped = n_rejected = n_spoken = n_holds = 0u;
    /* The core's reset leaves the chip on STOP with A/R up, as MAME's
       does: silent and asking. Writing STOP here as well only delayed the
       first phoneme by STOP's own 48 ms. */
    sc01_init(&chip, sc01_rom, PP2_SC_MAINCLOCK);
    last_code = CODE_STOP;
    starved = 0u;
#ifdef PP2_SC_TRACE
    trace_sample = 0u;
#endif
}

int pp2_sc_push(uint8_t word)
{
    if ((uint32_t)(stage_head - stage_tail) >= PP2_SC_STAGE_LEN) {
        ++n_dropped;
        return 0;
    }
    stage[stage_head & STAGE_MASK] = word;
    RELEASE_FENCE();
    ++stage_head;
    ++n_spoken;
    return 1;
}

static void request_stop(void)
{
    RELEASE_FENCE();
    ++stop_req;
}

int pp2_sc_stop_pending(void)
{
    return stop_req != stop_ack;
}

void pp2_sc_service(void)
{
    ACQUIRE_FENCE();
    const uint32_t req = stop_req;
    if (req != stop_ack) {
        /* STOP is what a program would write to a real chip to silence it:
           it takes over at once and the chip's own interpolation fades it,
           so a stop does not click. */
        stage_tail = stage_head;
        chip_write((uint8_t)(CODE_STOP | (chip.inflection << 6)));
        starved = 0u;
        stop_ack = req;
    }
}

/* A/R is up: the chip wants its next phoneme. */
PP2_HOT static void feed_chip(void)
{
    const uint32_t tail = stage_tail;
    if (tail != stage_head) {
        ACQUIRE_FENCE();
        const uint8_t w = stage[tail & STAGE_MASK];
        stage_tail = tail + 1u;
        chip_write(w);
        starved = 0u;
    } else if (!is_silent(last_code) && starved++ >= HOLD_SAMPLES) {
        /* At the inflection the chip is already on, as the stop above:
           the pitch would otherwise jump while the sound fades. */
        chip_write((uint8_t)(CODE_STOP | (chip.inflection << 6)));
        ++n_holds;
    }
}

PP2_HOT int16_t pp2_sc_sample(void)
{
    /* sc01_request(), read in place: the function is in flash, and calling
       it through a veneer 40000 times a second is a cost for nothing. */
    if (chip.ar_state) {
        feed_chip();
    }
    /* Q24 to 16 bits. The core peaks at 0.986 over an hour of random
       phonemes at every inflection, so unity gain fits; the clamp is for
       the case nobody has found. */
#ifdef PP2_SC_TRACE
    ++trace_sample;
#endif
    int32_t v = sc01_sample_q24(&chip) >> 9;
    if (v > 32767) v = 32767;
    if (v < -32768) v = -32768;
    return (int16_t)v;
}

int pp2_sc_idle(void)
{
    return stage_tail == stage_head && sc01_request(&chip) && is_silent(last_code);
}

uint32_t pp2_sc_staged(void)   { return (uint32_t)(stage_head - stage_tail); }
uint32_t pp2_sc_dropped(void)  { return n_dropped;  }
uint32_t pp2_sc_rejected(void) { return n_rejected; }
uint32_t pp2_sc_spoken(void)   { return n_spoken;   }
uint32_t pp2_sc_holds(void)    { return n_holds;    }

const char *pp2_sc_name(uint8_t code) { return sc01_phone_names[code & 0x3fu]; }

/* ---------------------------------------------------------------- parsing */

static int is_separator(char c)
{
    return c == ' ' || c == '\t' || c == ',' || c == ';';
}

static char upper(char c) { return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }

/* A token is a name or a decimal code, then optionally ":n". Returns the
   chip word, or -1. `infl` is the inflection to use without a suffix. */
static int token_to_word(const char *tok, size_t n, uint8_t infl)
{
    const char *colon = memchr(tok, ':', n);
    if (colon != NULL) {
        const size_t rest = n - (size_t)(colon - tok) - 1u;
        if (rest != 1u || colon[1] < '0' || colon[1] > '3') return -1;
        infl = (uint8_t)(colon[1] - '0');
        n = (size_t)(colon - tok);
    }
    if (n == 0u) return -1;

    int code = -1;
    if (tok[0] >= '0' && tok[0] <= '9') {
        if (n > 2u) return -1;   /* 0..63 is at most two digits */
        unsigned v = 0u;
        for (size_t i = 0u; i < n; ++i) {
            if (tok[i] < '0' || tok[i] > '9') return -1;
            v = v * 10u + (unsigned)(tok[i] - '0');
        }
        if (v > 63u) return -1;
        code = (int)v;
    } else {
        for (int c = 0; c < 64 && code < 0; ++c) {
            const char *name = sc01_phone_names[c];
            size_t i = 0u;
            while (i < n && name[i] != '\0' && upper(tok[i]) == name[i]) ++i;
            if (i == n && name[i] == '\0') code = c;
        }
        if (code < 0) return -1;
    }
    return code | (infl << 6);
}

int pp2_sc_say(const char *text)
{
    if (text == NULL) return 0;

    int queued = 0;
    const char *p = text;
    while (*p != '\0') {
        while (*p != '\0' && is_separator(*p)) ++p;
        const char *start = p;
        while (*p != '\0' && !is_separator(*p)) ++p;
        const size_t n = (size_t)(p - start);
        if (n == 0u) continue;

        const int w = token_to_word(start, n, inflection);
        if (w < 0) {
            ++n_rejected;
            continue;
        }
        if (pp2_sc_push((uint8_t)w)) ++queued;
    }
    return queued;
}

int pp2_sc_say_english(const char *text)
{
    if (text == NULL) return 0;

    /* Static for the same reason as nrl.c's buffers: producer side only,
       and the stack is not the place for it. 512 phonemes is far more than
       a PP2_SC_LINE_MAX line of English asks for. */
    static uint8_t codes[512];
    const size_t n = text_to_sc01(text, codes, sizeof codes);

    int queued = 0;
    for (size_t i = 0u; i < n; ++i) {
        if (pp2_sc_push((uint8_t)((codes[i] & 0x3fu) | (inflection << 6)))) ++queued;
    }
    return queued;
}

static void speak_line(const char *line)
{
    if (line_mode == PP2_SC_TEXT) {
        (void)pp2_sc_say_english(line);
    } else {
        (void)pp2_sc_say(line);
    }
}

/* ------------------------------------------------------------- transport */

/* A full line buffer is flushed at the last separator, so no token is cut
   in half. In text mode that splits a long line between words, which the
   rules cope with; a single token longer than the buffer is dropped. */
static void flush_partial(pp2_sc_input_t *in)
{
    size_t cut = in->len;
    while (cut > 0u && !is_separator(in->line[cut - 1u])) --cut;
    if (cut == 0u) {
        in->len = 0u;
        ++n_rejected;
        return;
    }

    const char saved = in->line[cut];
    in->line[cut] = '\0';
    speak_line(in->line);
    in->line[cut] = saved;

    const size_t rest = in->len - cut;
    memmove(in->line, in->line + cut, rest);
    in->len = (uint8_t)rest;
}

void pp2_sc_feed(pp2_sc_input_t *in, uint8_t raw)
{
    /* $B2's byte comes first: it may be anything, a stop byte included,
       because every one of the 256 values is a chip word. */
    if (in->raw_next) {
        in->raw_next = 0u;
        (void)pp2_sc_push(raw);
        return;
    }

    /* Same stop bytes as the DECtalk and SP0256 firmwares, so POKE SP,144
       still shuts the card up whichever UF2 is flashed. */
    if (raw == 0x90u || raw == 0x03u) {
        in->len = 0u;
        request_stop();
        return;
    }

    if (raw >= 0xC0u) {
        (void)pp2_sc_push((uint8_t)((raw & 0x3fu) | (inflection << 6)));
        return;
    }
    if (raw == 0xB0u) { line_mode = PP2_SC_TEXT;    return; }
    if (raw == 0xB1u) { line_mode = PP2_SC_PHONEME; return; }
    if (raw == 0xB2u) { in->raw_next = 1u;          return; }
    if (raw >= 0xB4u && raw <= 0xB7u) { inflection = (uint8_t)(raw - 0xB4u); return; }

    if (raw >= 0x80u) {
        return;   /* reserved */
    }

    switch (raw) {
        case '\r':
        case '\n':
        case '\v':
            if (in->len > 0u) {
                in->line[in->len] = '\0';
                speak_line(in->line);
                in->len = 0u;
            }
            return;

        case '\b':
        case 0x7fu:
            if (in->len > 0u) --in->len;
            return;

        case '\t':
            raw = (uint8_t)' ';
            break;

        default:
            if (raw < 0x20u) return;
            break;
    }

    if (in->len >= PP2_SC_LINE_MAX - 1u) flush_partial(in);
    in->line[in->len++] = (char)raw;
}
