#ifndef LOCALE_DUMP_H
#define LOCALE_DUMP_H

#include "tg.h"

/* The string dump for translators (dump.c). */
void dump_init(const tg_host *host);

/* From tg_mod_changed(TG_CHANGED_DATA): runs a requested dump on the UI thread. */
void dump_changed(void);

#endif
