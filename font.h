#ifndef LOCALE_FONT_H
#define LOCALE_FONT_H

#include "tg.h"

/* Serves the added language's letters from the mod's TrueType font while EwGetLanguage() is
 * ew_lang (font.c). 0 = installed. */
int font_init(const tg_host *host, int (*get_language)(void), int ew_lang);

#endif
