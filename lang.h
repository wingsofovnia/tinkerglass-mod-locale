#ifndef LOCALE_LANG_H
#define LOCALE_LANG_H

#include "tg.h"

#define LANG_MAX 8

typedef struct {
    const void *variant; /* the DuStrings* XVariant in libew_gls.so */
    const char *text;    /* UTF-8 */
} lang_entry;

typedef struct {
    char code[16];       /* the file name without .tsv */
    const char *name;    /* _name: the row in DJI's language list */
    lang_entry *entries; /* sorted by variant */
    int count;
} lang;

/* Loads every <dir>/<code>.tsv, sorted by file name (lang.c). Returns the number loaded. */
int lang_load_all(const tg_host *host, const char *dir, lang *out, int max);

/* The translation of a variant, or NULL. */
const char *lang_find(const lang *l, const void *variant);

#endif
