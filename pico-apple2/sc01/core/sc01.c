/*  sc01.c -- Votrax SC-01 / SC-01-A simulation in plain C.
 *
 *  Port of MAME's src/devices/sound/votrax.cpp at commit b6b3f41
 *  (vendor/mame-votrax/). License: BSD-3-Clause.
 *  Copyright-holders: Olivier Galibert (the simulation); the port keeps the
 *  licence. The comments that explain the chip are MAME's, shortened; the
 *  long derivation of the filter formulas is in the vendored original.
 *
 *  Port changes: the MAME timer becomes a countdown in main-clock ticks,
 *  advanced 18 ticks per sample and checked before each sample -- which is
 *  where MAME's stream update would split; the sample path is sc01_real,
 *  or integers with -DSC01_FIXED (the last part of this file).
 */
#include "sc01.h"

#include <math.h>
#include <string.h>

enum { T_COMMIT_PHONE, T_END_OF_PHONE };

/* The datasheet's names. MAME's table has A1 and A2 the other way round;
   the datasheet's rule is that a higher number is shorter (EH3 < EH2 < EH1),
   and the ROM gives code 05 71 ms and code 06 103 ms -- so 05 is A2. */
const char *const sc01_phone_names[64] = {
    "EH3",  "EH2",  "EH1",  "PA0",  "DT",   "A2",   "A1",   "ZH",
    "AH2",  "I3",   "I2",   "I1",   "M",    "N",    "B",    "V",
    "CH",   "SH",   "Z",    "AW1",  "NG",   "AH1",  "OO1",  "OO",
    "L",    "K",    "J",    "H",    "G",    "F",    "D",    "S",
    "A",    "AY",   "Y1",   "UH3",  "AH",   "P",    "O",    "I",
    "U",    "Y",    "T",    "R",    "E",    "W",    "AE",   "AE1",
    "AW2",  "UH2",  "UH1",  "UH",   "O2",   "O1",   "IU",   "U1",
    "THV",  "TH",   "ER",   "EH",   "E1",   "AW",   "PA1",  "STOP"
};

/* Run the sample path from SRAM rather than XIP flash (a Pico build sets
   SC01_IN_RAM; the SDK's linker script puts .time_critical.* and .data.*
   in RAM). SC01_RAMDATA is for the fixed build's per-sample tables: const,
   which would otherwise put them in flash. */
#ifdef SC01_IN_RAM
#define SC01_HOT __attribute__((section(".time_critical.sc01")))
#define SC01_RAMDATA __attribute__((section(".data.sc01_tab")))
#else
#define SC01_HOT
#define SC01_RAMDATA
#endif

/* The rare paths (a phoneme or a filter commit) are called, not inlined:
   inlined, they made the per-sample function save nine registers, which
   cost the RP2040 23 cycles a sample. */
#define SC01_COLD SC01_HOT __attribute__((noinline))

#ifndef SC01_FIXED
/* The glottal wave: a transistor ladder, rescaled so the middle is 0 and
   the top 1. Index 0 is the middle value, 1 is 0 V, 2-8 walk down the
   ladder; 9 and up are the middle again. (The fixed build has it already
   multiplied out in its voice table.) */
static const double glottal_wave[9] = {
    0, -4/7.0, 7/7.0, 6/7.0, 5/7.0, 4/7.0, 3/7.0, 2/7.0, 1/7.0
};
#endif

/* ---- helpers ----------------------------------------------------------- */

static inline unsigned bit(uint64_t v, int n) { return (unsigned)((v >> n) & 1); }

/* MAME's bitswap: the first bit named becomes the most significant. */
static unsigned bitswap4(uint64_t v, int b3, int b2, int b1, int b0)
{
    return (bit(v, b3) << 3) | (bit(v, b2) << 2) | (bit(v, b1) << 1) | bit(v, b0);
}

#ifndef SC01_FIXED
static double bits_to_caps(unsigned value, const double *caps, int n)
{
    double total = 0;
    for (int i = 0; i < n; i++) {
        if (value & 1) total += caps[i];
        value >>= 1;
    }
    return total;
}

static inline void shift_hist(sc01_real val, sc01_real *h, int n)
{
    for (int i = n - 1; i > 0; i--) h[i] = h[i - 1];
    h[0] = val;
}

/* 'a' is applied to x (inputs), 'b' to y (previous outputs). */
static inline sc01_real apply_filter(const sc01_real *x, const sc01_real *y,
                                     const sc01_real *a, int na,
                                     const sc01_real *b, int nb)
{
    sc01_real total = 0;
    for (int i = 0; i < na; i++) total += x[i] * a[i];
    for (int i = 1; i < nb; i++) total -= y[i - 1] * b[i];
    return total / b[0];
}

static void store(sc01_real *dst, const double *src, int n)
{
    for (int i = 0; i < n; i++) dst[i] = (sc01_real)src[i];
}

/* ---- the four filter shapes (bilinear transform, pre-warped) ----------- */

static void build_standard_filter(const sc01_t *c, sc01_real *ra, sc01_real *rb,
                                  double c1t, double c1b, double c2t,
                                  double c2b, double c3, double c4)
{
    double a[4], b[4];
    double k0 = c1t / (c->cclock * c1b);
    double k1 = c4 * c2t / (c->cclock * c1b * c3);
    double k2 = c4 * c2b / (c->cclock * c->cclock * c1b * c3);
    double fpeak = sqrt(fabs(k0 * k1 - k2)) / (2 * M_PI * k2);
    double zc = 2 * M_PI * fpeak / tan(M_PI * fpeak / c->sclock);
    double m0 = zc * k0, m1 = zc * k1, m2 = zc * zc * k2;

    a[0] = 1 + m0; a[1] = 3 + m0; a[2] = 3 - m0; a[3] = 1 - m0;
    b[0] = 1 + m1 + m2; b[1] = 3 + m1 - m2; b[2] = 3 - m1 - m2; b[3] = 1 - m1 + m2;
    store(ra, a, 4); store(rb, b, 4);
}

static void build_lowpass_filter(const sc01_t *c, sc01_real *ra, sc01_real *rb,
                                 double c1t, double c1b)
{
    double a[1], b[2];
    /* The caps put the cutoff near 150 Hz; recordings want ~4 kHz (MAME). */
    double k = c1b / (c->cclock * c1t) * (150.0 / 4000.0);
    double fpeak = 1 / (2 * M_PI * k);
    double zc = 2 * M_PI * fpeak / tan(M_PI * fpeak / c->sclock);
    double m = zc * k;

    a[0] = 1;
    b[0] = 1 + m; b[1] = 1 - m;
    store(ra, a, 1); store(rb, b, 2);
}

static void build_noise_shaper_filter(const sc01_t *c, sc01_real *ra, sc01_real *rb,
                                      double c1, double c2t, double c2b,
                                      double c3, double c4)
{
    double a[3], b[3];
    double k0 = c2t * c3 * c2b / c4;
    double k1 = c2t * (c->cclock * c2b);
    double k2 = c1 * c2t * c3 / (c->cclock * c4);
    double fpeak = sqrt(1 / k2) / (2 * M_PI);
    double zc = 2 * M_PI * fpeak / tan(M_PI * fpeak / c->sclock);
    double m0 = zc * k0, m1 = zc * k1, m2 = zc * zc * k2;

    a[0] = m0; a[1] = 0; a[2] = -m0;
    b[0] = 1 + m1 + m2; b[1] = 2 - 2 * m2; b[2] = 1 - m1 + m2;
    store(ra, a, 3); store(rb, b, 3);
}

static void build_injection_filter(const sc01_t *c, sc01_real *ra, sc01_real *rb,
                                   double c1b, double c2t, double c2b,
                                   double c3, double c4)
{
    double a[2], b[2];
    (void)c4;
    double k0 = c->cclock * c2t;
    double k1 = c->cclock * (c1b * c3 / c2t + c2t);
    double k2 = c2b;
    double zc = 2 * c->sclock;          /* not pre-warped */
    double m = zc * k2;

    a[0] = k0 + m; a[1] = k0 - m;
    b[0] = k1 + m; b[1] = k1 - m;
    store(ra, a, 2); store(rb, b, 2);
}

/* ---- the filters, from the committed parameters ------------------------ */

static const double f1caps[4]  = { 2546, 4973, 9861, 19724 };
static const double f2qcaps[4] = { 1390, 2965, 5875, 11297 };
static const double f2caps[5]  = { 833, 1663, 3164, 6327, 12654 };
static const double f3caps[4]  = { 2226, 4485, 9056, 18111 };

static void set_f1(sc01_t *c)
{
    build_standard_filter(c, c->f1_a, c->f1_b,
                          11247, 11797, 949, 52067,
                          2280 + bits_to_caps(c->filt_f1, f1caps, 4),
                          166272);
}

static void set_f2(sc01_t *c)
{
    build_standard_filter(c, c->f2v_a, c->f2v_b,
                          24840, 29154,
                          829 + bits_to_caps(c->filt_f2q, f2qcaps, 4),
                          38180,
                          2352 + bits_to_caps(c->filt_f2, f2caps, 5),
                          34270);
    build_injection_filter(c, c->f2n_a, c->f2n_b,
                           29154,
                           829 + bits_to_caps(c->filt_f2q, f2qcaps, 4),
                           38180,
                           2352 + bits_to_caps(c->filt_f2, f2caps, 5),
                           34270);
}

static void set_f3(sc01_t *c)
{
    build_standard_filter(c, c->f3_a, c->f3_b,
                          0, 17594, 868, 18828,
                          8480 + bits_to_caps(c->filt_f3, f3caps, 4),
                          50019);
}

static void set_fixed_filters(sc01_t *c)
{
    build_standard_filter(c, c->f4_a, c->f4_b, 0, 28810, 1165, 21457, 8558, 7289);
    build_lowpass_filter(c, c->fx_a, c->fx_b, 1122, 23131);
    build_noise_shaper_filter(c, c->fn_a, c->fn_b, 15500, 14854, 8450, 9523, 14083);
}
#else
#include "sc01_fxtab.h"

/* The fixed build's arithmetic: exact 64-bit products, one rounding. */
static inline int32_t q29(int64_t acc)
{
    return (int32_t)((acc + ((int64_t)1 << 28)) >> 29);
}

/* On the RP2040 (Cortex-M0+, MULS is 32 x 32 -> 32) GCC calls the SDK's
   __aeabi_lmul for this; put it in SRAM with PICO_INT64_OPS_IN_RAM=1. An
   inline four-part multiply was tried there and was slower, 1557 cycles a
   sample against 1411: it needs seven of the eight low registers, and GCC
   spills around every one. */
static inline int64_t mul(int32_t a, int32_t b) { return (int64_t)a * b; }

/* The residual that MAME's cubic form leaves after a switch (see "The
   fixed-point filters"): e = den(y) - num(x) over the last three samples,
   with the new coefficients. x, y: [0] is the last sample. */
SC01_HOT static int32_t residual_bq(const sc01_bq_t *f, const int32_t *x, const int32_t *y)
{
    return q29(((int64_t)y[0] << 29) + mul(f->d1, y[1]) + mul(f->d2, y[2])
             - mul(f->n0, x[0]) - mul(f->n1, x[1]) - mul(f->n2, x[2]));
}

SC01_HOT static int32_t residual_pk(const sc01_pk_t *f, const int32_t *x, const int32_t *y)
{
    return q29(((int64_t)y[0] << 29) + mul(f->d1, y[1]) + mul(f->d2, y[2])
             - mul(f->g, x[0] + 2 * x[1] + x[2]));
}

SC01_HOT static void set_f1(sc01_t *c)
{
    c->f1 = sc01_f1_tab[c->filt_f1];
    c->f1_e = residual_bq(&c->f1, c->voice_1, c->voice_2);
}

SC01_HOT static void set_f2(sc01_t *c)
{
    c->f2v = sc01_f2v_tab[c->filt_f2][c->filt_f2q];
    c->f2n = sc01_f2n_tab[c->filt_f2][c->filt_f2q];
    c->f2v_e = residual_bq(&c->f2v, c->voice_2, c->voice_3);
}

SC01_HOT static void set_f3(sc01_t *c)
{
    c->f3 = sc01_f3_tab[c->filt_f3];
    c->f3_e = residual_pk(&c->f3, c->vn_1, c->vn_2);
}

static void set_fixed_filters(sc01_t *c) { (void)c; }
#endif

/* ---- the digital half -------------------------------------------------- */

/* Unpack the ROM once. Its 64 words are in no particular order; each
   names its phoneme in bits 56-61, and MAME takes the first word that
   matches. Doing this per phoneme cost a Pico 70 us, all in one sample. */
static void decode_rom(sc01_t *c)
{
    memset(c->phones, 0, sizeof c->phones);
    for (int i = 0; i < 64; i++) {
        uint64_t val = 0;
        for (int k = 7; k >= 0; k--) val = (val << 8) | c->rom[i * 8 + k];
        sc01_phone_t *p = &c->phones[(val >> 56) & 0x3f];
        if (p->valid) continue;

        p->f1  = bitswap4(val, 0,  7, 14, 21);
        p->va  = bitswap4(val, 1,  8, 15, 22);
        p->f2  = bitswap4(val, 2,  9, 16, 23);
        p->fc  = bitswap4(val, 3, 10, 17, 24);
        p->f2q = bitswap4(val, 4, 11, 18, 25);
        p->f3  = bitswap4(val, 5, 12, 19, 26);
        p->fa  = bitswap4(val, 6, 13, 20, 27);

        /* Bit order inverted for these two: a prototype miswiring the ROM
           compensates for. */
        p->cld = bitswap4(val, 34, 32, 30, 28);
        p->vd  = bitswap4(val, 35, 33, 31, 29);

        p->closure = bit(val, 36);
        {
            uint64_t nv = ~val;
            p->duration = (uint8_t)((bit(nv, 37) << 6) | (bit(nv, 38) << 5) |
                                    (bit(nv, 39) << 4) | (bit(nv, 40) << 3) |
                                    (bit(nv, 41) << 2) | (bit(nv, 42) << 1) |
                                     bit(nv, 43));
        }
        p->valid = true;
    }
}

SC01_HOT static void phone_commit(sc01_t *c)
{
    /* Only these two counters reset on a phone change. */
    c->phonetick = 0;
    c->ticks = 0;

    const sc01_phone_t *p = &c->phones[c->phone];
    if (!p->valid)
        return;                    /* no ROM word for it: nothing changes */

    c->rom_f1  = p->f1;
    c->rom_va  = p->va;
    c->rom_f2  = p->f2;
    c->rom_fc  = p->fc;
    c->rom_f2q = p->f2q;
    c->rom_f3  = p->f3;
    c->rom_fa  = p->fa;
    c->rom_cld = p->cld;
    c->rom_vd  = p->vd;
    c->rom_closure  = p->closure;
    c->rom_duration = p->duration;

    /* Hard-wired on the die, not part of the ROM. */
    c->rom_pause = (c->phone == 0x03) || (c->phone == 0x3e);

    if (c->rom_vd == 0)
        c->cur_closure = c->rom_closure;
}

/* One step: one eighth of the distance to the target. */
static inline void interpolate(uint8_t *reg, uint8_t target)
{
    *reg = (uint8_t)(*reg - (*reg >> 3) + (target << 1));
}

SC01_COLD static void filters_commit(sc01_t *c, bool force)
{
    c->filt_fa = c->cur_fa >> 4;
    c->filt_fc = c->cur_fc >> 4;
    c->filt_va = c->cur_va >> 4;

    if (force || c->filt_f1 != c->cur_f1 >> 4) {
        c->filt_f1 = c->cur_f1 >> 4;
        set_f1(c);
    }

    if (force || c->filt_f2 != c->cur_f2 >> 3 || c->filt_f2q != c->cur_f2q >> 4) {
        c->filt_f2  = c->cur_f2 >> 3;
        c->filt_f2q = c->cur_f2q >> 4;
        set_f2(c);
    }

    if (force || c->filt_f3 != c->cur_f3 >> 4) {
        c->filt_f3 = c->cur_f3 >> 4;
        set_f3(c);
    }

    if (force)
        set_fixed_filters(c);
}

/* Called at main/36: every other sample. */
SC01_HOT static void chip_update(sc01_t *c)
{
    /* Phone tick counter; stops when ticks reach 16. */
    if (c->ticks != 0x10) {
        c->phonetick++;
        /* Comparator against duration << 2, one tick of delay. */
        if (c->phonetick == ((c->rom_duration << 2) | 1)) {
            c->phonetick = 0;
            c->ticks++;
            /* The closure latches on the delay that gates the noise
               amplitude (vd); US 4,433,210. */
            if (c->ticks == c->rom_vd)
                c->cur_closure = c->rom_closure;
        }
    }

    /* Two update timers, /16 (625 Hz) and /48 (208 Hz), phased apart. */
    c->update_counter++;
    if (c->update_counter == 0x30)
        c->update_counter = 0;

    bool tick_625 = !(c->update_counter & 0xf);
    bool tick_208 = c->update_counter == 0x28;

    /* Formants; frozen on a pause unless both volumes are zero. */
    if (tick_208 && (!c->rom_pause || !(c->filt_fa || c->filt_va))) {
        interpolate(&c->cur_f1,  c->rom_f1);
        interpolate(&c->cur_f2,  c->rom_f2);
        interpolate(&c->cur_f2q, c->rom_f2q);
        interpolate(&c->cur_f3,  c->rom_f3);
    }

    /* Non-formant update: fa and fc on the noise delay, va on closure's. */
    if (tick_625) {
        if (c->ticks >= c->rom_vd) {
            interpolate(&c->cur_fa, c->rom_fa);
            interpolate(&c->cur_fc, c->rom_fc);
        }
        if (c->ticks >= c->rom_cld)
            interpolate(&c->cur_va, c->rom_va);
    }

    /* Closure counter; used straight away, no pitch synchronisation. */
    if (!c->cur_closure && (c->filt_fa || c->filt_va))
        c->closure = 0;
    else if (c->closure != 7 << 2)
        c->closure++;

    /* Pitch counter: equality compare (+2 for the delay), so inflection
       changes can make it miss and wrap. Compared as an int, as in MAME:
       the target can be 0x100, which the 8-bit counter never reaches
       (inflection 0 with f1 = 15), and then it simply wraps. */
    c->pitch = (uint8_t)(c->pitch + 1);
    if (c->pitch == ((0xe0 ^ (c->inflection << 5) ^ (c->filt_f1 << 1)) + 2))
        c->pitch = 0;

    /* Filters update on index 1 of the pitch wave (four times running). */
    if ((c->pitch & 0xf9) == 0x08)
        filters_commit(c, false);

    /* 15-bit noise shift register, xnor of the last two bits. */
    bool inp = c->cur_noise && (c->noise != 0x7fff);
    c->noise = (uint16_t)(((c->noise << 1) & 0x7ffe) | inp);
    c->cur_noise = !(((c->noise >> 14) ^ (c->noise >> 13)) & 1);
}

/* ---- the analog half --------------------------------------------------- */

#ifndef SC01_FIXED

SC01_HOT static sc01_real analog_calc(sc01_t *c)
{
    /* Voice: the pitch wave, the linear amplifier, F1, F2 (voice half). */
    sc01_real v = c->pitch >= (9 << 3) ? 0 : (sc01_real)glottal_wave[c->pitch >> 3];
    v = v * c->filt_va / (sc01_real)15.0;
    shift_hist(v, c->voice_1, 4);
    v = apply_filter(c->voice_1, c->voice_2, c->f1_a, 4, c->f1_b, 4);
    shift_hist(v, c->voice_2, 4);
    v = apply_filter(c->voice_2, c->voice_3, c->f2v_a, 4, c->f2v_b, 4);
    shift_hist(v, c->voice_3, 4);

    /* Noise: amplitude, the shaper, then fc's share into F2 (noise half). */
    sc01_real n = (sc01_real)5e3 * (((c->pitch & 0x40) ? c->cur_noise : false) ? 1 : -1);
    n = n * c->filt_fa / (sc01_real)15.0;
    shift_hist(n, c->noise_1, 3);
    n = apply_filter(c->noise_1, c->noise_2, c->fn_a, 3, c->fn_b, 3);
    shift_hist(n, c->noise_2, 3);

    sc01_real n2 = n * c->filt_fc / (sc01_real)15.0;
    shift_hist(n2, c->noise_3, 2);
    n2 = apply_filter(c->noise_3, c->noise_4, c->f2n_a, 2, c->f2n_b, 2);
    shift_hist(n2, c->noise_4, 2);

    /* Mixed: F3, the complementary noise insertion, F4, closure, final LP. */
    sc01_real vn = v + n2;
    shift_hist(vn, c->vn_1, 4);
    vn = apply_filter(c->vn_1, c->vn_2, c->f3_a, 4, c->f3_b, 4);
    shift_hist(vn, c->vn_2, 4);

    vn += n * (15 ^ c->filt_fc) / (sc01_real)15.0;
    shift_hist(vn, c->vn_3, 4);
    vn = apply_filter(c->vn_3, c->vn_4, c->f4_a, 4, c->f4_b, 4);
    shift_hist(vn, c->vn_4, 4);

    vn = vn * (7 ^ (c->closure >> 2)) / (sc01_real)7.0;
    shift_hist(vn, c->vn_5, 2);
    vn = apply_filter(c->vn_5, c->vn_6, c->fx_a, 1, c->fx_b, 2);
    shift_hist(vn, c->vn_6, 2);

    return vn * (sc01_real)0.35;
}

#else
/* ---- the fixed-point filters ------------------------------------------

   Signals in Q24, coefficients in Q29 (sc01_fxtab.h), each filter summed
   in 64 bits and rounded once. Every filter is MAME's transfer function;
   the forms are cheaper, and every rearrangement is exact:

   * MAME's standard filter, H(s) = (1 + k0 s)/(1 + k1 s + k2 s^2) through
     the bilinear transform, is written over (1 + z^-1)^3, so its
     numerator and denominator share a factor (1 + z^-1). Divided out, it
     is a biquad: five multiplies instead of seven, and no pole on the unit
     circle at z = -1 for rounding to walk in. F3 and F4 have k0 = 0, which
     leaves g (1 + z^-1)^2 on top: three multiplies.
   * The same transfer function is not quite the same filter when the
     coefficients change, and the formant filters change all the time. With
     e = den(y) - num(x) for the biquad, the cubic form only demands
     e[n] = -e[n-1]. That is 0 for ever from a zero start, until a switch:
     then e, taken over the old samples with the new coefficients, is not
     0, and from there it alternates, ringing the resonators. So at each
     switch the fixed build computes that e once (set_f1/f2/f3), and each
     sample subtracts it and flips its sign: MAME's output to within 1e-8
     (209 dB in double), for one add, and rounding never accumulates.
     Without it the switching transients differ at -60 dB, in the formant
     band.
   * The noise shaper has a pole 1e-17 from z = 1 over a zero exactly at
     z = 1. Together they are a DC blocker at about 1e-13 Hz, i.e. nothing:
     the pair is dropped, leaving g (1 + z^-1)/(1 + p z^-1), and the noise
     source's 5e3 is in g. (Kept, that pole would let rounding drift.)
   * The shaper's output is kept divided by 15, which turns fc/15 and
     (15 ^ fc)/15 into integer multiplies.
   * The closure attenuator, the final low-pass's numerator and the 0.35
     output level are one table, indexed by closure >> 2.

   Measured against the double build: see "make check". */

static inline void shift3(int32_t *h, int32_t v) { h[2] = h[1]; h[1] = h[0]; h[0] = v; }
static inline void shift2(int32_t *h, int32_t v) { h[1] = h[0]; h[0] = v; }

/* x[0..2] holds this sample's input and two before; y[0..1] the last two
   outputs (not yet shifted). */
static inline int32_t biquad(const sc01_bq_t *f, const int32_t *x, const int32_t *y)
{
    return q29(mul(f->n0, x[0]) + mul(f->n1, x[1]) + mul(f->n2, x[2])
             - mul(f->d1, y[0]) - mul(f->d2, y[1]));
}

static inline int32_t peak(int32_t g, int32_t d1, int32_t d2,
                           const int32_t *x, const int32_t *y)
{
    return q29(mul(g, x[0] + 2 * x[1] + x[2]) - mul(d1, y[0]) - mul(d2, y[1]));
}

SC01_HOT static int32_t analog_calc(sc01_t *c)
{
    /* Voice: the pitch wave times va/15, F1, F2 (voice half). */
    int32_t v = c->pitch >= (9 << 3) ? 0 : sc01_voice_tab[c->filt_va][c->pitch >> 3];
    shift3(c->voice_1, v);
    v = biquad(&c->f1, c->voice_1, c->voice_2) - c->f1_e;
    c->f1_e = -c->f1_e;
    shift3(c->voice_2, v);
    v = biquad(&c->f2v, c->voice_2, c->voice_3) - c->f2v_e;
    c->f2v_e = -c->f2v_e;
    shift3(c->voice_3, v);

    /* Noise: +-fa/15, the shaper (out: n/15), fc's share into F2. */
    int32_t n = sc01_noise_tab[c->filt_fa];
    if (!((c->pitch & 0x40) && c->cur_noise))
        n = -n;
    shift2(c->noise_1, n);
    n = q29(mul(SC01_FN_G, c->noise_1[0] + c->noise_1[1])
          - mul(SC01_FN_D1, c->noise_2[0]));
    c->noise_2[0] = n;

    int32_t n2 = n * c->filt_fc;
    shift2(c->noise_3, n2);
    n2 = q29(mul(c->f2n.n0, c->noise_3[0]) + mul(c->f2n.n1, c->noise_3[1])
           - mul(c->f2n.d1, c->noise_4[0]));
    c->noise_4[0] = n2;

    /* Mixed: F3, the complementary noise insertion, F4, closure + LP. */
    int32_t vn = v + n2;
    shift3(c->vn_1, vn);
    vn = peak(c->f3.g, c->f3.d1, c->f3.d2, c->vn_1, c->vn_2) - c->f3_e;
    c->f3_e = -c->f3_e;
    shift3(c->vn_2, vn);

    vn += n * (15 ^ c->filt_fc);
    shift3(c->vn_3, vn);
    vn = peak(SC01_F4_G, SC01_F4_D1, SC01_F4_D2, c->vn_3, c->vn_4);
    shift2(c->vn_4, vn);

    vn = q29(mul(sc01_fx_tab[c->closure >> 2], vn) - mul(SC01_FX_D1, c->vn_6[0]));
    c->vn_6[0] = vn;
    return vn;
}
#endif

/* ---- the interface ----------------------------------------------------- */

SC01_COLD static void timer_fire(sc01_t *c)
{
    switch (c->timer_param) {
    case T_COMMIT_PHONE:
        phone_commit(c);
        c->timer_left += (int64_t)16 * (c->rom_duration * 4 + 1) * 4 * 9 + 2;
        c->timer_param = T_END_OF_PHONE;
        break;
    case T_END_OF_PHONE:
        c->ar_state = true;
        c->timer_active = false;
        break;
    }
}

void sc01_init(sc01_t *c, const uint8_t rom[512], uint32_t mainclock)
{
    memset(c, 0, sizeof *c);
    c->rom = rom;
    decode_rom(c);
    c->mainclock = mainclock;
    c->sclock = mainclock / 18.0;
    c->cclock = mainclock / 36.0;
    c->ar_state = true;
    sc01_reset(c);
}

void sc01_reset(sc01_t *c)
{
    /* No reset pin on the chip; start somewhere sane (MAME). */
    c->phone = 0x3f;
    c->inflection = 0;
    c->ar_state = true;
    c->sample_count = 0;
    c->timer_active = false;

    phone_commit(c);

    c->cur_fa = c->cur_fc = c->cur_va = 0;
    c->cur_f1 = c->cur_f2 = c->cur_f2q = c->cur_f3 = 0;
    filters_commit(c, true);

    c->pitch = 0;
    c->closure = 0;
    c->update_counter = 0;
    c->cur_closure = true;
    c->noise = 0;
    c->cur_noise = false;

    memset(c->voice_1, 0, sizeof c->voice_1);
    memset(c->voice_2, 0, sizeof c->voice_2);
    memset(c->voice_3, 0, sizeof c->voice_3);
    memset(c->noise_1, 0, sizeof c->noise_1);
    memset(c->noise_2, 0, sizeof c->noise_2);
    memset(c->noise_3, 0, sizeof c->noise_3);
    memset(c->noise_4, 0, sizeof c->noise_4);
    memset(c->vn_1, 0, sizeof c->vn_1);
    memset(c->vn_2, 0, sizeof c->vn_2);
    memset(c->vn_3, 0, sizeof c->vn_3);
    memset(c->vn_4, 0, sizeof c->vn_4);
    memset(c->vn_6, 0, sizeof c->vn_6);
#ifdef SC01_FIXED
    /* Zero histories leave no residual (they were set from the old ones) */
    c->f1_e = c->f2v_e = c->f3_e = 0;
#else
    memset(c->vn_5, 0, sizeof c->vn_5);
#endif
}

void sc01_write(sc01_t *c, uint8_t data)
{
    c->phone = data & 0x3f;
    c->ar_state = false;

    /* Commit ~0.1 ms later (72 main clocks), unless a commit is already
       pending; it overrides a pending end-of-phone. */
    if (!c->timer_active || c->timer_param != T_COMMIT_PHONE) {
        c->timer_active = true;
        c->timer_param = T_COMMIT_PHONE;
        c->timer_left = 72;
    }
}

void sc01_inflection(sc01_t *c, uint8_t data)
{
    c->inflection = data & 3;
}

bool sc01_request(const sc01_t *c)
{
    return c->ar_state;
}

/* The digital side of one sample: due timer events, then the chip clock,
   which ticks every other sample. */
SC01_HOT static void step(sc01_t *c)
{
    /* Timer events due at or before this sample's start happen first --
       the point where MAME's stream update would split. */
    while (c->timer_active && c->timer_left <= 0)
        timer_fire(c);

    c->sample_count++;
    if (c->sample_count & 1)
        chip_update(c);

    if (c->timer_active)
        c->timer_left -= 18;
}

#ifndef SC01_FIXED
float sc01_sample(sc01_t *c)
{
    step(c);
    return (float)analog_calc(c);
}
#else
SC01_HOT int32_t sc01_sample_q24(sc01_t *c)
{
    step(c);
    return analog_calc(c);
}

float sc01_sample(sc01_t *c)
{
    return sc01_sample_q24(c) * (1.0f / (1 << 24));
}
#endif
