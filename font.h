#ifndef LOCALE_FONT_H
#define LOCALE_FONT_H

#include "tg.h"
#include "got.h"

/* Loads the mod's TrueType font (font.c): it draws Latin and Cyrillic while EwGetLanguage() is
 * ew_lang, and in other languages only letters DJI's fonts lack. 0 = loaded. */
int font_init(const tg_host *host, int (*get_language)(void), int ew_lang);

/* libewrte's slots for the font hooks, filled by font_init; locale.c patches them. */
got_slot *font_slots(void);

#endif
