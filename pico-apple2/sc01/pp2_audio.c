/* Perfect Paul ][ SC-01 firmware: the audio path.
   SPDX-License-Identifier: GPL-3.0-or-later

   The SP0256 firmware's pp2_audio.c with the SC-01 behind it. The pool setup
   and the PWM clock handling come from this card's MIT-licensed DECtalk
   main.c by way of that file. */

#include "pp2_audio.h"
#include "pp2_resample.h"
#include "pp2_sc01.h"

#include <assert.h>
#include <stdbool.h>

#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "hardware/timer.h"
#include "pico/stdlib.h"

#if SC01_AUDIO_I2S
#include "pico/audio_i2s.h"
#else
#include "pico/audio_pwm.h"
#endif

/* The rate. pico_audio_pwm plays one sample per 16 carrier periods of 136
   PIO cycles, which at the 48 MHz it assumes is 22058.8 Hz -- the 22058 its
   own consumer format declares. It does no rate conversion: whatever goes
   into the pool is played at that rate, so the producer has to match it.
   (The DECtalk build defines AUDIO_HALF_FREQ, which repeats every sample and
   halves it to 11029.) I2S takes the rate it is given. */
#if SC01_AUDIO_I2S
#define AUDIO_SAMPLE_RATE 22050u
#else
#define AUDIO_SAMPLE_RATE 22058u
#endif

/* 128 samples is 5.8 ms, about the SP0256 firmware's 6.4. */
#define AUDIO_BUFFER_SAMPLES 128u

#ifndef SC01_PWM_GPIO
#define SC01_PWM_GPIO 28u
#endif

#if !SC01_AUDIO_I2S
/* pico_audio_pwm's PIO program assumes a 48 MHz PIO clock and never sets a
   divider. Run the core at 96 MHz and divide by exactly two; the divider is
   computed from the clock actually granted. */
#define PWM_PIO_CLOCK_HZ 48000000u
#define PWM_SYS_CLOCK_KHZ 96000u
#define AUDIO_PIO (PICO_AUDIO_PWM_PIO ? pio1 : pio0)
#endif

uint32_t pp2_audio_rate(void) { return AUDIO_SAMPLE_RATE; }

void pp2_audio_set_clock(void)
{
#if !SC01_AUDIO_I2S
    set_sys_clock_khz(PWM_SYS_CLOCK_KHZ, false);
#endif
}

struct audio_buffer_pool *pp2_audio_init(void)
{
    static audio_format_t audio_format = {
        .format = AUDIO_BUFFER_FORMAT_PCM_S16,
        .sample_freq = AUDIO_SAMPLE_RATE,
        .channel_count = 1,
    };

    static struct audio_buffer_format producer_format = {
        .format = &audio_format,
        .sample_stride = 2,
    };

    struct audio_buffer_pool *pool =
        audio_new_producer_pool(&producer_format, 3, AUDIO_BUFFER_SAMPLES);
    if (pool == NULL) {
        panic("Unable to allocate Pico audio producer pool");
    }

    const struct audio_format *output_format = NULL;
    bool ok = false;

#if SC01_AUDIO_I2S
    const struct audio_i2s_config config = {
        .data_pin = PICO_AUDIO_I2S_DATA_PIN,
        .clock_pin_base = PICO_AUDIO_I2S_CLOCK_PIN_BASE,
        .dma_channel = 0,
        .pio_sm = 0,
    };
    output_format = audio_i2s_setup(&audio_format, &config);
    if (output_format == NULL) {
        panic("Unable to set up I2S audio");
    }
    ok = audio_i2s_connect(pool);
    assert(ok);
    audio_i2s_set_enabled(true);
#else
    struct audio_pwm_channel_config config = default_mono_channel_config;
    config.core.base_pin = SC01_PWM_GPIO;
    output_format = audio_pwm_setup(&audio_format, -1, &config);
    if (output_format == NULL) {
        panic("Unable to set up PWM audio");
    }

    /* audio_pwm_setup() ends with pio_sm_init(), which resets the divider
       to 1.0, so this has to come after it and before the machine runs. */
    pio_sm_set_clkdiv(AUDIO_PIO, PICO_AUDIO_PWM_MONO_PIO_SM,
                      (float)clock_get_hz(clk_sys) / (float)PWM_PIO_CLOCK_HZ);

    ok = audio_pwm_default_connect(pool, false);
    assert(ok);
    audio_pwm_set_enabled(true);
#endif

    (void)output_format;
    (void)ok;
    return pool;
}

/* ------------------------------------------------------------------ meter */

static volatile pp2_audio_meter_t published;

static struct {
    uint32_t start_us;
    uint32_t buffers, samples, synth_us, synth_max_us, give_min_us;
} win = { .give_min_us = UINT32_MAX };

int pp2_audio_meter(uint32_t seen, pp2_audio_meter_t *m)
{
    const uint32_t seq = published.seq;
    if (seq == seen || seq == 0u) return 0;
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    m->seq          = seq;
    m->buffers      = published.buffers;
    m->samples      = published.samples;
    m->wall_us      = published.wall_us;
    m->synth_us     = published.synth_us;
    m->synth_max_us = published.synth_max_us;
    m->give_min_us  = published.give_min_us;
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    return published.seq == seq;   /* torn if a new window landed meanwhile */
}

static void meter_account(uint32_t t_start, uint32_t t_synth, uint32_t t_give,
                          uint32_t n)
{
    if (win.buffers == 0u) win.start_us = t_start;
    const uint32_t synth = t_synth - t_start;
    const uint32_t give  = t_give - t_synth;
    win.synth_us += synth;
    if (synth > win.synth_max_us) win.synth_max_us = synth;
    if (give < win.give_min_us) win.give_min_us = give;
    win.samples += n;
    if (++win.buffers < PP2_AUDIO_WINDOW) return;

    published.buffers      = win.buffers;
    published.samples      = win.samples;
    published.wall_us      = t_give - win.start_us;
    published.synth_us     = win.synth_us;
    published.synth_max_us = win.synth_max_us;
    published.give_min_us  = win.give_min_us;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    published.seq = published.seq + 1u;

    win.buffers = win.samples = win.synth_us = win.synth_max_us = 0u;
    win.give_min_us = UINT32_MAX;
}

/* ------------------------------------------------------------------- fill */

/* In SRAM with the core's own sample path: this loop is where the card
   spends most of a core. no_inline, or GCC folds it into its caller,
   which is in flash, section attribute and all. */
static void __no_inline_not_in_flash_func(make_samples)(int16_t *out, uint32_t n)
{
    static pp2_rs_t rs;
    const uint32_t inc = PP2_RS_INC(PP2_SC_SAMPLE_RATE, AUDIO_SAMPLE_RATE);
    for (uint32_t i = 0u; i < n; ++i) {
        out[i] = PP2_RS_NEXT(&rs, inc, pp2_sc_sample());
    }
}

void pp2_audio_fill(struct audio_buffer_pool *pool)
{
    struct audio_buffer *buffer = take_audio_buffer(pool, true);
    int16_t *out = (int16_t *)buffer->buffer->bytes;

    pp2_sc_service();

    /* Unconditional, as on the SP0256: a quiet chip is a chip saying STOP,
       so there is no "not speaking" case, and the carrier never clicks. */
    const uint32_t n = buffer->max_sample_count;
    const uint32_t t0 = time_us_32();
    make_samples(out, n);
    const uint32_t t1 = time_us_32();
    buffer->sample_count = n;
    give_audio_buffer(pool, buffer);
    const uint32_t t2 = time_us_32();

    meter_account(t0, t1, t2, n);
}
