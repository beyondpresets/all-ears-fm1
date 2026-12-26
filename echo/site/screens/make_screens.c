/* Draws the website's screen pictures with the game's own screen code.
 * From the repository root:
 *   gcc -DFM1_HOST_TEST -Iapp/echo echo/site/screens/make_screens.c app/echo/echo_screen.c -lm -o /tmp/make_screens
 *   /tmp/make_screens ICON MOOD "LINE 1" "LINE 2" out.ppm      (numbers from the enums in echo_game.h) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "echo_screen.h"
#include "echo_game.h"
static unsigned icon_now, mood_now;
static const char *line1, *line2;
void echo_game_message(unsigned *icon, const char **a, const char **b, unsigned *serial) { *icon = icon_now; *a = line1; *b = line2; *serial = 1; }
unsigned echo_game_mood(void) { return mood_now; }
int fx_flash(void) { return 0; }
int main(int count, char **arg)
{
    if (count < 6) return 1;
    icon_now = (unsigned)atoi(arg[1]); mood_now = (unsigned)atoi(arg[2]); line1 = arg[3]; line2 = arg[4];
    static uint16_t band[240 * 16];
    FILE *f = fopen(arg[5], "wb");
    if (!f) return 1;
    fprintf(f, "P6 240 240 255\n");
    for (unsigned y = 0; y < 240; y += 16) {
        echo_screen_band(y, 16, band);
        for (int i = 0; i < 240 * 16; ++i) {
            uint16_t p = band[i];
            unsigned char rgb[3] = {(unsigned char)((p >> 11) * 255 / 31), (unsigned char)(((p >> 5) & 63) * 255 / 63), (unsigned char)((p & 31) * 255 / 31)};
            fwrite(rgb, 1, 3, f);
        }
    }
    return fclose(f);
}
