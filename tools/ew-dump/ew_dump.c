/*
 * ew_dump.c — EW UI string dumper for DJI goggles
 *
 * LD_PRELOAD module for dji_glasses. Finds all DuStrings* symbols in
 * libew_gls.so at runtime (no address list needed), decodes every
 * multi-language UI string via EwGetVariantOfString, and writes the results
 * to OUT_DIR. dump.sh builds and runs it.
 *
 * Build (NDK r25+, API 28; dump.sh does this):
 *   clang --target=aarch64-linux-android28 -shared -fPIC -O2 -o ew_dump.so ew_dump.c -ldl
 *
 * API 28 is required. API 29+ emits R_AARCH64_TLSDESC that bionic on these
 * devices cannot resolve, causing SIGSEGV on first __thread access.
 *
 * Output (device.txt is written last):
 *   OUT_DIR/strings.tsv    — <symbol_name>\t<utf8_text>, sorted by name; plain TSV, the
 *                            format of the mod's lang files. Failed strings are left out
 *                            (counted in device.txt).
 *   OUT_DIR/device.txt     — model, firmware, EW language, base, counts
 */

#define OUT_DIR "/data/dji/ew_dump"

#include <dlfcn.h>
#include <elf.h>
#include <link.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <setjmp.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <sys/utsname.h>

typedef void *(*fn_load_string_t)(const void *res);
typedef void *(*fn_get_variant_t)(const void *variant);
typedef int   (*fn_string_to_utf8_t)(void *str, char *buf, int buflen);
typedef int   (*fn_get_lang_t)(void);

/* --- crash recovery (SIGSEGV skip-and-continue) --- */

static __thread sigjmp_buf g_jmpbuf;
static __thread volatile int g_in_try;

static void crash_handler(int sig, siginfo_t *si, void *ctx) {
    (void)sig; (void)si; (void)ctx;
    if (g_in_try) siglongjmp(g_jmpbuf, 1);
    _exit(99);
}

/* --- ELF symbol scanner --- */

#define MAX_SYMS 8192

typedef struct {
    uintptr_t offset;   /* offset from libew_gls.so base */
    const char *name;   /* symbol name (points into strtab, valid while lib loaded) */
} sym_entry_t;

static sym_entry_t g_syms[MAX_SYMS];
static int g_nsyms = 0;
static uintptr_t g_base = 0;

static int sym_cmp(const void *a, const void *b) {
    const sym_entry_t *sa = a, *sb = b;
    return strcmp(sa->name, sb->name);
}

/*
 * Walk libew_gls.so's dynamic symbol table. Collect every OBJECT symbol
 * whose name starts with "DuStrings" but NOT "_DuStrings".
 *
 * "DuStrings*" = XVariant wrapper (24 B), the translation key.
 * "_DuStrings*" = the underlying XVariantOfString[] array (24 B per language), not useful here.
 */
static int phdr_callback(struct dl_phdr_info *info, size_t size, void *data) {
    (void)size; (void)data;
    if (!strstr(info->dlpi_name, "libew_gls.so"))
        return 0;

    g_base = (uintptr_t)info->dlpi_addr;

    /* find PT_DYNAMIC */
    const Elf64_Dyn *dyn = NULL;
    for (int i = 0; i < info->dlpi_phnum; i++) {
        if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) {
            dyn = (const Elf64_Dyn *)(g_base + info->dlpi_phdr[i].p_vaddr);
            break;
        }
    }
    if (!dyn) return 0;

    const Elf64_Sym *symtab = NULL;
    const char *strtab = NULL;
    uint32_t nchain = 0;         /* from DT_HASH */
    const uint32_t *gnu_hash = NULL;

    for (const Elf64_Dyn *d = dyn; d->d_tag != DT_NULL; d++) {
        switch (d->d_tag) {
        case DT_SYMTAB:   symtab   = (const Elf64_Sym *)(g_base + d->d_un.d_ptr); break;
        case DT_STRTAB:   strtab   = (const char *)(g_base + d->d_un.d_ptr); break;
        case DT_HASH: {
            const uint32_t *h = (const uint32_t *)(g_base + d->d_un.d_ptr);
            nchain = h[1];
            break;
        }
        case DT_GNU_HASH: gnu_hash = (const uint32_t *)(g_base + d->d_un.d_ptr); break;
        }
    }
    if (!symtab || !strtab) return 0;

    /* determine symbol count: prefer DT_HASH (gives exact count) */
    uint32_t nsym = nchain;
    if (!nsym && gnu_hash) {
        /*
         * GNU hash: count = max index in the chain + 1.
         * Layout: [nbuckets, symndx, maskwords, shift2, bloom[], buckets[], chains[]]
         * Walk buckets to find the highest, then follow its chain to the end.
         */
        uint32_t nbuckets  = gnu_hash[0];
        uint32_t symndx    = gnu_hash[1];
        uint32_t maskwords = gnu_hash[2];
        const uint32_t *buckets = gnu_hash + 4 + maskwords * 2; /* after bloom (64-bit) */
        const uint32_t *chains  = buckets + nbuckets;

        uint32_t max_idx = 0;
        for (uint32_t b = 0; b < nbuckets; b++) {
            if (buckets[b] > max_idx) max_idx = buckets[b];
        }
        if (max_idx >= symndx) {
            uint32_t i = max_idx;
            while (!(chains[i - symndx] & 1)) i++;
            nsym = i + 1;
        }
    }
    if (!nsym) nsym = 100000; /* fallback: scan until empty names (unlikely) */

    g_nsyms = 0;
    for (uint32_t i = 0; i < nsym && g_nsyms < MAX_SYMS; i++) {
        const Elf64_Sym *s = &symtab[i];
        if (ELF64_ST_TYPE(s->st_info) != STT_OBJECT) continue;
        if (s->st_size != 24) continue; /* XVariant wrapper is 24 bytes */
        const char *name = strtab + s->st_name;
        if (name[0] == '_') continue; /* skip _DuStrings (the entry array) */
        if (strncmp(name, "DuStrings", 9) != 0) continue;
        g_syms[g_nsyms].offset = s->st_value;
        g_syms[g_nsyms].name = name;
        g_nsyms++;
    }

    qsort(g_syms, g_nsyms, sizeof(sym_entry_t), sym_cmp);
    return 1; /* stop iteration */
}

/* --- helpers --- */

static void read_file_line(const char *path, char *buf, int buflen) {
    FILE *f = fopen(path, "r");
    if (!f) { buf[0] = '\0'; return; }
    if (!fgets(buf, buflen, f)) buf[0] = '\0';
    fclose(f);
    /* strip trailing newline */
    int len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
}

static void write_device_info(int lang, int nsyms, int ok, int fail, int crash) {
    char model[128];
    struct utsname un;
    char platform[PROP_VALUE_MAX], fw[PROP_VALUE_MAX], incr[PROP_VALUE_MAX];
    read_file_line("/sys/firmware/devicetree/base/model", model, sizeof(model));
    int have_un = uname(&un) == 0;   /* /proc/version is denied to the su domain under enforcing */
    /* DJI's version (01.00.09.00) and the Android build tinkerglass's
     * contract/firmware.json maps to a firmware (29024 = 01.00.0900). */
    __system_property_get("ro.product.device", platform);
    __system_property_get("dji.prop.external_version", fw);
    __system_property_get("ro.build.version.incremental", incr);

    FILE *out = fopen(OUT_DIR "/device.txt", "w");
    if (!out) return;
    fprintf(out, "model: %s\n", model[0] ? model : "(unknown)");
    fprintf(out, "platform: %s\n", platform[0] ? platform : "(unknown)");
    fprintf(out, "firmware: %s\n", fw[0] ? fw : "(unknown)");
    fprintf(out, "build_incremental: %s\n", incr[0] ? incr : "(unknown)");
    if (have_un) fprintf(out, "kernel: %s %s\n", un.release, un.version);
    else fprintf(out, "kernel: (unknown)\n");
    fprintf(out, "ew_language: %d\n", lang);
    fprintf(out, "libew_gls_base: 0x%lx\n", (unsigned long)g_base);
    fprintf(out, "symbols_found: %d\n", nsyms);
    fprintf(out, "strings_ok: %d\n", ok);
    fprintf(out, "strings_fail: %d\n", fail);
    fprintf(out, "strings_crash: %d\n", crash);
    fclose(out);
}

/* --- dump thread --- */

static void *dump_thread(void *arg) {
    (void)arg;

    fn_get_lang_t EwGetLanguage = NULL;
    fn_get_variant_t EwGetVariantOfString = NULL;
    fn_string_to_utf8_t EwStringToUtf8 = NULL;

    /* poll until EW runtime is loaded and initialized */
    for (int attempt = 0; attempt < 60; attempt++) {
        sleep(2);
        EwGetLanguage = (fn_get_lang_t)dlsym(RTLD_DEFAULT, "EwGetLanguage");
        EwGetVariantOfString = (fn_get_variant_t)dlsym(RTLD_DEFAULT, "EwGetVariantOfString");
        EwStringToUtf8 = (fn_string_to_utf8_t)dlsym(RTLD_DEFAULT, "EwStringToUtf8");

        if (!EwGetLanguage || !EwGetVariantOfString || !EwStringToUtf8)
            continue;
        int lang = EwGetLanguage();
        if (lang > 0) {
            fprintf(stderr, "[ew_dump] EW ready, lang=%d\n", lang);
            break;
        }
    }

    if (!EwGetLanguage || !EwGetVariantOfString || !EwStringToUtf8) {
        fprintf(stderr, "[ew_dump] EW symbols not found, giving up\n");
        return NULL;
    }
    int lang = EwGetLanguage();
    if (lang <= 0) {
        fprintf(stderr, "[ew_dump] EW not initialized (lang=%d)\n", lang);
        return NULL;
    }

    /* scan ELF for DuStrings* symbols */
    dl_iterate_phdr(phdr_callback, NULL);
    if (g_nsyms == 0 || g_base == 0) {
        fprintf(stderr, "[ew_dump] no DuStrings symbols found\n");
        return NULL;
    }

    mkdir(OUT_DIR, 0755);

    /* set up crash recovery */
    struct sigaction sa_new, sa_old_segv, sa_old_bus;
    memset(&sa_new, 0, sizeof(sa_new));
    sigemptyset(&sa_new.sa_mask);
    sa_new.sa_sigaction = crash_handler;
    sa_new.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa_new, &sa_old_segv);
    sigaction(SIGBUS, &sa_new, &sa_old_bus);

    /* dump all strings */
    FILE *out = fopen(OUT_DIR "/strings.tsv", "w");
    if (!out) {
        fprintf(stderr, "[ew_dump] cannot open output\n");
        sigaction(SIGSEGV, &sa_old_segv, NULL);
        sigaction(SIGBUS, &sa_old_bus, NULL);
        return NULL;
    }

    char buf[4096];
    int ok = 0, fail = 0, crash = 0;

    for (int i = 0; i < g_nsyms; i++) {
        const void *variant = (const void *)(g_base + g_syms[i].offset);

        g_in_try = 1;
        if (sigsetjmp(g_jmpbuf, 1) != 0) {
            crash++;
            g_in_try = 0;
            continue;
        }

        void *str = EwGetVariantOfString(variant);
        if (str) {
            int len = EwStringToUtf8(str, buf, sizeof(buf) - 1);
            g_in_try = 0;
            if (len >= 0) {
                buf[len] = '\0';
                fprintf(out, "%s\t", g_syms[i].name);
                for (int j = 0; j < len; j++) {
                    if (buf[j] == '\n') fputs("\\n", out);
                    else if (buf[j] == '\t') fputs("\\t", out);
                    else if (buf[j] == '\\') fputs("\\\\", out);
                    else if (buf[j] != '\0') fputc(buf[j], out);
                }
                fputc('\n', out);
                ok++;
            } else {
                fail++;
            }
        } else {
            g_in_try = 0;
            fail++;
        }
        if (i % 100 == 0) fflush(out);
    }

    sigaction(SIGSEGV, &sa_old_segv, NULL);
    sigaction(SIGBUS, &sa_old_bus, NULL);

    fclose(out);

    write_device_info(lang, g_nsyms, ok, fail, crash);

    fprintf(stderr, "[ew_dump] done: %d ok, %d fail, %d crash / %d total\n",
            ok, fail, crash, g_nsyms);
    return NULL;
}

__attribute__((constructor))
static void init(void) {
    static int started = 0;
    if (started) return;
    started = 1;
    fprintf(stderr, "[ew_dump] starting\n");
    pthread_t t;
    pthread_create(&t, NULL, dump_thread, NULL);
    pthread_detach(t);
}
