/* Render what the Apple II card will say, on a PC.
   SPDX-License-Identifier: GPL-3.0-or-later

   Links the firmware's own pp2_sc01.c and the same fixed-point SC-01 core,
   and feeds it one byte at a time exactly as the slot does, then resamples
   to the card's output rate with the card's own resampler. A protocol or
   phoneme mistake shows up in a WAV here rather than in a slot.

     ./pp2_render -o hi.wav "HELLO THERE"            # English, the default
     ./pp2_render -P -o hi.wav "H EH1 L O U1 PA1"   # phoneme mode
     ./pp2_render -p 180,219,194,216 -o x.wav       # raw POKEs, as POKEd
     ./pp2_render -v -q "HELLO"                     # what the chip is given */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "pp2_sc01.h"
#include "pp2_resample.h"

#define OUT_RATE 22050u
#define TAIL_SAMPLES (OUT_RATE / 20u)   /* 50 ms after the chip goes quiet */

static void put32(FILE *f, uint32_t v) { for (int i = 0; i < 4; ++i) fputc((v >> (8 * i)) & 0xff, f); }
static void put16(FILE *f, uint16_t v) { fputc(v & 0xff, f); fputc((v >> 8) & 0xff, f); }

static void wav_header(FILE *f, uint32_t rate, uint32_t samples)
{
    const uint32_t data = samples * 2u;
    fwrite("RIFF", 1, 4, f); put32(f, 36u + data); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); put32(f, 16u); put16(f, 1); put16(f, 1);
    put32(f, rate); put32(f, rate * 2u); put16(f, 2); put16(f, 16);
    fwrite("data", 1, 4, f); put32(f, data);
}

static void trace(uint8_t word, uint32_t sample)
{
    printf("%9.1f ms  %-4s :%u\n", sample * 1000.0 / PP2_SC_SAMPLE_RATE,
           pp2_sc_name(word), word >> 6);
}

static void usage(void)
{
    fputs("usage: pp2_render [-o out.wav] [-q] [-v] [-P|-T] [-i n] [-p bytes] [text ...]\n"
          "  text        one line, as the card receives it before a CR\n"
          "  -p bytes    comma-separated decimal bytes to feed instead,\n"
          "              exactly what BASIC would POKE (192+code, 180+infl ...)\n"
          "  -P / -T     phoneme / English text mode (default: text)\n"
          "  -i n        inflection 0..3 to start at\n"
          "  -o file     WAV output, 16-bit mono at 22050 Hz\n"
          "  -v          print every word written to the chip, with its time\n"
          "  -q          report only, write nothing\n", stderr);
}

int main(int argc, char **argv)
{
    const char *out = NULL;
    const char *pokes = NULL;
    int quiet_file = 0, verbose = 0;
    pp2_sc_mode_t mode = PP2_SC_TEXT;
    int infl = 0;
    int i = 1;

    for (; i < argc; i++) {
        if (!strcmp(argv[i], "-o") && i + 1 < argc)      out = argv[++i];
        else if (!strcmp(argv[i], "-p") && i + 1 < argc) pokes = argv[++i];
        else if (!strcmp(argv[i], "-i") && i + 1 < argc) infl = atoi(argv[++i]) & 3;
        else if (!strcmp(argv[i], "-q"))                 quiet_file = 1;
        else if (!strcmp(argv[i], "-v"))                 verbose = 1;
        else if (!strcmp(argv[i], "-P"))                 mode = PP2_SC_PHONEME;
        else if (!strcmp(argv[i], "-T"))                 mode = PP2_SC_TEXT;
        else if (!strcmp(argv[i], "-h"))                 { usage(); return 0; }
        else break;
    }

    if (verbose) pp2_sc_trace = trace;
    pp2_sc_init();
    pp2_sc_set_mode(mode);
    pp2_sc_set_inflection((uint8_t)infl);
    pp2_sc_input_t in;
    memset(&in, 0, sizeof in);

    if (pokes) {
        const char *p = pokes;
        while (*p) {
            char *end = NULL;
            long v = strtol(p, &end, 10);
            if (end == p) break;
            if (v < 0 || v > 255) {
                fprintf(stderr, "pp2_render: %ld is not a byte\n", v);
                return 1;
            }
            pp2_sc_feed(&in, (uint8_t)v);
            pp2_sc_service();   /* no second core here: stand in for it */
            p = (*end == ',') ? end + 1 : end;
        }
    } else {
        if (i >= argc) { usage(); return 1; }
        for (int a = i; a < argc; a++) {
            for (const char *c = argv[a]; *c; c++) pp2_sc_feed(&in, (uint8_t)*c);
            if (a + 1 < argc) pp2_sc_feed(&in, (uint8_t)' ');
        }
        pp2_sc_feed(&in, (uint8_t)'\r');   /* the POKE SP,13 a line ends on */
    }

    FILE *f = NULL;
    if (!quiet_file) {
        if (!out) out = "pp2.wav";
        f = fopen(out, "wb");
        if (!f) { perror(out); return 1; }
        wav_header(f, OUT_RATE, 0u);
    }

    pp2_rs_t rs = {0};
    const uint32_t inc = PP2_RS_INC(PP2_SC_SAMPLE_RATE, OUT_RATE);
    uint32_t written = 0u, tail = 0u;
    int32_t peak = 0;
    for (;;) {
        if (written % 128u == 0u) pp2_sc_service();   /* once a buffer, as on the card */
        const int done = pp2_sc_idle();
        if (done && ++tail > TAIL_SAMPLES) break;
        if (!done) tail = 0u;

        const int16_t s = PP2_RS_NEXT(&rs, inc, pp2_sc_sample());
        if (s > peak) peak = s;
        if (-s > peak) peak = -s;
        if (f) { fputc((uint8_t)(s & 0xff), f); fputc((uint8_t)((s >> 8) & 0xff), f); }
        if (++written > OUT_RATE * 600u) {
            fprintf(stderr, "pp2_render: runaway, stopping\n");
            break;
        }
    }

    if (f) {
        fseek(f, 0, SEEK_SET);
        wav_header(f, OUT_RATE, written);
        fclose(f);
    }

    printf("words=%u rejected=%u dropped=%u holds=%u  samples=%u  %.3f s  peak=%d\n",
           (unsigned)pp2_sc_spoken(), (unsigned)pp2_sc_rejected(),
           (unsigned)pp2_sc_dropped(), (unsigned)pp2_sc_holds(), (unsigned)written,
           (double)written / (double)OUT_RATE, (int)peak);
    if (!quiet_file) printf("wrote %s\n", out);
    return pp2_sc_rejected() ? 2 : 0;
}
