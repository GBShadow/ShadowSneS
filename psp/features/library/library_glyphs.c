/*
 * library_glyphs.c - Pixel-art keycaps, 4x5 mini badge glyphs, and clock/battery HUD.
 * Matches ShadowGBA visual parity in Indigo Pixel BGR555.
 */

#include "library_internal.h"
#include <psprtc.h>
#include <psppower.h>

static inline void pixel_put(int x, int y, unsigned short col)
{
    if (x >= 0 && x < 480 && y >= 0 && y < 272) {
        ((u16 *)pgGetVramAddr(0, 0))[y * 512 + x] = col;
    }
}

static void draw_psp_key_icon(int x, int y, char kind)
{
    int i;
    if (kind == 'O') {
        /* Rounded Circle keycap + hollow round ring (Indigo Pixel mirror of ShadowGBA) */
        pgFillBox(x + 2, y,      x + 9,  y + 11, COLOR_PIXEL_ACCENT);
        pgFillBox(x,     y + 2,  x + 11, y + 9,  COLOR_PIXEL_ACCENT);
        pgFillBox(x + 1, y + 1,  x + 10, y + 10, COLOR_PIXEL_ACCENT);
        pgFillBox(x + 2, y,      x + 9,  y,      COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 2, y + 11, x + 9,  y + 11, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x,     y + 2,  x,      y + 9,  COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 11, y + 2, x + 11, y + 9,  COLOR_PIXEL_FOCUS_FG);
        pixel_put(x + 1,  y + 1,  COLOR_PIXEL_FOCUS_FG);
        pixel_put(x + 10, y + 1,  COLOR_PIXEL_FOCUS_FG);
        pixel_put(x + 1,  y + 10, COLOR_PIXEL_FOCUS_FG);
        pixel_put(x + 10, y + 10, COLOR_PIXEL_FOCUS_FG);
        /* Inner ring */
        pgFillBox(x + 4, y + 2, x + 7, y + 2, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 4, y + 9, x + 7, y + 9, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 2, y + 4, x + 2, y + 7, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 9, y + 4, x + 9, y + 7, COLOR_PIXEL_FOCUS_FG);
        pixel_put(x + 3, y + 3, COLOR_PIXEL_FOCUS_FG);
        pixel_put(x + 8, y + 3, COLOR_PIXEL_FOCUS_FG);
        pixel_put(x + 3, y + 8, COLOR_PIXEL_FOCUS_FG);
        pixel_put(x + 8, y + 8, COLOR_PIXEL_FOCUS_FG);
        return;
    }

    /* Sharp 12x12 lavender keycap with dark glyph */
    pgFillBox(x, y, x + 11, y + 11, COLOR_PIXEL_ACCENT);
    pgDrawFrame(x, y, x + 11, y + 11, COLOR_PIXEL_FOCUS_FG);

    if (kind == 'X') {
        for (i = 0; i < 6; i++) {
            pixel_put(x + 3 + i, y + 3 + i, COLOR_PIXEL_FOCUS_FG);
            pixel_put(x + 8 - i, y + 3 + i, COLOR_PIXEL_FOCUS_FG);
            pixel_put(x + 3 + i, y + 2 + i, COLOR_PIXEL_FOCUS_FG);
            pixel_put(x + 8 - i, y + 2 + i, COLOR_PIXEL_FOCUS_FG);
        }
    } else if (kind == 'T') {
        pgFillBox(x + 5, y + 3, x + 6, y + 3, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 4, y + 4, x + 4, y + 5, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 7, y + 4, x + 7, y + 5, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 3, y + 6, x + 3, y + 8, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 8, y + 6, x + 8, y + 8, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 3, y + 8, x + 8, y + 8, COLOR_PIXEL_FOCUS_FG);
    } else if (kind == 'S') {
        pgDrawFrame(x + 2, y + 2, x + 9, y + 9, COLOR_PIXEL_FOCUS_FG);
        pgDrawFrame(x + 3, y + 3, x + 8, y + 8, COLOR_PIXEL_FOCUS_FG);
    } else if (kind == 'D') {
        pgFillBox(x + 5, y + 2, x + 6, y + 2, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 4, y + 3, x + 7, y + 3, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 3, y + 4, x + 8, y + 4, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 3, y + 7, x + 8, y + 7, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 4, y + 8, x + 7, y + 8, COLOR_PIXEL_FOCUS_FG);
        pgFillBox(x + 5, y + 9, x + 6, y + 9, COLOR_PIXEL_FOCUS_FG);
    }
}

/* Compact 4x5 pixel glyphs for crisp entry badges (DIR, SFC, ZIP, SPC, TXT) */
static const unsigned char *mini_glyph(char ch)
{
    static const unsigned char G_C[5] = { 0x6, 0x9, 0x8, 0x9, 0x6 };
    static const unsigned char G_D[5] = { 0xE, 0x9, 0x9, 0x9, 0xE };
    static const unsigned char G_F[5] = { 0xF, 0x8, 0xE, 0x8, 0x8 };
    static const unsigned char G_I[5] = { 0xE, 0x4, 0x4, 0x4, 0xE };
    static const unsigned char G_P[5] = { 0xE, 0x9, 0xE, 0x8, 0x8 };
    static const unsigned char G_R[5] = { 0xE, 0x9, 0xE, 0xA, 0x9 };
    static const unsigned char G_S[5] = { 0x7, 0x8, 0x6, 0x1, 0xE };
    static const unsigned char G_T[5] = { 0xF, 0x4, 0x4, 0x4, 0x4 };
    static const unsigned char G_X[5] = { 0x9, 0x9, 0x6, 0x9, 0x9 };
    static const unsigned char G_Z[5] = { 0xF, 0x2, 0x4, 0x8, 0xF };
    static const unsigned char G_SP[5] = { 0, 0, 0, 0, 0 };
    switch (ch) {
        case 'C': return G_C;
        case 'D': return G_D;
        case 'F': return G_F;
        case 'I': return G_I;
        case 'P': return G_P;
        case 'R': return G_R;
        case 'S': return G_S;
        case 'T': return G_T;
        case 'X': return G_X;
        case 'Z': return G_Z;
        default:  return G_SP;
    }
}

char library_ui_positive_key_kind(void)
{
    return (os9x_btn_positive_code == PSP_CTRL_CIRCLE) ? 'O' : 'X';
}

char library_ui_negative_key_kind(void)
{
    return (os9x_btn_negative_code == PSP_CTRL_CIRCLE) ? 'O' : 'X';
}

void library_ui_draw_key_hint(int *x, int y_icon, char kind, const char *label)
{
    if (!x || !label) return;
    draw_psp_key_icon(*x, y_icon, kind);
    mh_print(*x + 15, y_icon, label, COLOR_PIXEL_MUTED);
    *x += 15 + (int)strlen(label) * 6 + 10;
}

void library_ui_draw_entry_badge(int x, int y, const char *badge, int is_focused)
{
    unsigned short fg = is_focused ? COLOR_PIXEL_FOCUS_FG : COLOR_PIXEL_INK;
    int bw = 24;
    int bh = 10; /* y..y+10 -> 11px tall */
    int len;
    int text_w;
    int tx;
    int ty;
    int i, r, c;

    if (!badge) return;
    len = (int)strlen(badge);
    if (len > 3) len = 3;
    text_w = len * 5 - 1;
    tx = x + (bw - text_w) / 2;
    ty = y + 3;

    pgDrawFrame(x, y, x + bw - 1, y + bh, fg);
    for (i = 0; i < len; i++) {
        const unsigned char *g = mini_glyph(badge[i]);
        for (r = 0; r < 5; r++) {
            for (c = 0; c < 4; c++) {
                if (g[r] & (1 << (3 - c))) {
                    pixel_put(tx + i * 5 + c, ty + r, fg);
                }
            }
        }
    }
}

void library_ui_draw_clock_and_battery(int x, int y)
{
    char line[64];
    SceKernelTimeval tv = {0, 0};
    time_t cur_time;
    struct tm *tsys;
    unsigned short bat_col = COLOR_PIXEL_MUTED;
    int pct = 0;

    sceKernelLibcGettimeofday(&tv, NULL);
    cur_time = (time_t)tv.tv_sec + os9x_timezone * 60 + os9x_daylsavings * 3600;
    tsys = localtime(&cur_time);

    if (scePowerIsBatteryExist()) {
        pct = scePowerGetBatteryLifePercent();
        if (scePowerIsBatteryCharging()) bat_col = COLOR_PIXEL_OK;
        else if (scePowerIsLowBattery()) bat_col = COLOR_PIXEL_DANGER;
    }

    if (tsys) {
        snprintf(line, sizeof(line), "%02d/%02d/%04d %02d:%02d",
                 tsys->tm_mday, tsys->tm_mon + 1, tsys->tm_year + 1900,
                 tsys->tm_hour, tsys->tm_min);
        mh_print(x, y, line, COLOR_PIXEL_MUTED);
    }

    if (scePowerIsBatteryExist()) {
        snprintf(line, sizeof(line), "%d%%%s", pct, scePowerIsPowerOnline() ? " [AC]" : "");
        mh_print(474 - (int)strlen(line) * 6, y, line, bat_col);
    }
}
