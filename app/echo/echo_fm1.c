/* ALL EARS (formerly ECHO LUDWIG) - M-VAVE FM-1 adapter (fm1_open SDK).
 * Connects the platform-independent game to the FM-1 panel, LCD, LEDs and
 * user Flash. Not part of the PC test or the stand-alone browser canvas.
 *
 * Hook-up (ECHO_LUDWIG in echo_fm1.h):
 *   app/screen.c        groove_screen_init()    -> echo_fm1_init()
 *   app/screen.c        groove_screen_control() -> echo_fm1_control()
 *   app/audio_output.c  fm1_output_mix() starts with echo_audio_render(output, FM1_BLOCK_FRAMES)
 * The same hooks run on the FM-1 and in the fm1_open browser simulator. */
#include "fm1.h"
#include "fm1_engine_control.h"
#include "echo_game.h"
#include "echo_synth.h"
#include "echo_screen.h"
#include "echo_fx.h"
#include <string.h>

#include "../instrument.h"

int groove_master_update(unsigned adc); /* engine: MASTER knob -> output level */

/* The game replaces the base firmware's UI, so the linker would drop the
 * runtime pieces only that UI used. sdk/Build.ps1 requires them in every
 * image (Bluetooth, tuning, project edits): keep them referenced. */
static const void *const echo_keep_linked[] __attribute__((used)) = {
    (const void *)fm1_ble_set_role, (const void *)fm1_ble_scan, (const void *)fm1_ble_connect,
    (const void *)fm1_ble_disconnect, (const void *)fm1_ble_get_status, (const void *)fm1_ble_get_device,
    (const void *)fm1_bluetooth_configure, (const void *)fm1_bluetooth_get_status,
    (const void *)groove_tuning_capture, (const void *)groove_tuning_apply, (const void *)groove_project_apply_edit,
};
const void *const *echo_keep_linked_table(void) { return echo_keep_linked; }

/* Save record lives in the Flash sector of FM-1 project slot 15 (index 14).
 * 3310 / factory projects in that slot are overwritten: back it up first. */
#define ECHO_SAVE_OFFSET (14u * FM1_FLASH_SECTOR_BYTES)

volatile uint8_t echo_ludwig_active = 1;
static uint16_t band[FM1_SCREEN_WIDTH * 8];
static unsigned shown_serial = ~0u, next_row = FM1_SCREEN_HEIGHT;

void echo_hal_led(unsigned index, int on) { fm1_led_set(index, on); }
int echo_hal_load(void *data, unsigned bytes)
{
    if (fm1_flash_size() < ECHO_SAVE_OFFSET + FM1_FLASH_SECTOR_BYTES) return -1;
    return fm1_flash_read(ECHO_SAVE_OFFSET, data, bytes) == FM1_FLASH_OK ? 0 : -1;
}
int echo_hal_save(const void *data, unsigned bytes)
{
    static uint8_t copy[256] __attribute__((aligned(4)));
    if (bytes > sizeof copy || fm1_flash_size() < ECHO_SAVE_OFFSET + FM1_FLASH_SECTOR_BYTES) return -1;
    memcpy(copy, data, bytes);                 /* input must not alias the mapped partition */
    if (fm1_flash_erase(ECHO_SAVE_OFFSET) != FM1_FLASH_OK) return -1;
    return fm1_flash_write(ECHO_SAVE_OFFSET, copy, bytes) == FM1_FLASH_OK ? 0 : -1;
}

/* The picture goes out in strips of 8 rows, a few per control poll, so the keys
 * never wait for the LCD. */
static void redraw(unsigned strips)
{
    unsigned serial = echo_screen_serial();
    if (serial != shown_serial) {
        shown_serial = serial;
        next_row = 0;
        if (fx_flash()) {                      /* one fill: the whole screen white */
            fm1_screen_fill(0, 0, FM1_SCREEN_WIDTH, FM1_SCREEN_HEIGHT, 0xffffu);
            next_row = FM1_SCREEN_HEIGHT;
        }
    }
    for (; strips && next_row < FM1_SCREEN_HEIGHT; --strips, next_row += 8) {
        echo_screen_band(next_row, 8, band);
        fm1_screen_blit(0, next_row, FM1_SCREEN_WIDTH, 8, band, FM1_SCREEN_WIDTH * 8);
    }
}

void echo_fm1_init(void)
{
    fm1_controls_init();
    fm1_screen_init();
    fm1_engine_pause(); fm1_engine_stop(); fm1_engine_resume(); /* the instrument stays silent */
    shown_serial = ~0u;
    echo_game_init(fm1_millis());
    redraw(FM1_SCREEN_HEIGHT / 8);
}

void echo_fm1_control(void)
{
    struct fm1_controls c;
    fm1_controls_read(&c);
    groove_master_update(c.knob);              /* MASTER knob keeps working as volume */
    echo_input in;
    in.keys = c.keys & 0x07ffffffu;
    in.buttons = c.buttons & 0x3fffu;
    for (unsigned i = 0; i < 7; ++i) in.enc[i] = c.encoders[i];
    echo_game_tick(fm1_millis(), &in);
    redraw(5);
}
