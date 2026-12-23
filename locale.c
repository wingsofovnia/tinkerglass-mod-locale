/*
 * locale — DJI's stock UI (dji_glasses) in a language DJI does not ship.
 *
 * The added language runs in Embedded Wizard language 1, which DJI does not use
 * (docs/README.md):
 *   - text: EwGetVariantOfString (libew_gls.so PLT) answers from the chosen lang/<code>.tsv
 *     (lang.c) while EW 1 is on; the rest fall through to the runtime, which shows their default
 *     (English) entry. All added languages share EW 1;
 *   - letters: from the mod's TrueType font (font.c), as DJI's fonts lack some;
 *   - language list: a row per added language after DJI's 11 (the selector's vtable Size and
 *     DisplayNameForIndex), and the list's index property (OnGetIndex / OnSetIndex, GLOB_DAT
 *     slots) maps EW 1 to the chosen row and the rows to EW 1;
 *   - the "Export texts for translation" menu entry writes the English source for translators (dump.c);
 *   - persistence: DJI cannot store EW 1, so the chosen code is a file in the mod's data folder, and
 *     EwSetLanguage (PLT) turns DJI's language into EW 1 at start while it is set.
 * Picking a DJI language removes the file and gives DJI back its normal path. DJI's stored
 * language (us.db) is not changed by picking the added one.
 */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "tg.h"
#include "tg_sym.h"
#include "got.h"
#include "font.h"
#include "lang.h"
#include "dump.h"

TG_MOD("wingsofovnia_locale");

#define ADDED_EW_LANG 1
#define FIRST_ROW 11          /* after DJI's names: an 11-entry array, the original panics from 11 */
#define INDEX_OFFSET 0x78     /* DuLanguageLanguageData: the selected row */
#define VMT_SIZE 0x58         /* __vmt_DuLanguageLanguageSelectorDataSource slots */
#define VMT_DISPLAY_NAME 0x60
#define CHOICE_FILE "language"

static const tg_host *H;
static lang g_lang[LANG_MAX];
static int g_nlang;
static int g_cur = -1;        /* the chosen added language, -1: a DJI language */
static char g_choice[300];    /* <data>/language: the chosen code */
static int g_saved;           /* the file matches g_cur */

static int (*ew_get_language)(void);
static void *(*ew_new_string_utf8)(const unsigned char *utf8, int bytes);
static void (*real_set_language)(int lang);
static void *(*real_get_variant)(const void *variant);
static int (*real_get_index)(void *self);
static void (*real_set_index)(void *self, int index);
static int (*real_size)(void *self);
static void *(*real_display_name)(void *self, int index);

static void *new_string(const char *s) { return ew_new_string_utf8((const unsigned char *)s, (int)strlen(s)); }

/* Written whole (a temporary file renamed over it). No fsync: this is the UI thread. /data is ext4 with
 * data=ordered (checked on the N3), so a power cut leaves the old or the new choice. */
static void choose(int k) {
    if (k == g_cur && g_saved) return;
    g_cur = k;
    g_saved = 0;
    if (!*g_choice) return;
    if (k >= 0) {
        char tmp[sizeof g_choice + 4];
        snprintf(tmp, sizeof tmp, "%s.tmp", g_choice);
        int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        size_t len = strlen(g_lang[k].code);
        int ok = fd >= 0 && write(fd, g_lang[k].code, len) == (ssize_t)len;
        if (fd >= 0 && close(fd)) ok = 0;
        if (!ok || rename(tmp, g_choice)) {
            unlink(tmp);
            TG_LOG(H, TG_WARN, "cannot write %s; the choice lasts until restart", g_choice);
        } else {
            g_saved = 1;
        }
    } else if (unlink(g_choice) && access(g_choice, F_OK) == 0) {
        TG_LOG(H, TG_WARN, "cannot remove %s", g_choice);
    } else {
        g_saved = 1;
    }
}

static int read_choice(void) {
    char code[sizeof g_lang[0].code] = "";
    int fd = *g_choice ? open(g_choice, O_RDONLY) : -1;
    if (fd < 0) return -1;
    ssize_t n = read(fd, code, sizeof code - 1);
    close(fd);
    if (n <= 0) return -1;
    code[n] = '\0';
    code[strcspn(code, "\r\n")] = '\0';
    for (int k = 0; k < g_nlang; k++)
        if (!strcmp(g_lang[k].code, code)) return k;
    return -1;
}

static void hook_set_language(int lang) {
    TG_LOG(H, TG_INFO, "EwSetLanguage(%d)%s%s", lang, g_cur >= 0 ? " -> " : "", g_cur >= 0 ? g_lang[g_cur].code : "");
    real_set_language(g_cur >= 0 ? ADDED_EW_LANG : lang);
}

static void *hook_get_variant(const void *variant) {
    if (g_cur >= 0 && ew_get_language() == ADDED_EW_LANG) {
        const char *text = lang_find(&g_lang[g_cur], variant);
        if (text) return new_string(text);
    }
    return real_get_variant(variant);
}

static int hook_get_index(void *self) {
    if (g_cur < 0 || ew_get_language() != ADDED_EW_LANG) return real_get_index(self);
    *(int *)((char *)self + INDEX_OFFSET) = FIRST_ROW + g_cur;
    return FIRST_ROW + g_cur;
}

static void hook_set_index(void *self, int index) {
    int *cur = (int *)((char *)self + INDEX_OFFSET);
    int k = index - FIRST_ROW;
    if (k >= 0 && k < g_nlang) {
        TG_LOG(H, TG_INFO, "picked %s", g_lang[k].code);
        int hop = g_cur >= 0 && g_cur != k && ew_get_language() == ADDED_EW_LANG;
        *cur = index;
        choose(k);
        /* Not DJI's OnSetIndex: it would save EW 1 to us.db as English. EW ignores setting the
         * current language, so a switch between two added languages goes through EW 2 (unused)
         * to redraw. */
        if (hop) real_set_language(2);
        real_set_language(ADDED_EW_LANG);
        return;
    }
    if (g_cur >= 0) {
        TG_LOG(H, TG_INFO, "picked DJI's row %d", index);
        *cur = -1; /* the original skips an index equal to the stored one */
    }
    choose(-1); /* also removes a choice naming a language that is not loaded */
    real_set_index(self, index);
}

static int hook_size(void *self) { return real_size(self) + g_nlang; }

static void *hook_display_name(void *self, int index) {
    int k = index - FIRST_ROW;
    if (k >= 0 && k < g_nlang) return new_string(g_lang[k].name);
    return real_display_name(self, index);
}

__attribute__((visibility("default"))) void tg_mod_changed(int what) {
    if (what == TG_CHANGED_DATA) dump_changed();
}

__attribute__((visibility("default"))) int tg_mod_init(const tg_host *host) {
    H = host;
    dump_init(H); /* the translators' dump works even where the languages cannot be added */
    ew_get_language = (int (*)(void))tg_sym_lookup("EwGetLanguage", NULL, 0);
    ew_new_string_utf8 = (void *(*)(const unsigned char *, int))tg_sym_lookup("EwNewStringUtf8", NULL, 0);
    void *set_language = tg_sym_lookup("EwSetLanguage", NULL, 0);
    void *get_variant = tg_sym_lookup("EwGetVariantOfString", NULL, 0);
    void *get_index = tg_sym_lookup("DuLanguageLanguageData_OnGetIndex", NULL, 0);
    void *set_index = tg_sym_lookup("DuLanguageLanguageData_OnSetIndex", NULL, 0);
    void *size = tg_sym_lookup("DuLanguageLanguageSelectorDataSource_Size", NULL, 0);
    void *display_name = tg_sym_lookup("DuLanguageLanguageSelectorDataSource_DisplayNameForIndex", NULL, 0);
    char *vmt = tg_sym_lookup("__vmt_DuLanguageLanguageSelectorDataSource", NULL, 0);
    if (!ew_get_language || !ew_new_string_utf8 || !set_language || !get_variant || !get_index || !set_index ||
        !size || !display_name || !vmt) {
        TG_LOG(H, TG_ERROR, "a stock UI symbol is missing; not installed");
        return 0;
    }

    char dir[256], path[300];
    if (H->path(TG_PATH_KIND_FILES, NULL, dir, sizeof dir) > 0) {
        snprintf(path, sizeof path, "%s/assets", dir);
        g_nlang = lang_load_all(H, path, g_lang, LANG_MAX);
    }
    if (!g_nlang) {
        TG_LOG(H, TG_ERROR, "no language files; not installed");
        return 0;
    }
    if (H->path(TG_PATH_KIND_DATA, NULL, dir, sizeof dir) > 0) {
        snprintf(g_choice, sizeof g_choice, "%s/" CHOICE_FILE, dir);
        g_cur = read_choice();
        g_saved = g_cur >= 0; /* a file naming no loaded language goes at the next DJI pick */
    } else {
        TG_LOG(H, TG_WARN, "no data folder; the choice lasts until restart");
    }

    if (font_init(H, ew_get_language, ADDED_EW_LANG) != 0) {
        TG_LOG(H, TG_ERROR, "no font; not installed");
        return 0;
    }

    /* All written here, before EW starts, so their order does not matter. */
    got_slot slots[] = {
        { "EwGetVariantOfString", (void *)hook_get_variant, (void **)&real_get_variant, get_variant, 0, 0 },
        { "DuLanguageLanguageData_OnGetIndex", (void *)hook_get_index, (void **)&real_get_index, get_index, 0, 0 },
        { "DuLanguageLanguageData_OnSetIndex", (void *)hook_set_index, (void **)&real_set_index, set_index, 0, 0 },
        { "EwSetLanguage", (void *)hook_set_language, (void **)&real_set_language, set_language, 0, 0 },
        { NULL, NULL, NULL, NULL, 0, 0 },
    };
    void **vmt_size = (void **)(vmt + VMT_SIZE), **vmt_name = (void **)(vmt + VMT_DISPLAY_NAME);
    /* PLT slots skip the vtable. The N3's libew_gls.so has none; the Goggles 3's has one for each, with
     * no caller in 01.00.1400 (docs/reference-builds.md). Taken over too where present, so a direct
     * call could never ask the original for an added row, which panics. */
    got_slot direct_name[] = {
        { "DuLanguageLanguageSelectorDataSource_DisplayNameForIndex", (void *)hook_display_name,
          (void **)&real_display_name, display_name, 0, 0 },
        { NULL, NULL, NULL, NULL, 0, 0 },
    };
    got_slot direct_size[] = {
        { "DuLanguageLanguageSelectorDataSource_Size", (void *)hook_size, (void **)&real_size, size, 0, 0 },
        { NULL, NULL, NULL, NULL, 0, 0 },
    };

    /* All or nothing: a partial set could, say, show a row whose pick reaches DJI's code and saves
     * English. So every slot is checked before any is written, with the test got_poke applies. */
    int ui = got_check("libew_gls.so", slots), fonts = got_check("libewrte", font_slots());
    int vt = (*vmt_size == size && got_in_relro(vmt_size)) + (*vmt_name == display_name && got_in_relro(vmt_name));
    int direct = got_check("libew_gls.so", direct_name) + got_check("libew_gls.so", direct_size);
    int name_found = got_found(direct_name), size_found = got_found(direct_size), direct_found = name_found + size_found;
    if (ui != 4 || fonts != 4 || vt != 2 || direct != direct_found) {
        TG_LOG(H, TG_ERROR,
               "not installed: unexpected slots (UI %d/4, fonts %d/4, picker %d/2, direct %d/%d): other firmware or another mod",
               ui, fonts, vt, direct, direct_found);
        return 0;
    }
    real_size = size;
    real_display_name = display_name;
    real_set_language = set_language; /* hook_set_index calls it */
    /* A write can still fail (mprotect). Size goes last and only after every DisplayNameForIndex
     * slot, so a failure never shows a row the original panics on. */
    int ok = got_patch("libewrte", font_slots()) == 4 && got_patch("libew_gls.so", slots) == 4 &&
             got_patch("libew_gls.so", direct_name) == name_found &&
             got_poke(vmt_name, display_name, (void *)hook_display_name) &&
             got_poke(vmt_size, size, (void *)hook_size) &&
             got_patch("libew_gls.so", direct_size) == size_found;
    if (!ok) { /* undo in reverse: DisplayNameForIndex only once no Size slot adds rows */
        int size_back = got_restore("libew_gls.so", direct_size) == size_found &&
                        (*vmt_size == size || got_poke(vmt_size, (void *)hook_size, size));
        int back = size_back && (*vmt_name == display_name || got_poke(vmt_name, (void *)hook_display_name, display_name)) &&
                   got_restore("libew_gls.so", direct_name) == name_found;
        back = got_restore("libew_gls.so", slots) == 4 && back;
        back = got_restore("libewrte", font_slots()) == 4 && back;
        TG_LOG(H, TG_ERROR, "not installed: a write failed; %s", back ? "the slots written were put back" :
               size_back ? "some slots could not be put back" : "the row count could not be put back");
        return 0;
    }
    TG_LOG(H, TG_INFO, "ready: %d language(s), chosen: %s, direct picker calls: %d/2", g_nlang,
           g_cur >= 0 ? g_lang[g_cur].code : "DJI's", direct_found);
    return 0;
}
