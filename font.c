/*
 * font — the added language's letters, drawn from a TrueType font.
 *
 * DJI's bitmap fonts hold only the letters DJI's texts use (docs/fonts.md). While an added
 * language is on, this answers the runtime's glyph functions for the Latin and Cyrillic letters of
 * the DuFontPlainFont* faces from fonts/opensans-regular.ttf, rasterised with stb_truetype at
 * each face's size. In DJI's own languages only letters DJI's faces lack are drawn (they would
 * be boxes); other faces and other scripts always go to DJI's engine unchanged.
 *
 * The runtime calls these through libewrte's own PLT, so its GOT slots are taken over:
 *   EwFntIsGlyphAvailable  yes, for our letters
 *   EwFntGetGlyphMetrics   our box, origin and advance
 *   EwFntLoadGlyph         our 8-bit coverage, written to the destination
 *   EwFntGetKerning        the TrueType kerning, not DJI's pairs
 * A font handle is the font resource ("dtnf" magic; name at +0x40), never freed or reused.
 */
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "tg.h"
#include "tg_sym.h"
#include "got.h"
#include "font.h"
#define STB_TRUETYPE_IMPLEMENTATION /* the only user: the implementation is compiled here */
#include "third_party/stb_truetype.h"

#define FONT_FILE "opensans-regular.ttf"
#define FACE_PREFIX "DuFontPlainFont"
#define FONT_MAGIC 0x666e7464u /* "dtnf" */
#define MAX_FACES 24

typedef struct {
    void *pixel1;
    int pitch1x, pitch1y;
    void *pixel2;
    int pitch2x, pitch2y;
    const unsigned *clut;
} ew_surface_memory;

static const tg_host *H;
static int (*g_lang)(void);
static int g_ew_lang;
static stbtt_fontinfo g_tt;
static int g_tt_cap; /* 'H' height in font units */

static struct {
    const void *handle;
    float scale; /* 0: not ours */
} g_face[MAX_FACES];
static int g_nface;
static unsigned g_served;

static int (*real_available)(void *, unsigned short);
static int (*real_metrics)(void *, unsigned short, int *, int *, int *, int *, int *);
static int (*real_load)(void *, unsigned short, void *);
static int (*real_kerning)(void *, unsigned short, unsigned short);

/* The scale for this face, 0 when it is not one we serve. Sized so our 'H' is as tall as DJI's. */
static float face_scale(void *handle) {
    for (int i = 0; i < g_nface; i++)
        if (g_face[i].handle == handle) return g_face[i].scale;
    if (g_nface >= MAX_FACES) return 0;
    float scale = 0;
    const char *name = NULL;
    if (*(const unsigned *)handle == FONT_MAGIC) name = *(const char *const *)((const char *)handle + 0x40);
    int ox, oy, w, h = 0, adv;
    if (name && !strncmp(name, FACE_PREFIX, strlen(FACE_PREFIX)) && real_metrics(handle, 'H', &ox, &oy, &w, &h, &adv) && h > 0)
        scale = (float)h / (float)g_tt_cap;
    g_face[g_nface].handle = handle;
    g_face[g_nface].scale = scale;
    g_nface++;
    TG_LOG(H, TG_INFO, "face %s: %s (H %d px)", name ? name : "?", scale ? "served" : "DJI's", h);
    return scale;
}

static int ours(unsigned short c) {
    return (c >= 0x20 && c < 0x250) || (c >= 0x400 && c < 0x530) || (c >= 0x2010 && c < 0x2070) || c == 0x2116;
}

/* The scale when this glyph is ours to draw, else 0: in the added language every letter we have,
 * in DJI's languages only a letter DJI's face lacks (it would be a box; e.g. the added language's
 * own name in the language list). */
static float serve(void *handle, unsigned short c) {
    if (!handle || !ours(c) || !stbtt_FindGlyphIndex(&g_tt, c)) return 0;
    if (g_lang() != g_ew_lang && real_available(handle, c)) return 0;
    return face_scale(handle);
}

static int hook_available(void *handle, unsigned short c) {
    if (serve(handle, c)) return 1;
    return real_available(handle, c);
}

static void box(unsigned short c, float scale, int *x0, int *y0, int *x1, int *y1) {
    stbtt_GetCodepointBitmapBox(&g_tt, c, scale, scale, x0, y0, x1, y1);
    if (*x1 < *x0) *x1 = *x0;
    if (*y1 < *y0) *y1 = *y0;
}

static int hook_metrics(void *handle, unsigned short c, int *ox, int *oy, int *w, int *h, int *advance) {
    float scale = serve(handle, c);
    if (!scale) return real_metrics(handle, c, ox, oy, w, h, advance);
    int x0, y0, x1, y1, adv, lsb;
    box(c, scale, &x0, &y0, &x1, &y1);
    stbtt_GetCodepointHMetrics(&g_tt, c, &adv, &lsb);
    if (ox) *ox = x0;
    if (oy) *oy = y0;
    if (w) *w = x1 - x0;
    if (h) *h = y1 - y0;
    if (advance) *advance = (int)lroundf(adv * scale);
    return 1;
}

static int hook_load(void *handle, unsigned short c, void *memory) {
    float scale = serve(handle, c);
    const ew_surface_memory *m = memory;
    if (!scale || !m || !m->pixel1) return real_load(handle, c, memory);
    int x0, y0, x1, y1;
    box(c, scale, &x0, &y0, &x1, &y1);
    int w = x1 - x0, h = y1 - y0;
    if (w && h) {
        if (m->pitch1x == 1) {
            stbtt_MakeCodepointBitmap(&g_tt, m->pixel1, w, h, m->pitch1y, scale, scale, c);
        } else {
            static unsigned char tmp[256 * 256];
            if (w > 256 || h > 256) return real_load(handle, c, memory);
            stbtt_MakeCodepointBitmap(&g_tt, tmp, w, h, w, scale, scale, c);
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                    ((unsigned char *)m->pixel1)[(long)y * m->pitch1y + (long)x * m->pitch1x] = tmp[y * w + x];
        }
    }
    if (!(g_served++ & 255)) TG_LOG(H, TG_INFO, "glyphs served: %u", g_served);
    return 1;
}

static int hook_kerning(void *handle, unsigned short a, unsigned short b) {
    float scale = serve(handle, a);
    if (!scale || !serve(handle, b)) return real_kerning(handle, a, b);
    return (int)lroundf(stbtt_GetCodepointKernAdvance(&g_tt, a, b) * scale);
}

static unsigned char *read_file(const char *path) {
    struct stat st;
    if (stat(path, &st) || st.st_size <= 0) return NULL;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return NULL;
    unsigned char *buf = malloc((size_t)st.st_size);
    size_t got = 0;
    while (buf && got < (size_t)st.st_size) {
        ssize_t n = read(fd, buf + got, (size_t)st.st_size - got);
        if (n <= 0) break;
        got += (size_t)n;
    }
    close(fd);
    if (buf && got != (size_t)st.st_size) {
        free(buf);
        buf = NULL;
    }
    return buf;
}

int font_init(const tg_host *host, int (*get_language)(void), int ew_lang) {
    H = host;
    g_lang = get_language;
    g_ew_lang = ew_lang;

    char dir[256], path[320];
    if (H->path(TG_PATH_KIND_FILES, NULL, dir, sizeof dir) < 0) {
        TG_LOG(H, TG_WARN, "no files folder; DJI's fonts only");
        return -1;
    }
    snprintf(path, sizeof path, "%s/assets/" FONT_FILE, dir);
    unsigned char *ttf = read_file(path); /* kept for the life of the UI */
    int x0, y0, x1, y1;
    if (!ttf || !stbtt_InitFont(&g_tt, ttf, stbtt_GetFontOffsetForIndex(ttf, 0)) ||
        !stbtt_GetCodepointBox(&g_tt, 'H', &x0, &y0, &x1, &y1) || y1 <= y0) {
        TG_LOG(H, TG_WARN, "%s: not a usable font; DJI's fonts only", path);
        free(ttf);
        return -1;
    }
    g_tt_cap = y1 - y0;

    got_slot slots[] = {
        { "EwFntIsGlyphAvailable", (void *)hook_available, (void **)&real_available, tg_sym_lookup("EwFntIsGlyphAvailable", NULL, 0), 0 },
        { "EwFntGetGlyphMetrics", (void *)hook_metrics, (void **)&real_metrics, tg_sym_lookup("EwFntGetGlyphMetrics", NULL, 0), 0 },
        { "EwFntLoadGlyph", (void *)hook_load, (void **)&real_load, tg_sym_lookup("EwFntLoadGlyph", NULL, 0), 0 },
        { "EwFntGetKerning", (void *)hook_kerning, (void **)&real_kerning, tg_sym_lookup("EwFntGetKerning", NULL, 0), 0 },
        { NULL, NULL, NULL, NULL, 0 },
    };
    /* shortcut: all four or the font is half-served; a partial patch is logged, not undone (PoC) */
    int n = got_patch("libewrte", slots);
    if (n != 4) {
        TG_LOG(H, TG_ERROR, "font hooks: %d/4 GOT slots patched", n);
        return -1;
    }
    TG_LOG(H, TG_INFO, "font: %s", path);
    return 0;
}
