/* English text to Votrax SC-01 phoneme codes (0..63).
   SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef TEXT_SC01_H
#define TEXT_SC01_H

#include <stdint.h>
#include <stddef.h>

/* Returns the number of codes written; never writes more than cap. */
size_t text_to_sc01(const char *text, uint8_t *out, size_t cap);

#endif
