/*
 * lang — the translation files: lang/<code>.tsv, installed as assets/<code>.tsv.
 *
 * Plain TSV, one record per line: <key>\t<text>. `\n`, `\t` and `\\` in the text are escapes
 * (the format the mod's dump writes, dump.c). Lines without a tab, such as empty ones, are ignored. Keys:
 *   DuStrings<Name>  a string, by its symbol in libew_gls.so; a symbol this build lacks is skipped
 *   _name            the language's name in DJI's language list (required)
 *   _<other>         other metadata, ignored
 */
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "lang.h"

static const tg_host *H;

static char *read_text(const char *path) {
    struct stat st;
    if (stat(path, &st) || st.st_size <= 0) return NULL;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return NULL;
    char *buf = malloc((size_t)st.st_size + 1);
    size_t got = 0;
    while (buf && got < (size_t)st.st_size) {
        ssize_t n = read(fd, buf + got, (size_t)st.st_size - got);
        if (n <= 0) break;
        got += (size_t)n;
    }
    close(fd);
    if (!buf || got != (size_t)st.st_size) {
        free(buf);
        return NULL;
    }
    buf[got] = '\0';
    return buf;
}

/* In place: \n \t \\ to their characters. */
static void unescape(char *s) {
    char *w = s;
    for (char *r = s; *r; r++) {
        if (*r == '\\' && r[1]) {
            r++;
            *w++ = *r == 'n' ? '\n' : *r == 't' ? '\t' : *r;
        } else {
            *w++ = *r;
        }
    }
    *w = '\0';
}

static int by_variant(const void *a, const void *b) {
    const lang_entry *x = a, *y = b;
    return (x->variant > y->variant) - (x->variant < y->variant);
}

/* Parses one file into l; the buffer is kept for the life of the UI (the texts point into it). */
static int load(const char *path, lang *l) {
    char *buf = read_text(path);
    if (!buf) return -1;
    int lines = 0, skipped = 0;
    for (char *p = buf; *p; p++) lines += *p == '\n';
    l->entries = malloc(sizeof *l->entries * (size_t)(lines + 1));
    if (!l->entries) {
        free(buf);
        return -1;
    }
    char *p = buf;
    if (!strncmp(p, "\xEF\xBB\xBF", 3)) p += 3; /* UTF-8 BOM */
    while (*p) {
        char *line = p, *nl = strchr(p, '\n');
        p = nl ? nl + 1 : p + strlen(p);
        if (nl) *nl = '\0';
        size_t len = strlen(line);
        if (len && line[len - 1] == '\r') line[len - 1] = '\0';
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        *tab = '\0';
        char *text = tab + 1;
        unescape(text);
        if (!strcmp(line, "_name")) {
            l->name = text;
        } else if (line[0] != '_' && *text) {
            /* Not tg_sym_lookup: it takes about 50 ms per symbol this build lacks. */
            const void *v = dlsym(RTLD_DEFAULT, line);
            if (v) l->entries[l->count++] = (lang_entry){ v, text };
            else skipped++;
        }
    }
    if (!l->name || !*l->name) {
        TG_LOG(H, TG_WARN, "%s: no or empty _name; skipped", path);
        free(l->entries);
        free(buf);
        return -1;
    }
    qsort(l->entries, (size_t)l->count, sizeof *l->entries, by_variant);
    TG_LOG(H, TG_INFO, "%s (%s): %d strings, %d not in this build", l->code, l->name, l->count, skipped);
    return 0;
}

static int by_name(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

int lang_load_all(const tg_host *host, const char *dir, lang *out, int max) {
    H = host;
    DIR *d = opendir(dir);
    if (!d) return 0;
    char *names[64]; /* every .tsv, then sorted: the rows follow the file names */
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        size_t len = strlen(e->d_name);
        if (len <= 4 || len - 4 >= sizeof out->code || strcmp(e->d_name + len - 4, ".tsv")) continue;
        if (n == (int)(sizeof names / sizeof names[0])) break;
        if ((names[n] = strdup(e->d_name))) n++;
    }
    closedir(d);
    qsort(names, (size_t)n, sizeof *names, by_name);
    int loaded = 0;
    for (int i = 0; i < n; i++) {
        if (loaded < max) {
            lang *l = &out[loaded];
            char path[512];
            snprintf(path, sizeof path, "%s/%s", dir, names[i]);
            memset(l, 0, sizeof *l);
            memcpy(l->code, names[i], strlen(names[i]) - 4);
            if (load(path, l) == 0) loaded++;
        } else {
            TG_LOG(H, TG_WARN, "%s: more than %d languages; skipped", names[i], max);
        }
        free(names[i]);
    }
    return loaded;
}

const char *lang_find(const lang *l, const void *variant) {
    lang_entry key = { variant, NULL };
    const lang_entry *hit = bsearch(&key, l->entries, (size_t)l->count, sizeof key, by_variant);
    return hit ? hit->text : NULL;
}
