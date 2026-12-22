/*
 * dump — writes the English text of every translatable UI string to <data>/strings.tsv, the format
 * of lang/<code>.tsv, for translators.
 *
 * The mod's menu entry runs dump_button.c, which creates <data>/dump-request; tinkerglass
 * reports the change (tg_mod_changed), and the dump runs on the UI thread, as EW requires.
 * It reads each string's default entry (LangId 0, English) directly, so the UI's language does
 * not change. Strings: every DuStrings* object of 24 B in libew_gls.so's dynamic symbol table
 * (docs/ew-strings.md).
 */
#include <link.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "dump.h"
#include "tg_sym.h"

#define REQUEST "dump-request"
#define OUTPUT "strings.tsv"
#define RESULT "dump-result" /* one line for dump_button.c: "ok <written> <total>" or the error */
#define MAX_STRINGS 8192

typedef struct {
    const char *name;
    const void *variant;
} entry;

typedef struct {   /* XVariantOfString: 24 B per language */
    uint64_t lang;
    const void *block; /* &block is an XStringRes */
    uint64_t offset;
} variant_of_string;

typedef struct {   /* XVariant */
    const variant_of_string *content;
    uint64_t count; /* the runtime reads only the low 32 bits */
    const void *sub;
} variant;

static const tg_host *H;
static const tg_display_api *g_display;
static void *(*ew_load_string)(const void *res);
static int (*ew_string_to_utf8)(void *str, char *buf, int size);
static char g_dir[256];
static entry g_entries[MAX_STRINGS];
static int g_n;

static int by_name(const void *a, const void *b) { return strcmp(((const entry *)a)->name, ((const entry *)b)->name); }

/* Collects the DuStrings* objects of libew_gls.so: the count from DT_HASH or DT_GNU_HASH. */
static int collect(struct dl_phdr_info *info, size_t size, void *data) {
    (void)size;
    (void)data;
    const char *path = info->dlpi_name, *base = path ? strrchr(path, '/') : NULL;
    base = base ? base + 1 : path;
    if (!base || strcmp(base, "libew_gls.so")) return 0;
    uintptr_t b = (uintptr_t)info->dlpi_addr;
    const ElfW(Dyn) *dyn = NULL;
    for (int i = 0; i < info->dlpi_phnum; i++)
        if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) dyn = (const ElfW(Dyn) *)(b + info->dlpi_phdr[i].p_vaddr);
    if (!dyn) return 1;
    const ElfW(Sym) *symtab = NULL;
    const char *strtab = NULL;
    const uint32_t *hash = NULL, *gnu = NULL;
    for (const ElfW(Dyn) *d = dyn; d->d_tag != DT_NULL; d++) {
        uintptr_t v = (uintptr_t)d->d_un.d_ptr;
        if (v && v < b) v += b; /* bionic: base-relative */
        if (d->d_tag == DT_SYMTAB) symtab = (const ElfW(Sym) *)v;
        else if (d->d_tag == DT_STRTAB) strtab = (const char *)v;
        else if (d->d_tag == DT_HASH) hash = (const uint32_t *)v;
        else if (d->d_tag == DT_GNU_HASH) gnu = (const uint32_t *)v;
    }
    if (!symtab || !strtab) return 1;
    uint32_t n = hash ? hash[1] : 0;
    if (!n && gnu) { /* the highest symbol index in any chain, + 1 */
        uint32_t nb = gnu[0], first = gnu[1], words = gnu[2], top = 0;
        const uint32_t *buckets = gnu + 4 + words * 2, *chains = buckets + nb;
        for (uint32_t i = 0; i < nb; i++)
            if (buckets[i] > top) top = buckets[i];
        if (top >= first) {
            while (!(chains[top - first] & 1)) top++;
            n = top + 1;
        }
    }
    g_n = 0;
    for (uint32_t i = 0; i < n && g_n < MAX_STRINGS; i++) {
        const ElfW(Sym) *s = &symtab[i];
        const char *name = strtab + s->st_name;
        if (ELF64_ST_TYPE(s->st_info) == STT_OBJECT && s->st_size == 24 && !strncmp(name, "DuStrings", 9))
            g_entries[g_n++] = (entry){ name, (const void *)(b + s->st_value) };
    }
    qsort(g_entries, (size_t)g_n, sizeof *g_entries, by_name);
    return 1;
}

/* text with \n, \t and \ escaped, as in the language files */
static void put_escaped(FILE *f, const char *s) {
    for (; *s; s++) {
        if (*s == '\n') fputs("\\n", f);
        else if (*s == '\t') fputs("\\t", f);
        else if (*s == '\\') fputs("\\\\", f);
        else fputc(*s, f);
    }
}

/* Written whole (a temporary file renamed over it): dump_button.c reads it as soon as it exists. */
static void result(const char *fmt, int a, int b) {
    char tmp[300], path[300];
    snprintf(tmp, sizeof tmp, "%s/" RESULT ".tmp", g_dir);
    snprintf(path, sizeof path, "%s/" RESULT, g_dir);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fprintf(f, fmt, a, b);
    fputc('\n', f);
    if (fclose(f) == 0) rename(tmp, path);
}

static void run(void *arg) {
    (void)arg;
    char tmp[300], out[300];
    snprintf(tmp, sizeof tmp, "%s/" OUTPUT ".tmp", g_dir);
    snprintf(out, sizeof out, "%s/" OUTPUT, g_dir);
    if (!g_n) dl_iterate_phdr(collect, NULL);
    if (!g_n) { /* keep the last good strings.tsv */
        TG_LOG(H, TG_ERROR, "dump: no UI strings found in libew_gls.so");
        result("No UI strings found.", 0, 0);
        return;
    }
    FILE *f = fopen(tmp, "w");
    if (!f) {
        TG_LOG(H, TG_ERROR, "dump: cannot write %s", tmp);
        result("Cannot write strings.tsv.", 0, 0);
        return;
    }
    int ok = 0;
    char buf[4096];
    for (int i = 0; i < g_n; i++) {
        const variant *v = g_entries[i].variant;
        const variant_of_string *def = NULL;
        for (uint32_t k = 0; k < (uint32_t)v->count; k++)
            if ((uint32_t)v->content[k].lang == 0) def = &v->content[k];
        if (!def) continue;
        void *str = ew_load_string(&def->block);
        int len = str ? ew_string_to_utf8(str, buf, sizeof buf - 1) : -1;
        if (len < 0) continue;
        buf[len] = '\0';
        fprintf(f, "%s\t", g_entries[i].name);
        put_escaped(f, buf);
        fputc('\n', f);
        ok++;
    }
    if (!ok) { /* keep the last good strings.tsv */
        fclose(f);
        unlink(tmp);
        TG_LOG(H, TG_ERROR, "dump: none of %d strings could be read", g_n);
        result("No UI strings could be read.", 0, 0);
        return;
    }
    if (fclose(f) || rename(tmp, out)) {
        TG_LOG(H, TG_ERROR, "dump: cannot write %s", out);
        result("Cannot write strings.tsv.", 0, 0);
        return;
    }
    TG_LOG(H, TG_INFO, "dump: %d of %d strings to %s", ok, g_n, out);
    result("ok %d %d", ok, g_n);
}

void dump_init(const tg_host *host) {
    H = host;
    g_display = H->service_get(TG_SERVICE_DISPLAY, 2);
    ew_load_string = (void *(*)(const void *))tg_sym_lookup("EwLoadString", NULL, 0);
    ew_string_to_utf8 = (int (*)(void *, char *, int))tg_sym_lookup("EwStringToUtf8", NULL, 0);
    if (!g_display || !ew_load_string || !ew_string_to_utf8 || H->path(TG_PATH_KIND_DATA, NULL, g_dir, sizeof g_dir) <= 0)
        *g_dir = '\0';
}

void dump_changed(void) {
    char req[300];
    if (!*g_dir) return;
    snprintf(req, sizeof req, "%s/" REQUEST, g_dir);
    if (unlink(req)) return; /* no request: another change in the folder */
    if (g_display->ui_post(run, NULL) < 0) {
        TG_LOG(H, TG_WARN, "dump: UI busy, press again");
        result("The UI was busy. Press again.", 0, 0);
    }
}
