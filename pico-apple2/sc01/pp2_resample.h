/* The SC-01's 40 kHz stream to the card's output rate, shared by the
   firmware and the host renderer so both run the identical arithmetic.
   SPDX-License-Identifier: GPL-3.0-or-later

   Linear interpolation, as the SP0256 firmware's sp0256_resample.h does
   it, and enough here because the SC-01 band-limits itself: its final
   filter leaves 42 dB less above 5.5 kHz than below. Measured on the demo
   against ideal (polyphase) resampling to 22.05 kHz: 45 dB, and an
   anti-alias FIR in front did not improve on it at up to 23 taps. */
#ifndef PP2_RESAMPLE_H
#define PP2_RESAMPLE_H
#include <stdint.h>

typedef struct { uint32_t phase; int16_t cur, nxt; } pp2_rs_t;

/* (source_rate << 16) / output_rate */
#define PP2_RS_INC(src, out) ((uint32_t)(((uint64_t)(src) << 16) / (out)))

/* `src` is a macro argument rather than a function pointer, so the chip's
   sample function is called directly in the firmware's hot loop. The phase
   goes in as 15 bits: a full-scale step times a 16-bit phase would
   overflow 32 bits. */
#define PP2_RS_NEXT(r, inc, src)                                          \
    ({                                                                    \
        (r)->phase += (inc);                                              \
        while ((r)->phase >= 0x10000u) {                                  \
            (r)->phase -= 0x10000u;                                       \
            (r)->cur = (r)->nxt;                                          \
            (r)->nxt = (src);                                             \
        }                                                                 \
        (int16_t)((r)->cur + (((int32_t)((r)->nxt - (r)->cur) *           \
                               (int32_t)((r)->phase >> 1)) >> 15));       \
    })
#endif
