/* The SC-01 firmware's byte protocol, checked against what reaches the chip.
   SPDX-License-Identifier: GPL-3.0-or-later

   Each case feeds bytes the way the slot does, runs the chip until it goes
   quiet, and compares every word written to it -- the card's own STOPs
   included -- with what the protocol in pp2_sc01.h promises. The last case
   speaks twice with an idle in between: the SP0256 firmware's core once
   deadlocked on its second utterance, and only a test that waits for idle
   and speaks again can see that. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "pp2_sc01.h"

#define MAXW 512
static uint8_t  got[MAXW];
static uint32_t at[MAXW];
static int      ngot;

static void trace(uint8_t word, uint32_t sample)
{
    if (ngot < MAXW) { got[ngot] = word; at[ngot] = sample; }
    ++ngot;
}

static pp2_sc_input_t in;

static void reset(void)
{
    pp2_sc_trace = trace;
    pp2_sc_init();
    pp2_sc_set_mode(PP2_SC_TEXT);
    pp2_sc_set_inflection(0);
    memset(&in, 0, sizeof in);
    ngot = 0;
}

static void feed(const uint8_t *b, size_t n)
{
    for (size_t i = 0; i < n; ++i) { pp2_sc_feed(&in, b[i]); pp2_sc_service(); }
}
static void feeds(const char *s) { feed((const uint8_t *)s, strlen(s)); }

/* Run until idle; returns the number of 40 kHz samples, or 0 if stuck. */
static uint32_t run(uint32_t limit)
{
    for (uint32_t n = 1; n < limit; ++n) {
        if (n % 232u == 0u) pp2_sc_service();   /* about one card buffer */
        (void)pp2_sc_sample();
        if (pp2_sc_idle()) return n;
    }
    return 0;
}

static int fails;

static void expect(const char *what, const uint8_t *want, int nwant)
{
    int ok = (ngot == nwant) && !memcmp(got, want, (size_t)nwant);
    printf("%-44s %s\n", what, ok ? "ok" : "FAIL");
    if (!ok) {
        ++fails;
        printf("    want:"); for (int i = 0; i < nwant; ++i) printf(" %s:%u", pp2_sc_name(want[i]), want[i] >> 6);
        printf("\n    got: "); for (int i = 0; i < ngot && i < MAXW; ++i) printf(" %s:%u", pp2_sc_name(got[i]), got[i] >> 6);
        printf("\n");
    }
}

static void check(const char *what, int ok)
{
    printf("%-44s %s\n", what, ok ? "ok" : "FAIL");
    if (!ok) ++fails;
}

#define W(code, infl) ((uint8_t)((code) | ((infl) << 6)))
enum { H = 0x1b, EH1 = 0x02, L = 0x18, O = 0x26, U1 = 0x37, PA0 = 0x03,
       PA1 = 0x3e, STOP = 0x3f, CH = 0x10 };

int main(void)
{
    const uint32_t LONG = 40000u * 30u;

    reset();
    feeds("\xb1" "H EH1 L O U1 PA1\r");
    run(LONG);
    { const uint8_t w[] = { H, EH1, L, O, U1, PA1 };
      expect("phoneme mode, names", w, 6); }

    reset();
    feeds("\xb1" "27 2,24;38 55 62\r");
    run(LONG);
    { const uint8_t w[] = { H, EH1, L, O, U1, PA1 };
      expect("phoneme mode, numbers and separators", w, 6); }

    reset();
    feeds("\xb1" "h eh1 l:3 o:2 u1:1 pa1\r");
    run(LONG);
    { const uint8_t w[] = { H, EH1, W(L, 3), W(O, 2), W(U1, 1), PA1 };
      expect("lower case, :n inflection", w, 6); }

    reset();
    feeds("\xb6" "\xb1" "H EH1:0 L\r");
    run(LONG);
    { const uint8_t w[] = { W(H, 2), EH1, W(L, 2), W(STOP, 2) };
      expect("$B6 sets inflection 2 for a line", w, 4); }

    reset();
    { const uint8_t b[] = { 0xb5, 0xc0 + H, 0xc0 + EH1, 0xb4, 0xc0 + PA1 };
      feed(b, sizeof b); }
    run(LONG);
    { const uint8_t w[] = { W(H, 1), W(EH1, 1), PA1 };
      expect("raw $C0+, inflection per byte", w, 3); }

    reset();
    { const uint8_t b[] = { 0xb2, 0x90, 0xb2, 0x03, 0xb2, 0xff };
      feed(b, sizeof b); }
    run(LONG);
    { const uint8_t w[] = { 0x90, 0x03, 0xff };
      expect("$B2: next byte raw, even a stop byte", w, 3);
      check("  ... and it was not taken as a stop", got[0] == W(CH, 2)); }

    /* EH1 then PA0: the gap between the two writes is EH1's own length,
       which the hold below is measured against. */
    uint32_t eh1_len = 0;
    reset();
    feed((const uint8_t[]){ 0xc0 + EH1, 0xc0 + PA0 }, 2);
    run(LONG);
    { const uint8_t w[] = { EH1, PA0 };
      expect("a pause at the end: no STOP added", w, 2);
      check("  ... no hold counted", pp2_sc_holds() == 0u);
      if (ngot == 2) eh1_len = at[1] - at[0]; }

    reset();
    feed((const uint8_t[]){ 0xc0 + EH1 }, 1);
    {
        const uint32_t n = run(LONG);
        const uint8_t w[] = { EH1, STOP };
        expect("no pause at the end: the card adds STOP", w, 2);
        check("  ... one hold counted", pp2_sc_holds() == 1u);
        /* EH1 runs its length, then is held for exactly PP2_SC_HOLD_MS. */
        const uint32_t gap = (ngot == 2) ? at[1] - at[0] : 0u;
        printf("    EH1 %u samples, then STOP after %u: held %u = %.1f ms\n",
               eh1_len, gap, gap - eh1_len,
               (gap - eh1_len) * 1000.0 / PP2_SC_SAMPLE_RATE);
        check("  ... held PP2_SC_HOLD_MS past A/R",
              n > 0 && eh1_len > 0 &&
              gap - eh1_len >= 40u * PP2_SC_HOLD_MS &&
              gap - eh1_len <= 40u * PP2_SC_HOLD_MS + 2u);
    }

    reset();
    feeds("\xb1" "H EH1 L O U1 O U1 O U1 O U1 O U1 PA1\r");
    for (int k = 0; k < 40000 / 10; ++k) (void)pp2_sc_sample();   /* 100 ms in */
    feed((const uint8_t[]){ 0x90 }, 1);
    run(LONG);
    check("stop byte: STOP written at once", ngot >= 2 && got[ngot - 1] == STOP);
    check("  ... and the stage is empty", pp2_sc_staged() == 0u);
    check("  ... and nothing after it", ngot < 8);

    reset();
    feeds("\xb1" "H EH1 L O XX U1 ZZZZZ PA1\r");
    run(LONG);
    { const uint8_t w[] = { H, EH1, L, O, U1, PA1 };
      expect("unknown tokens are skipped", w, 6);
      check("  ... and counted", pp2_sc_rejected() == 2u); }

    reset();
    feeds("\xb1" "H EH1 LX\b O U1 PA1\r");
    run(LONG);
    { const uint8_t w[] = { H, EH1, L, O, U1, PA1 };
      expect("backspace", w, 6); }

    reset();
    feeds("HELLO.\r");
    run(LONG);
    check("text mode: HELLO. says something", ngot > 3);
    check("  ... ends on a pause, so no hold", ngot > 0 && got[ngot - 1] == PA1
                                               && pp2_sc_holds() == 0u);
    check("  ... starts with H", ngot > 0 && got[0] == H);

    reset();
    feeds("\xb7" "HELLO.\r");
    run(LONG);
    {
        int all3 = ngot > 0;
        for (int k = 0; k < ngot && k < MAXW; ++k) all3 &= (got[k] >> 6) == 3;
        check("text mode at inflection 3", all3);
    }

    reset();
    feeds("\xb1" "H EH1 L O U1 PA1\r");
    const uint32_t first = run(LONG);
    const int n1 = ngot;
    feeds("H EH1 L O U1 PA1\r");
    const uint32_t second = run(LONG);
    check("second utterance after idle", first > 0 && second > 0 && ngot == 2 * n1);

    printf("%s\n", fails ? "FAILED" : "all passed");
    return fails ? 1 : 0;
}
