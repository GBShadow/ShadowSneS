/* ShadowSneS — Subtle Indigo Pixel background effect (replaces legacy 3D rainbow FX).
 * Draws a crisp 16x16 pixel grid in border tone and a gentle lavender vertical sweep.
 * Respects the existing os9x_menufx toggle and keeps zero heavy 3D pipeline overhead.
 */
#include "psp.h"
#include "theme.h"

#include <pspge.h>
#include <pspgu.h>

static unsigned int fx_tick = 0;

static inline unsigned short blend555_alpha(unsigned short dst, unsigned short src, int num, int den)
{
	int dr = dst & 0x1F;
	int dg = (dst >> 5) & 0x1F;
	int db = (dst >> 10) & 0x1F;
	int sr = src & 0x1F;
	int sg = (src >> 5) & 0x1F;
	int sb = (src >> 10) & 0x1F;
	int inv = den - num;
	int rr = (dr * inv + sr * num) / den;
	int rg = (dg * inv + sg * num) / den;
	int rb = (db * inv + sb * num) / den;
	return (unsigned short)((rb << 10) | (rg << 5) | rr);
}

void fx_init()
{
	fx_tick = 0;
}

void fx_main(void *drawbuffer)
{
	unsigned short *vram = (unsigned short *)drawbuffer;
	int x, y;
	int sweep_y;
	int glow_dist;
	int pulse;
	unsigned short grid_col = COLOR_PIXEL_BORDER;
	unsigned short accent_col = COLOR_PIXEL_ACCENT;

	if (!vram) return;

	fx_tick++;
	sweep_y = (int)((fx_tick >> 1) % 272);
	pulse = 2 + (((fx_tick >> 4) & 7) < 4 ? (int)((fx_tick >> 4) & 3) : (int)(7 - ((fx_tick >> 4) & 7)));

	/* Draw inside the main area between topbar and footer */
	for (y = PIXEL_TOPBAR_H; y < PIXEL_FOOTER_Y; y++) {
		unsigned short *row = vram + y * 512;
		int is_hline = ((y & 15) == 0);

		glow_dist = y - sweep_y;
		if (glow_dist < 0) glow_dist = -glow_dist;

		if (is_hline) {
			/* Horizontal pixel grid line with gentle lavender pulse near sweep */
			int num = (glow_dist < 24) ? 5 : 2;
			unsigned short col = (glow_dist < 24) ? accent_col : grid_col;
			for (x = 0; x < 480; x++) {
				row[x] = blend555_alpha(row[x], col, num, 12);
			}
		} else {
			/* Vertical pixel grid lines every 16 px */
			int num = (glow_dist < 24) ? (3 + (pulse >> 1)) : 2;
			unsigned short col = (glow_dist < 24) ? accent_col : grid_col;
			for (x = 0; x < 480; x += 16) {
				row[x] = blend555_alpha(row[x], col, num, 12);
			}
			/* Soft 1px scanline shimmer at the sweep crest */
			if (glow_dist == 0) {
				for (x = 0; x < 480; x++) {
					row[x] = blend555_alpha(row[x], accent_col, 2, 16);
				}
			}
		}
	}
}

void fx_close()
{
	/* Nothing to release — pure framebuffer pixel FX */
}
