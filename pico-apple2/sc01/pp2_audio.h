/* Perfect Paul ][ SC-01 firmware: the audio path, shared by the firmware and
   the self test. SPDX-License-Identifier: GPL-3.0-or-later

   The SP0256 firmware's pp2_audio, for the same reason: a self test that
   makes a sound is a firmware that makes the same sound, because it is the
   same code. What differs is the rate -- the SC-01 runs at 40 kHz and its
   output is resampled to 22.05 kHz, not 11.025 -- and a meter, because the
   SC-01 core is the heaviest thing this card has run on an RP2040. */
#ifndef PP2_AUDIO_H
#define PP2_AUDIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* PWM only, before stdio_init_all(), so the UART divisors follow the final
   clock. A no-op on the I2S path. */
void pp2_audio_set_clock(void);

/* Bring up the backend chosen at build time. Panics on failure. */
struct audio_buffer_pool *pp2_audio_init(void);

/* One buffer's worth, from the SC-01 through the resampler. Blocks until the
   output wants it, which paces everything. Applies a pending stop first. */
void pp2_audio_fill(struct audio_buffer_pool *pool);

/* The nominal output rate this build fills buffers at. */
uint32_t pp2_audio_rate(void);

/* The meter, published every PP2_AUDIO_WINDOW buffers by whichever core
   fills them, read by whichever core prints. `seq` changes when a new
   window is in; the reader copies and checks it did not change meanwhile.

     synth_us   time spent making samples (the SC-01 and the resampler)
     synth_max  the worst single buffer of it
     give_min   the quickest hand-over to the output: the backend's own
                work with no waiting in it, which for PWM is the dither
     wall_us    the window's length, so samples/wall_us is the rate the
                output actually takes them at                            */
#define PP2_AUDIO_WINDOW 860u     /* about 5 s */

typedef struct {
    uint32_t seq;
    uint32_t buffers;
    uint32_t samples;
    uint32_t wall_us;
    uint32_t synth_us;
    uint32_t synth_max_us;
    uint32_t give_min_us;
} pp2_audio_meter_t;

/* Returns 1 and fills *m when a window newer than `seen` is in. */
int pp2_audio_meter(uint32_t seen, pp2_audio_meter_t *m);

#ifdef __cplusplus
}
#endif
#endif
