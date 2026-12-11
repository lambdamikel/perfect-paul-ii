/* Perfect Paul ][ -- Votrax SC-01 firmware for the Apple II slot card.
   SPDX-License-Identifier: GPL-3.0-or-later

   A third UF2 for the same card as the DECtalk and SP0256 firmwares: same
   slot interface, same 74LVC245, same audio stage, same stop byte. Behind
   it is a simulation of the Votrax SC-01-A -- the chip in the Mockingboard,
   the Type 'N Talk and Tandy's TRS-80 Voice Synthesizer -- built from the
   die by MAME's Olivier Galibert and run here in fixed point (core/).

   The slot front end and the GP0-GP8 warnings are the SP0256 firmware's,
   adapted there from this card's MIT-licensed DECtalk main.c. The SC-01
   core is BSD-3; this file and the binary are GPL-3, because the text mode
   uses the SP0256 firmware's GPL-3 letter-to-sound rules.

   See pp2_sc01.h for the Apple II byte protocol. */

#include <assert.h>
#include <stdbool.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "apple2_slot_rx.pio.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"

#include "pp2_audio.h"
#include "pp2_sc01.h"

#define APPLE2_DATA_BASE_GPIO 0u
#define APPLE2_WRITE_STROBE_GPIO 8u
#define APPLE2_DATA_WIDTH 8u

_Static_assert(APPLE2_WRITE_STROBE_GPIO ==
                   APPLE2_DATA_BASE_GPIO + APPLE2_DATA_WIDTH,
               "PIO expects /WRSEL immediately after D7");

/* The 74LVC245 is permanently enabled and drives GP0-GP7 push-pull from the
   same 3.3 V rail as the Pico, with no series resistors, so anything that
   turns one of those pins into an output is a rail-to-rail fight. GP0/GP1
   are the default UART0 pins: CMakeLists disables UART stdio, and this
   fails the build if that ever changes. */
#if defined(LIB_PICO_STDIO_UART) && LIB_PICO_STDIO_UART
#if defined(PICO_DEFAULT_UART_TX_PIN) &&                    \
    PICO_DEFAULT_UART_TX_PIN >= APPLE2_DATA_BASE_GPIO &&    \
    PICO_DEFAULT_UART_TX_PIN <= APPLE2_WRITE_STROBE_GPIO
#error "UART stdio would drive a pin the 74LVC245 also drives. Keep pico_enable_stdio_uart(<target> 0), or move the UART off the bus pins."
#endif
#endif

#ifndef SC01_SPEAK_STARTUP_BANNER
#define SC01_SPEAK_STARTUP_BANNER 0
#endif

/* Through the same rules a program's text goes through, so the greeting is
   also a check that the text mode works, and it names the voice: the SP0256
   firmware says "Perfect Paul Two ready" too, and a card should say which
   UF2 it is running. VOWTRAX is a respelling: the rules read VOTRAX as
   "VAH-trax". */
#ifndef SC01_STARTUP_BANNER_TEXT
#define SC01_STARTUP_BANNER_TEXT "HELLO. THIS IS PERFECT PAUL TWO, WITH A VOWTRAX VOICE."
#endif

typedef struct {
    PIO pio;
    uint sm;
    uint offset;
} apple2_bus_t;

static struct audio_buffer_pool *audio_pool;

/* Core 1 owns the audio path and nothing else, because core 0 must be free
   to drain the slot FIFO. The handshake keeps the write receiver closed
   until the chip can be heard. */
static void core1_audio_task(void) {
    audio_pool = pp2_audio_init();
    pp2_sc_init();

    multicore_fifo_push_blocking(1u);

    for (;;) {
        pp2_audio_fill(audio_pool);
    }
}

static apple2_bus_t apple2_bus_init(void) {
    apple2_bus_t bus = {
        .pio = pio1, /* pico_audio_i2s uses PIO0 in this port */
        .sm = 0u,
        .offset = 0u,
    };

    bus.sm = pio_claim_unused_sm(bus.pio, true);
    bus.offset = pio_add_program(bus.pio, &apple2_slot_rx_program);

    /* U2 (74LVC245) drives these inputs directly, push-pull and
       unresistored: clear the pull-down the RP2040 enables at reset. GP8
       keeps a pull-up so the strobe reads idle when U3 is absent during
       bring-up; see the hardware reference in the repository README. */
    for (uint pin = APPLE2_DATA_BASE_GPIO;
         pin < APPLE2_WRITE_STROBE_GPIO;
         ++pin) {
        pio_gpio_init(bus.pio, pin);
        gpio_disable_pulls(pin);
    }
    pio_gpio_init(bus.pio, APPLE2_WRITE_STROBE_GPIO);
    gpio_pull_up(APPLE2_WRITE_STROBE_GPIO);

    pio_sm_config config = apple2_slot_rx_program_get_default_config(bus.offset);
    sm_config_set_in_pins(&config, APPLE2_DATA_BASE_GPIO);
    sm_config_set_jmp_pin(&config, APPLE2_WRITE_STROBE_GPIO);
    sm_config_set_in_shift(&config, false, false, 32u);
    sm_config_set_fifo_join(&config, PIO_FIFO_JOIN_RX);

    pio_sm_set_consecutive_pindirs(
        bus.pio,
        bus.sm,
        APPLE2_DATA_BASE_GPIO,
        APPLE2_DATA_WIDTH + 1u,
        false);
    pio_sm_init(bus.pio, bus.sm, bus.offset, &config);
    pio_sm_set_enabled(bus.pio, bus.sm, true);

    return bus;
}

static void init_ready_led(void) {
#ifdef PICO_DEFAULT_LED_PIN
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_put(PICO_DEFAULT_LED_PIN, 0);
#endif
}

static void set_ready_led(bool ready) {
#ifdef PICO_DEFAULT_LED_PIN
    gpio_put(PICO_DEFAULT_LED_PIN, ready ? 1 : 0);
#else
    (void)ready;
#endif
}

/* A stop has to be acknowledged by core 1 before core 0 takes more, or a
   stop and a phoneme POKEd back to back lose the phoneme to the flush.
   Core 1 answers within one audio buffer, under 6 ms. */
static void settle_stop(void) {
    while (pp2_sc_stop_pending()) {
        tight_loop_contents();
    }
}

/* Core 1's load, every ~5 s window: the first two after boot, and after
   that only a window whose worst buffer came within a quarter of the
   deadline, which is the warning that matters. Ctrl-E prints it on demand. */
static pp2_audio_meter_t meter;

static void print_meter(void) {
    if (meter.seq == 0u) {
        printf("core1: no window yet\n");
        return;
    }
    const uint32_t permille = (uint32_t)(1000ull * meter.synth_us / meter.wall_us);
    printf("core1: synth %" PRIu32 ".%" PRIu32 "%%, worst buffer %" PRIu32
           " us of %" PRIu32 "; rate %" PRIu32 " Hz\n",
           permille / 10u, permille % 10u, meter.synth_max_us,
           (uint32_t)((uint64_t)meter.samples * 1000000ull / meter.buffers /
                      pp2_audio_rate()),
           (uint32_t)((uint64_t)meter.samples * 1000000ull / meter.wall_us));
}

static void watch_meter(void) {
    pp2_audio_meter_t m;
    if (!pp2_audio_meter(meter.seq, &m)) return;
    meter = m;
    const uint32_t budget_us = (uint32_t)((uint64_t)m.samples * 1000000ull /
                                          m.buffers / pp2_audio_rate());
    if (m.seq > 2u && m.synth_max_us < budget_us - budget_us / 4u) return;
    print_meter();
}

/* USB only: the slot protocol ignores control bytes, so Ctrl-E can be the
   bench's "what are you doing" without the Apple II ever being able to
   send it by accident. */
static void print_status(void) {
    printf("spoken=%" PRIu32 " staged=%" PRIu32 " dropped=%" PRIu32
           " rejected=%" PRIu32 " holds=%" PRIu32 " idle=%d mode=%s infl=%u\n",
           pp2_sc_spoken(), pp2_sc_staged(), pp2_sc_dropped(),
           pp2_sc_rejected(), pp2_sc_holds(), pp2_sc_idle(),
           pp2_sc_get_mode() == PP2_SC_TEXT ? "text" : "phoneme",
           pp2_sc_get_inflection());
    print_meter();
}

int main(void) {
    pp2_audio_set_clock();   /* PWM only, and before stdio_init_all() */

    stdio_init_all();
    init_ready_led();

    printf("\nPerfect Paul ][ -- Votrax SC-01 firmware\n");
    printf("System clock: %" PRIu32 " Hz\n", clock_get_hz(clk_sys));

    multicore_launch_core1(core1_audio_task);

    /* Do not expose the write receiver until audio and the chip are ready. */
    multicore_fifo_pop_blocking();
    const apple2_bus_t bus = apple2_bus_init();

    set_ready_led(true);
    printf("READY: 74LVC245 D0-D7 on GP0-GP7, /WRSEL on GP8 (3.3 V logic)\n");
    printf("Text: HELLO <CR>  |  phonemes: POKE SP,192+code, or $B1 then H EH1 L O U1 <CR>\n");

#if SC01_SPEAK_STARTUP_BANNER
    /* After a settle, as on the SP0256: the card is ready within a couple of
       hundred milliseconds of power-on, while the audio stage is not. */
    sleep_ms(400);
    const int n = pp2_sc_say_english(SC01_STARTUP_BANNER_TEXT);
    printf("banner: %d phonemes queued\n", n);
#endif

    pp2_sc_input_t slot = {0};
    pp2_sc_input_t usb = {0};
    uint32_t last_dropped = 0u;
    uint32_t last_rejected = 0u;

    /* The first few bytes off the slot, traced: whether the card is being
       written to at all, and whether what arrives is what was sent. */
    uint32_t traced = 0u;

    for (;;) {
        while (!pio_sm_is_rx_fifo_empty(bus.pio, bus.sm)) {
            const uint8_t byte = (uint8_t)(pio_sm_get(bus.pio, bus.sm) & 0xffu);
            if (traced < 24u) {
                ++traced;
                printf("slot[%2" PRIu32 "] = $%02x%s\n", traced, byte,
                       (byte == 0x90u || byte == 0x03u) ? "   <- STOP" : "");
            }
            pp2_sc_feed(&slot, byte);
            settle_stop();
        }

        /* USB CDC, the same protocol: type a line and press Enter; Ctrl-C
           stops, Ctrl-E prints the card's state. */
        for (;;) {
            const int input = getchar_timeout_us(0u);
            if (input == PICO_ERROR_TIMEOUT) {
                break;
            }
            if (input == 0x05) {
                print_status();
                continue;
            }
            pp2_sc_feed(&usb, (uint8_t)input);
            settle_stop();
        }

        const uint32_t dropped = pp2_sc_dropped();
        const uint32_t rejected = pp2_sc_rejected();
        if (dropped != last_dropped || rejected != last_rejected) {
            printf("dropped=%" PRIu32 " rejected=%" PRIu32 " staged=%" PRIu32 "\n",
                   dropped, rejected, pp2_sc_staged());
            last_dropped = dropped;
            last_rejected = rejected;
        }

        watch_meter();
        tight_loop_contents();
    }
}
