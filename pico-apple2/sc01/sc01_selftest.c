/* Standalone bring-up test and demo for the Perfect Paul ][ SC-01 firmware.
   SPDX-License-Identifier: GPL-3.0-or-later

   The SP0256 firmware's self test, with the Votrax behind it: no Apple II,
   no slot traffic, a fixed script in a loop. It calls the firmware's own
   audio code through pp2_audio.h and its own protocol code through
   pp2_sc01.h, so a self test that makes a sound is a firmware that makes the
   same sound.

   Everything runs on core 0, so the meter it prints is the whole load: the
   SC-01 core, the resampler and the output, plus this loop. The firmware
   puts audio on core 1 and leaves core 0 to the slot.

   The script: Tandy's own VOICDEMO lines from the TRS-80 Voice Synthesizer,
   which is an SC-01 -- phonemes chosen by Votrax-era hands, so the reference
   for how this chip is meant to sound; four lines of English through the
   rules; one word at all four inflections; and on the first pass only,
   every phoneme the chip has, named on the console as it sounds. */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "pico/stdlib.h"

#include "pp2_audio.h"
#include "pp2_sc01.h"

typedef enum { ITEM_TEXT, ITEM_PHONEMES, ITEM_INFLECT, ITEM_TOUR } item_kind_t;

typedef struct {
    item_kind_t kind;
    const char *label;
    const char *body;
} item_t;

/* VOICDEMO/BAS, the TRS-80 Voice Synthesizer's 1980 demo: Tandy's
   character codes, turned into the SC-01 names the synthesizer's own code
   table maps them to. */
static const item_t script[] = {
    { ITEM_PHONEMES, "Tandy VOICDEMO: hello, this is T-",
      "PA1 H EH1 UH3 L UH3 O2 U1 PA1 THV I1 I3 S PA0 I1 I2 I3 Z Z PA1 "
      "UH1 UH1 T E1 E1 STOP" },
    { ITEM_PHONEMES, "Tandy VOICDEMO: R-S-",
      "UH3 R EH1 S S PA0" },
    { ITEM_PHONEMES, "Tandy VOICDEMO: eighty voice synthesizer",
      "A1 AY Y D Y1 PA1 V O1 UH3 EH3 Y S S PA1 S I1 N TH UH3 S AH1 Y Z ER R PA1" },
    { ITEM_PHONEMES, "Tandy VOICDEMO: demonstration program",
      "D EH2 M UH3 N S T R IU AY SH N PA1 PA0 P R O2 U1 G R AE1 EH3 M PA1 STOP" },
    { ITEM_PHONEMES, "Tandy VOICDEMO: I can be programmed to speak any words by using phonemes",
      "PA1 AH1 EH3 Y K AE1 EH3 N B AY Y P R O1 G R AE1 EH3 M D PA0 T IU U1 U1 "
      "S P AY Y K PA0 PA1 PA0 EH3 EH1 N Y W ER R D Z PA1 B AH1 EH3 Y IU U1 Z "
      "NG F O2 O2 N AY Y M Z PA1 STOP" },
    { ITEM_PHONEMES, "Tandy VOICDEMO: all of my phonemes are listed in your operator's manual",
      "PA1 AW L UH3 UH3 V M AH1 EH3 Y F O2 O2 N AY Y M Z PA1 AH1 UH3 R L I1 "
      "S T I3 D PA1 I1 N Y O1 R AH1 P ER A1 AY T ER Z M AE1 EH3 N Y1 U1 UH3 "
      "L PA1 STOP" },

    { ITEM_TEXT, "text to speech", "HELLO. I AM PERFECT PAUL TWO." },
    /* VOWTRAX: the rules say VOTRAX as "VAH-trax" */
    { ITEM_TEXT, "text to speech", "NOW I CAN SPEAK WITH A VOWTRAX VOICE." },
    { ITEM_TEXT, "text to speech", "THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG." },
    { ITEM_TEXT, "text to speech", "DAISY, DAISY, GIVE ME YOUR ANSWER DO." },

    { ITEM_INFLECT, "one word, inflections 0 1 2 3", "H EH1 L O U1 PA1" },

    /* Last, and on the first pass only: it is long, and once is enough. */
    { ITEM_TOUR, "all 64 phonemes (first pass only)", NULL },
};

#define N_ITEMS ((int)(sizeof script / sizeof script[0]))

/* One buffer is 128 samples at 22.05 kHz, 5.8 ms: the audio path is the
   clock, as in the SP0256 self test. */
#define GAP_BUFFERS   86u    /* ~0.5 s between items  */
#define TOUR_BUFFERS  26u    /* ~0.15 s between sounds */
#define WORD_BUFFERS  52u    /* ~0.3 s between inflections */

static void print_meter(void)
{
    static uint32_t seen;
    static int windows;
    pp2_audio_meter_t m;
    if (!pp2_audio_meter(seen, &m)) return;
    seen = m.seq;

    /* The first window includes filling the output's own buffers, so it
       reads fast; from the second on, the rate is what the output takes. */
    const double wall  = (double)m.wall_us;
    const double rate  = (double)m.samples * 1e6 / wall;
    const double synth = 100.0 * (double)m.synth_us / wall;
    const double give  = 100.0 * (double)m.give_min_us * (double)m.buffers / wall;
    const double budget = 1e6 * (double)m.samples / (double)m.buffers /
                          (double)pp2_audio_rate();
    printf("  [meter] synth %.1f%%, output >= %.1f%% of a core at %lu MHz; "
           "worst buffer %" PRIu32 " us of %.0f; rate %.1f Hz%s; holds %" PRIu32 "\n",
           synth, give, (unsigned long)(clock_get_hz(clk_sys) / 1000000u),
           m.synth_max_us, budget, rate, windows++ ? "" : " (filling)",
           pp2_sc_holds());
}

int main(void)
{
    pp2_audio_set_clock();   /* PWM only, and before stdio_init_all() */
    stdio_init_all();

#ifdef PICO_DEFAULT_LED_PIN
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_put(PICO_DEFAULT_LED_PIN, 1);
#endif

    printf("\nPerfect Paul ][ -- Votrax SC-01 self test\n");
    printf("build %s %s\n", __DATE__, __TIME__);
    printf("System clock: %lu Hz, audio %s at %lu Hz, chip at %u Hz\n",
           (unsigned long)clock_get_hz(clk_sys), SC01_AUDIO_I2S ? "I2S" : "PWM",
           (unsigned long)pp2_audio_rate(), PP2_SC_SAMPLE_RATE);
    printf("No Apple II needed. Speaks in a loop.\n\n");

    struct audio_buffer_pool *pool = pp2_audio_init();
    pp2_sc_init();

    int      item = -1;
    int      sub  = 0;      /* step within a tour or an inflection run */
    uint32_t wait = 0u;
    int      pass = 0;

    for (;;) {
        if (pp2_sc_idle()) {
            const item_t *it = (item >= 0) ? &script[item] : NULL;
            if (wait > 0u) {
                --wait;
            } else if (it && it->kind == ITEM_TOUR && sub < 64) {
                printf("    %2d  %s\n", sub, pp2_sc_name((uint8_t)sub));
                pp2_sc_push((uint8_t)sub);
                pp2_sc_push(0x3f);          /* STOP, so each stands alone */
                ++sub;
                wait = TOUR_BUFFERS;
            } else if (it && it->kind == ITEM_INFLECT && sub < 4) {
                printf("    :%d\n", sub);
                pp2_sc_set_inflection((uint8_t)sub);
                pp2_sc_say(it->body);
                ++sub;
                wait = WORD_BUFFERS;
            } else {
                pp2_sc_set_inflection(0u);
                if (++item >= N_ITEMS ||
                    (script[item].kind == ITEM_TOUR && pass > 0)) {
                    item = 0;
                    printf("\n--- pass %d complete ---\n\n", ++pass);
                }
                it = &script[item];
                sub = 0;
                printf("%d. %s\n", item + 1, it->label);
                switch (it->kind) {
                case ITEM_TEXT:
                    printf("    \"%s\"\n", it->body);
                    pp2_sc_say_english(it->body);
                    break;
                case ITEM_PHONEMES:
                    printf("    %s\n", it->body);
                    pp2_sc_say(it->body);
                    break;
                case ITEM_INFLECT:
                    printf("    %s\n", it->body);
                    break;
                case ITEM_TOUR:
                    break;
                }
                wait = GAP_BUFFERS;
            }
        }

        pp2_audio_fill(pool);
        print_meter();
    }
}
