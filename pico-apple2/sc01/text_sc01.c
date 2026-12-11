/* English text to Votrax SC-01 phonemes: stage 2 for the SC-01.
   SPDX-License-Identifier: GPL-3.0-or-later

   Stage 1 is the SP0256 firmware's own: ../sp0256/nrl.c turns text into
   ARPAbet with the NRL Report 7948 rules and its measured respellings. This
   file only replaces stage 2, ARPAbet to chip codes, for the SC-01's 64
   phonemes instead of the SP0256-AL2's allophones.

   What the SC-01 needs differs from the AL2 in two ways.

   * Its plosives carry their own closure (the ROM's closure bit), so no
     pause goes in front of them, as the AL2 needs.
   * Most of its vowels come in several lengths of the same sound -- I, I1,
     I2, I3 run 185, 121, 80 and 55 ms. The rules mark no stress, so length
     comes from a proxy: the only vowel of a word gets the long variant,
     the vowels of a longer word the shorter one. Diphthongs are built from
     two phonemes, as Votrax's own examples build them (O1 U1 for "cold").

   First cut, 2026-12-11: chosen from the data sheet's example words, not yet
   tuned by ear. */
#include "text_sc01.h"
#include "../sp0256/nrl.h"
#include <string.h>

enum {
  P_IY, P_IH, P_EY, P_EH, P_AE, P_AA, P_AO, P_OW, P_UH, P_UW, P_ER, P_AX,
  P_AH, P_AY, P_AW, P_OY,
  P_p, P_b, P_t, P_d, P_k, P_g, P_f, P_v, P_TH, P_DH, P_s, P_z, P_SH, P_ZH,
  P_h, P_m, P_n, P_NG, P_l, P_w, P_y, P_r, P_CH, P_j, P_WH,
  P_BOUND, P_NONE
};

static const char *const phon_name[] = {   /* as nrl.c spells them */
  "IY","IH","EY","EH","AE","AA","AO","OW","UH","UW","ER","AX",
  "AH","AY","AW","OY",
  "p","b","t","d","k","g","f","v","TH","DH","s","z","SH","ZH",
  "h","m","n","NG","l","w","y","r","CH","j","WH",
  "_"
};

/* SC-01 codes, by the data sheet's numbering. */
enum {
  V_EH3=0x00, V_EH2=0x01, V_EH1=0x02, V_PA0=0x03, V_DT=0x04, V_A2=0x05,
  V_A1=0x06, V_ZH=0x07, V_AH2=0x08, V_I3=0x09, V_I2=0x0A, V_I1=0x0B,
  V_M=0x0C, V_N=0x0D, V_B=0x0E, V_V=0x0F, V_CH=0x10, V_SH=0x11, V_Z=0x12,
  V_AW1=0x13, V_NG=0x14, V_AH1=0x15, V_OO1=0x16, V_OO=0x17, V_L=0x18,
  V_K=0x19, V_J=0x1A, V_H=0x1B, V_G=0x1C, V_F=0x1D, V_D=0x1E, V_S=0x1F,
  V_A=0x20, V_AY=0x21, V_Y1=0x22, V_UH3=0x23, V_AH=0x24, V_P=0x25, V_O=0x26,
  V_I=0x27, V_U=0x28, V_Y=0x29, V_T=0x2A, V_R=0x2B, V_E=0x2C, V_W=0x2D,
  V_AE=0x2E, V_AE1=0x2F, V_AW2=0x30, V_UH2=0x31, V_UH1=0x32, V_UH=0x33,
  V_O2=0x34, V_O1=0x35, V_IU=0x36, V_U1=0x37, V_THV=0x38, V_TH=0x39,
  V_ER=0x3A, V_EH=0x3B, V_E1=0x3C, V_AW=0x3D, V_PA1=0x3E, V_STOP=0x3F
};

/* Each ARPAbet vowel as up to two SC-01 phonemes, long and short. */
static const uint8_t vowel_long[16][2] = {
  [P_IY] = {V_E,   0},      [P_IH] = {V_I1,  0},
  [P_EY] = {V_A,   V_AY},   [P_EH] = {V_EH1, 0},
  [P_AE] = {V_AE,  0},      [P_AA] = {V_AH1, 0},
  [P_AO] = {V_AW1, 0},      [P_OW] = {V_O1,  V_U1},
  [P_UH] = {V_OO1, 0},      [P_UW] = {V_U,   0},
  [P_ER] = {V_ER,  0},      [P_AX] = {V_UH2, 0},
  [P_AH] = {V_UH1, 0},      [P_AY] = {V_AH1, V_Y},
  [P_AW] = {V_AH1, V_U1},   [P_OY] = {V_O1,  V_Y},
};
static const uint8_t vowel_short[16][2] = {
  [P_IY] = {V_E1,  0},      [P_IH] = {V_I2,  0},
  [P_EY] = {V_A1,  V_AY},   [P_EH] = {V_EH2, 0},
  [P_AE] = {V_AE1, 0},      [P_AA] = {V_AH2, 0},
  [P_AO] = {V_AW2, 0},      [P_OW] = {V_O2,  V_U1},
  [P_UH] = {V_OO1, 0},      [P_UW] = {V_U1,  0},
  [P_ER] = {V_ER,  0},      [P_AX] = {V_UH2, 0},
  [P_AH] = {V_UH2, 0},      [P_AY] = {V_AH2, V_Y},
  [P_AW] = {V_AH2, V_U1},   [P_OY] = {V_O2,  V_Y},
};

static int phon_lookup(const char *tok, size_t n)
{
    for (int i = 0; i <= P_BOUND; ++i)
        if (strlen(phon_name[i]) == n && !strncmp(phon_name[i], tok, n)) return i;
    return P_NONE;
}

static int is_vowel_phon(int p) { return p >= P_IY && p <= P_OY; }

#define WORK_MAX 960
static char arpa[WORK_MAX * 3];
static int  ph[WORK_MAX];

size_t text_to_sc01(const char *text, uint8_t *out, size_t cap)
{
    nrl_text_to_arpa(text, arpa, sizeof arpa);

    int n = 0;
    const char *p = arpa;
    while (*p != '\0' && n < WORK_MAX) {
        while (*p == ' ') ++p;
        if (*p == '\0') break;
        const char *s = p;
        while (*p != '\0' && *p != ' ') ++p;
        const int id = phon_lookup(s, (size_t)(p - s));
        if (id != P_NONE) ph[n++] = id;
    }

    /* As in nrl.c: a respelling's doubled consonant (BIZZY) is said once,
       and ". " collapses into one boundary. */
    {
        int w = 0;
        for (int i = 0; i < n; ++i) {
            if (w > 0 && ph[i] == ph[w-1] && !is_vowel_phon(ph[i])) continue;
            ph[w++] = ph[i];
        }
        n = w;
    }

    size_t o = 0u;
    #define PUT(c) do { if (o < cap) out[o] = (uint8_t)(c); ++o; } while (0)

    int vowels_in_word = 0;
    for (int i = 0; i < n; ++i) {
        const int cur  = ph[i];
        const int prev = (i > 0)     ? ph[i-1] : P_BOUND;
        const int next = (i + 1 < n) ? ph[i+1] : P_BOUND;
        const int initial = (prev == P_BOUND);

        if (initial || i == 0) {           /* count this word's vowels */
            vowels_in_word = 0;
            for (int k = i; k < n && ph[k] != P_BOUND; ++k)
                if (is_vowel_phon(ph[k])) ++vowels_in_word;
        }

        if (cur == P_BOUND) { PUT(V_PA0); continue; }

        if (is_vowel_phon(cur)) {
            /* "fOr", "abOArd": the data sheet's own O before r. */
            if ((cur == P_AO || cur == P_OW) && next == P_r) {
                PUT(vowels_in_word == 1 ? V_O1 : V_O2);
                continue;
            }
            const uint8_t *v = (vowels_in_word == 1) ? vowel_long[cur] : vowel_short[cur];
            PUT(v[0]);
            if (v[1]) PUT(v[1]);
            continue;
        }

        switch (cur) {
        case P_p:  PUT(V_P); break;
        case P_b:  PUT(V_B); break;
        /* DT is the data sheet's flap, "buTTer": a t between two vowels. */
        case P_t:  PUT(is_vowel_phon(prev) && is_vowel_phon(next) ? V_DT : V_T); break;
        case P_d:  PUT(V_D); break;
        case P_k:  PUT(V_K); break;
        case P_g:  PUT(V_G); break;
        case P_f:  PUT(V_F); break;
        case P_v:  PUT(V_V); break;
        case P_TH: PUT(V_TH); break;
        case P_DH: PUT(V_THV); break;
        case P_s:  PUT(V_S); break;
        case P_z:  PUT(V_Z); break;
        case P_SH: PUT(V_SH); break;
        case P_ZH: PUT(V_ZH); break;
        case P_h:  PUT(V_H); break;
        case P_m:  PUT(V_M); break;
        case P_n:  PUT(V_N); break;
        case P_NG: PUT(V_NG); break;
        case P_l:  PUT(V_L); break;
        case P_w:  PUT(V_W); break;
        case P_WH: PUT(V_H); PUT(V_W); break;
        case P_y:  PUT(V_Y1); break;
        case P_r:  PUT(V_R); break;
        /* The affricates get their stop in front, unless the spelling
           already gave them one: WATCH and JUDGE end t-CH and d-j. */
        case P_CH: if (prev != P_t) PUT(V_T); PUT(V_CH); break;
        case P_j:  if (prev != P_d) PUT(V_D); PUT(V_J); break;
        default: break;
        }
    }

    PUT(V_PA1);   /* let the last sound finish before the queue goes idle */
    #undef PUT
    return (o <= cap) ? o : cap;
}
