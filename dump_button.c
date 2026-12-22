/*
 * dump_button — the "Export texts for translation" menu entry. A separate program cannot read the UI's
 * strings, so it asks the mod inside DJI's UI to: it creates dump-request in the mod's data folder
 * (dump.c), shows a window while it waits, then the result the mod writes to dump-result in the same
 * window, until OK.
 */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "tg_ui.h"

#define WAIT_MS 15000
#define SHOW_MS 3000 /* the "Exporting" window stays at least this long, so it can be read */

static long long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

int main(void) {
    const char *dir = getenv("TG_DATA_DIR");
    char req[512], res[512], line[256] = "";
    if (!dir) return 1;
    snprintf(req, sizeof req, "%s/dump-request", dir);
    snprintf(res, sizeof res, "%s/dump-result", dir);

    long long start = now_ms();
    tg_ui *ui = tg_ui_open_popup("locale-dump");
    if (ui) {
        tg_ui_message(ui, "Exporting texts for translation", "Reading every menu text…");
        tg_ui_present(ui);
    }

    unlink(res);
    int fd = open(req, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0) close(fd);
    for (int t = 0; fd >= 0 && t < WAIT_MS; t += 100) {
        FILE *f = fopen(res, "r");
        if (f) {
            if (!fgets(line, sizeof line, f)) line[0] = '\0';
            fclose(f);
            line[strcspn(line, "\n")] = '\0';
            break;
        }
        usleep(100 * 1000);
    }

    int ok, total;
    char text[256];
    if (sscanf(line, "ok %d %d", &ok, &total) == 2) snprintf(text, sizeof text, "%d strings saved to strings.tsv", ok);
    else snprintf(text, sizeof text, "%s", line[0] ? line : "The mod did not answer: see its log");
    int done = !strncmp(line, "ok ", 3);
    long long left = SHOW_MS - (now_ms() - start);
    if (left > 0) usleep((useconds_t)left * 1000);
    if (ui) {
        strncat(text, "  ·  OK to close", sizeof text - strlen(text) - 1);
        tg_ui_message(ui, done ? "Texts exported" : "Export failed", text);
        if (done) { /* under the message (tg_ui_message: text at x 400, y 260, 1120 wide) */
            char cmd[600];
            snprintf(cmd, sizeof cmd, "adb pull %s/strings.tsv", dir);
            int font = tg_ui_text_width(ui, TG_FONT_MONO, cmd) <= 1120 ? TG_FONT_MONO : TG_FONT_SMALL;
            int y = 260 + tg_ui_line_height(ui, TG_FONT_BODY) + 40;
            tg_ui_text(ui, TG_FONT_BODY, 400, y, "Copy it to a computer with:", tg_ui_color(ui, TG_PAL_MUTED));
            tg_ui_text(ui, font, 400, y + tg_ui_line_height(ui, TG_FONT_BODY) + 10, cmd, tg_ui_color(ui, TG_PAL_TEXT));
        }
        tg_ui_present(ui);
        for (int k; (k = tg_ui_key(ui, -1)) != TG_UI_OK && k != TG_UI_BACK && k != TG_UI_EXIT;) {}
        tg_ui_close(ui);
    }
    return !done;
}
