/* ShadowSneS — Indigo Pixel design tokens (BGR555 15-bit native PSP format)
 * Derived from ShadowGBA Pixel GBA design system, adapted for SNES US palette.
 * See .design/tokens.json and .design/ux-plan.md.
 */
#ifndef SHADOWSNES_THEME_H
#define SHADOWSNES_THEME_H

/* Pack 5-bit R, G, B (0..31) into PSP BGR555 (0x8000 | b<<10 | g<<5 | r) */
#define THEME_RGB555(r, g, b) ((unsigned short)((((b) & 0x1F) << 10) | (((g) & 0x1F) << 5) | ((r) & 0x1F)))

/* Indigo Pixel palette */
#define COLOR_PIXEL_GROUND     THEME_RGB555( 1,  1,  3) /* #0d0c18 */
#define COLOR_PIXEL_GROUND2    THEME_RGB555( 2,  2,  4) /* #151326 */
#define COLOR_PIXEL_SURFACE    THEME_RGB555( 3,  3,  6) /* #1e1a36 */
#define COLOR_PIXEL_BORDER     THEME_RGB555( 5,  5,  9) /* #2e294d */
#define COLOR_PIXEL_INK        THEME_RGB555(30, 29, 30) /* #f2eef7 */
#define COLOR_PIXEL_MUTED      THEME_RGB555(22, 21, 25) /* #b4adc9 */
#define COLOR_PIXEL_ACCENT     THEME_RGB555(19, 14, 31) /* #9b72ff */
#define COLOR_PIXEL_ACCENT_2   THEME_RGB555(15, 10, 29) /* #7e52e8 */
#define COLOR_PIXEL_FOCUS_FG   THEME_RGB555( 2,  1,  4) /* #120b24 */
#define COLOR_PIXEL_OK         THEME_RGB555(15, 25, 13) /* #7bc96f */
#define COLOR_PIXEL_DANGER     THEME_RGB555(28, 10,  8) /* #e05545 */

/* Semantic UI aliases */
#define THEME_BG               COLOR_PIXEL_GROUND
#define THEME_PANEL_BG         COLOR_PIXEL_GROUND2
#define THEME_PANEL_ALT        COLOR_PIXEL_SURFACE
#define THEME_BORDER           COLOR_PIXEL_BORDER
#define THEME_TEXT             COLOR_PIXEL_INK
#define THEME_TEXT_MUTED       COLOR_PIXEL_MUTED
#define THEME_ACCENT           COLOR_PIXEL_ACCENT
#define THEME_ACCENT_STRONG    COLOR_PIXEL_ACCENT_2
#define THEME_FOCUS_TEXT       COLOR_PIXEL_FOCUS_FG
#define THEME_OK               COLOR_PIXEL_OK
#define THEME_DANGER           COLOR_PIXEL_DANGER

/* Shared PSP 480x272 layout metrics */
#define PIXEL_TOPBAR_H         (24)
#define PIXEL_FOOTER_Y         (250)
#define PIXEL_LIST_W           (216)
#define PIXEL_DETAIL_X         (PIXEL_LIST_W + 2)
#define PIXEL_BADGE_W          (30)
#define PIXEL_BADGE_GAP        (6)

#endif /* SHADOWSNES_THEME_H */
