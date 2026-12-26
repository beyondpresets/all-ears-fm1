/* ALL EARS - the screen in the Fala 240 style, for sighted helpers and players
 * with low vision: one icon, one big line and one small line on a field whose
 * colour says what is going on. Lime: your turn or well done. Coral: a miss.
 * Yellow: listen. Cream: menus. Painted in strips, no frame buffer. */
#include "echo_screen.h"
#include "echo_game.h"
#include "echo_fx.h"
#include <string.h>
#define FA_MARKING 0
#define FA_MARK(x, y, w, h) ((void)(x), (void)(y), (void)(w), (void)(h))
#include "../fala/fala.h"

/* The main line: as large as fits, in two lines when it is long. */
static void title(const char *s, int y)
{
    char line[40];
    fa_nice(line, s, sizeof line);
    int size = 40, n = (int)strlen(line), cut = 0;
    while (size > 28 && fa_width(&fa_name, size, line) > 210) size -= 2;
    if (fa_width(&fa_name, size, line) > 216) {
        for (int i = 0; i < n; ++i)
            if (line[i] == ' ' && (!cut || fa_max(i, n - i) < fa_max(cut, n - cut))) cut = i;
        if (!cut) { while (size > 18 && fa_width(&fa_name, size, line) > 224) --size; }
        else {
            line[cut] = 0;
            size = 30;
            while (size > 18 && (fa_width(&fa_name, size, line) > 224 || fa_width(&fa_name, size, line + cut + 1) > 224)) --size;
            fa_text(&fa_name, size, 120, y - 18, line, FA_INK, 1);
            fa_text(&fa_name, size, 120, y + 12, line + cut + 1, FA_INK, 1);
            return;
        }
    }
    fa_text(&fa_name, size, 120, y, line, FA_INK, 1);
}
/* The small line. A tail of * - (stars) or < . (hearts) becomes icons. */
static void detail(const char *s, uint16_t field)
{
    char line[40];
    unsigned n = (unsigned)strlen(s), t = n, marks = 0;
    while (t && (s[t - 1] == '*' || s[t - 1] == '-' || s[t - 1] == '<' || s[t - 1] == '.' || s[t - 1] == ' ')) {
        --t;
        if (s[t] != ' ') ++marks;
    }
    if (marks != 3) { t = n; marks = 0; }
    unsigned words = t;
    while (words && s[words - 1] == ' ') --words;
    memcpy(line, s, words); line[words] = 0;
    /* "RIGHT: YES  LEFT: NO" goes on two lines when it is wide. */
    int w = fa_width(&fa_label, 20, line), y = 214;
    if (w > 222 && !marks)
        for (unsigned i = 1; i + 2U < words; ++i)
            if (line[i] == ' ' && line[i + 1U] == ' ') {
                char *rest = line + i;
                *rest = 0;
                while (*++rest == ' ') {}
                char part[40];
                fa_nice(part, line, sizeof part);
                fa_text(&fa_label, 20, 120, 202, part, FA_INK, 1);
                fa_nice(part, rest, sizeof part);
                fa_text(&fa_label, 20, 120, 225, part, FA_INK, 1);
                return;
            }
    char nice[40];
    fa_nice(nice, line, sizeof nice);
    w = fa_width(&fa_label, 20, nice);
    int x = 120 - (w + (marks ? (w ? 12 : 0) + 72 : 0)) / 2;
    fa_text(&fa_label, 20, x, y, nice, FA_INK, 0);
    x += w + (w ? 12 : 0);
    for (; t < n && marks; ++t) {
        if (s[t] == ' ') continue;
        int full = s[t] == '*' || s[t] == '<', heart = s[t] == '<' || s[t] == '.';
        fa_icon(heart ? 'G' : 'F', x, y - 17, 21, FA_INK);
        if (!full) fa_icon(heart ? 'G' : 'F', x + 4, y - 13, 13, field);
        x += 24;
    }
}
void echo_screen_band(unsigned y0, unsigned rows, uint16_t *pixels)
{
    static const uint16_t fields[4] = { FA_CREAM, FA_LIME, FA_CORAL, FA_YELLOW };
    unsigned icon, serial; const char *a, *b;
    echo_game_message(&icon, &a, &b, &serial);
    fa_target.px = pixels;
    fa_target.x0 = 0; fa_target.x1 = ECHO_SCREEN_W;
    fa_target.y0 = (int)y0; fa_target.y1 = (int)(y0 + rows);
    if (fx_flash()) { fa_box(0, 0, 240, 240, 0, 0xffffu); return; }       /* one short flash */
    if (icon == IC_NONE && !a[0]) { fa_box(0, 0, 240, 240, 0, 0); return; } /* screen off */
    unsigned mood = echo_game_mood();
    uint16_t field = fields[mood & 3u];
    fa_box(0, 0, 240, 240, 0, FA_INK);
    fa_box(4, 4, 232, 232, 18, field);
    if (mood == ECHO_MOOD_START) {
        fa_box(0, 0, 240, 240, 0, FA_LIME);
        fa_icon('o', 50, 10, 140, FA_INK);
        fa_text(&fa_name, 40, 120, 188, "All Ears", FA_INK, 1);
        fa_text(&fa_label, 20, 120, 220, "Beyond Presets", FA_INK, 1);
        return;
    }
    fa_box(70, 20, 100, 100, 50, FA_INK);
    if (icon < IC_COUNT) fa_icon((char)('A' + icon - 1), 93, 43, 54, field);
    title(a, 172);
    detail(b, field);
}

unsigned echo_screen_serial(void)
{
    unsigned icon, serial; const char *a, *b;
    echo_game_message(&icon, &a, &b, &serial);
    return serial * 2u + (unsigned)fx_flash();
}
