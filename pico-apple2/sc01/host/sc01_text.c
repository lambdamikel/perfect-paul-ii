/* sc01_text "ENGLISH TEXT" -- print the SC-01 phoneme names the text mode
   makes of the text, which phoneme mode takes back as they are:

     ./pp2_render -P -o out.wav "$(./sc01_text "HELLO WORLD")"

   SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include <string.h>
#include "../text_sc01.h"

static const char *const names[64] = {   /* the data sheet's, as sc01.c has them */
    "EH3","EH2","EH1","PA0","DT","A2","A1","ZH","AH2","I3","I2","I1","M","N","B","V",
    "CH","SH","Z","AW1","NG","AH1","OO1","OO","L","K","J","H","G","F","D","S",
    "A","AY","Y1","UH3","AH","P","O","I","U","Y","T","R","E","W","AE","AE1",
    "AW2","UH2","UH1","UH","O2","O1","IU","U1","THV","TH","ER","EH","E1","AW","PA1","STOP"
};

int main(int argc, char **argv)
{
    char text[2048] = "";
    for (int i = 1; i < argc; ++i) {
        if (i > 1) strncat(text, " ", sizeof text - strlen(text) - 1);
        strncat(text, argv[i], sizeof text - strlen(text) - 1);
    }
    uint8_t codes[4096];
    const size_t n = text_to_sc01(text, codes, sizeof codes);
    for (size_t i = 0; i < n; ++i) printf("%s%s", i ? " " : "", names[codes[i] & 63]);
    printf("\n");
    return 0;
}
