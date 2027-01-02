// Image blitters extracted from psp/pg.c.

#include "psp.h"
#include <string.h>

#include "pg.h"
#include "display_hal.h"
#include "draw_primitives.h"
#include "font_bitmap.h"
#include "input_hal.h"
#include "imageio.h"
#include "image_blit.h"

void image_put_mul(int x0, int y0, IMAGE *img, int mul, int add)
{
	unsigned short *dst = (unsigned short *)pgGetVramAddr(x0, y0);
	unsigned char *src = img->pixels;
	unsigned short *src16 = img->pixels;
	unsigned short pal[256];
	s32 r, g, b, aR, aG, aB, mulR, mulG, mulB;
	int i;
	mulB = (mul >> 0) & 0xFF;
	mulG = (mul >> 8) & 0xFF;
	mulR = (mul >> 16) & 0xFF;
	aB = (add >> 0) & 0xFF;
	aG = (add >> 8) & 0xFF;
	aR = (add >> 16) & 0xFF;

	if (img->bit == 8) {
		for (i = 0; i < img->n_palette; i++) {
			r = (s32)(img->palette[i].r) + aR;
			g = (s32)(img->palette[i].g) + aG;
			b = (s32)(img->palette[i].b) + aB;
			r = r * mulR / 255;
			g = g * mulG / 255;
			b = b * mulB / 255;
			if (r < 0) r = 0; if (r > 255) r = 255;
			if (g < 0) g = 0; if (g > 255) g = 255;
			if (b < 0) b = 0; if (b > 255) b = 255;
			pal[i] = RGB(r, g, b);
		}
		int x, y;
		for (y = 0; y < img->height; y++) {
			for (x = 0; x < img->width; x++) {
				dst[x] = pal[*src++];
			}
			dst += 512;
		}
	}
	if (img->bit == 24) {
		int x, y;
		for (y = 0; y < img->height; y++) {
			for (x = 0; x < img->width; x++) {
				r = *src++; g = *src++; b = *src++;
				r += aR; g += aG; b += aB;
				r = r * mulR / 255;
				g = g * mulG / 255;
				b = b * mulB / 255;
				if (r < 0) r = 0; if (r > 255) r = 255;
				if (g < 0) g = 0; if (g > 255) g = 255;
				if (b < 0) b = 0; if (b > 255) b = 255;
				dst[x] = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
			}
			dst += 512;
		}
	}
	if (img->bit == 15) {
		int x, y;
		for (y = 0; y < img->height; y++) {
			for (x = 0; x < img->width; x++) {
				r = *src16++;
				b = (r >> 10) << 3; g = ((r >> 5) & 31) << 3; r = (r & 31) << 3;
				r += aR; g += aG; b += aB;
				r = r * mulR / 255;
				g = g * mulG / 255;
				b = b * mulB / 255;
				if (r < 0) r = 0; if (r > 255) r = 255;
				if (g < 0) g = 0; if (g > 255) g = 255;
				if (b < 0) b = 0; if (b > 255) b = 255;
				dst[x] = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
			}
			dst += 512;
		}
	}
}

void image_put_light(int x0, int y0, IMAGE *img, int fade, int add, int transp_col, int smoothing)
{
	unsigned short buffer[64 * 64], buffer2[64 * 64], buffer3[64 * 64];
	unsigned short *dst = (unsigned short *)pgGetVramAddr(x0, y0);
	unsigned char *src = img->pixels;
	s32 r, g, b, fadeR, fadeG, fadeB, aR, aG, aB;
	int col1, col2, col3, col4, col0;
	int j, px, py;
	fadeB = (fade >> 0) & 0xFF;
	fadeG = (fade >> 8) & 0xFF;
	fadeR = (fade >> 16) & 0xFF;
	aB = (add >> 0) & 0xFF;
	aG = (add >> 8) & 0xFF;
	aR = (add >> 16) & 0xFF;

	memset(buffer, 0, 64 * 64 * 2);
	memset(buffer2, 0, 64 * 64 * 2);

	if (img->bit == 24) {
		int x, y;
		for (y = 0; y < 48; y++) {
			dst = &buffer[(y + 8) * 64 + 8];
			for (x = 0; x < 48; x++) {
				r = *src++; g = *src++; b = *src++;
				if (((r << 16) | (g << 8) | b) != transp_col) {
					r += aR - fadeR; g += aG - fadeG; b += aB - fadeB;
					if (r < 0) r = 0; if (r > 255) r = 255;
					if (g < 0) g = 0; if (g > 255) g = 255;
					if (b < 0) b = 0; if (b > 255) b = 255;
					dst[x] = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
				}
			}
		}
		memcpy(buffer3, buffer, 64 * 64 * 2);

		dst = (unsigned short *)pgGetVramAddr(x0, y0);
		for (py = 0 + 8; py < 48 + 8; py++)
		for (px = 0 + 8; px < 48 + 8; px++) {
			if (buffer[py * 64 + px]) {
				dst[py * LINESIZE + px] = buffer[py * 64 + px];
			}
		}

		for (j = smoothing; j; j--) {
			for (py = 1; py < 63; py++) {
				for (px = 1; px < 63; px++) {
					col0 = buffer[py * 64 + px];
					col1 = buffer[py * 64 + px + 1];
					col2 = buffer[py * 64 + px - 1];
					col3 = buffer[(py + 1) * 64 + px];
					col4 = buffer[(py - 1) * 64 + px];
					r = (((col0 & 31) + (col1 & 31) + (col2 & 31) + (col3 & 31) + (col4 & 31)) / 4);
					g = (((col0 & (31 << 5)) + (col1 & (31 << 5)) + (col2 & (31 << 5)) + (col3 & (31 << 5)) + (col4 & (31 << 5))) / 4);
					b = (((col0 & (31 << 10)) + (col1 & (31 << 10)) + (col2 & (31 << 10)) + (col3 & (31 << 10)) + (col4 & (31 << 10))) / 4);
					if (r > 31) r = 31;
					if (g > (31 << 5)) g = 31 << 5;
					if (b > (31 << 10)) b = 31 << 10;
					r &= 31; g &= 31 << 5; b &= 31 << 10;
					buffer2[py * 64 + px] = r | g | b;
				}
			}
			memcpy(buffer, buffer2, 64 * 64 * 2);
		}

		dst = (unsigned short *)pgGetVramAddr(x0, y0);
		for (py = 0; py < 64; py++)
		for (px = 0; px < 64; px++) if (buffer[py * 64 + px]) {
			col0 = dst[LINESIZE * py + px];
			if (!col0) dst[LINESIZE * py + px] = buffer[py * 64 + px];
			else {
				col1 = buffer[py * 64 + px];
				r = (col0 & 31) * 2 + (col1 & 31);
				g = (col0 & (31 << 5)) * 2 + (col1 & (31 << 5));
				b = (col0 & (31 << 10)) * 2 + (col1 & (31 << 10));
				r /= 2; g /= 2; b /= 2;
				if (r > 31) r = 31;
				if (g > (31 << 5)) g = 31 << 5;
				if (b > (31 << 10)) b = 31 << 10;
				r &= 31; g &= 31 << 5; b &= 31 << 10;
				dst[LINESIZE * py + px] = r | g | b;
			}
		}
	}
}

void image_put(int x0, int y0, IMAGE *img, int fade, int add, int transp_col, int sz)
{
	unsigned short *dst = (unsigned short *)pgGetVramAddr(x0, y0);
	unsigned char *src = img->pixels;
	unsigned short pal[256];
	s32 r, g, b, fadeR, fadeG, fadeB, aR, aG, aB;
	int i;
	fadeB = (fade >> 0) & 0xFF;
	fadeG = (fade >> 8) & 0xFF;
	fadeR = (fade >> 16) & 0xFF;
	aB = (add >> 0) & 0xFF;
	aG = (add >> 8) & 0xFF;
	aR = (add >> 16) & 0xFF;

	if (img->bit == 8) {
		for (i = 0; i < img->n_palette; i++) {
			r = (s32)(img->palette[i].r) - fadeR + aR; if (r < 0) r = 0; if (r > 255) r = 255;
			g = (s32)(img->palette[i].g) - fadeG + aG; if (g < 0) g = 0; if (g > 255) g = 255;
			b = (s32)(img->palette[i].b) - fadeB + aB; if (b < 0) b = 0; if (b > 255) b = 255;
			pal[i] = RGB(r, g, b);
		}
		int x, y;
		for (y = 0; y < img->height; y++) {
			for (x = 0; x < img->width; x++) {
				if (*src != transp_col) dst[x] = pal[*src];
				src++;
			}
			dst += 512;
		}
	}
	if (img->bit == 24) {
		u32 x, y;
		for (y = 0; y < img->height; y++) {
			dst = (unsigned short *)pgGetVramAddr(x0, y0 + y * sz / 256);
			for (x = 0; x < img->width; x++) {
				r = *src++; g = *src++; b = *src++;
				if (((r << 16) | (g << 8) | b) != transp_col) {
					r += aR - fadeR; g += aG - fadeG; b += aB - fadeB;
					if (r < 0) r = 0; if (r > 255) r = 255;
					if (g < 0) g = 0; if (g > 255) g = 255;
					if (b < 0) b = 0; if (b > 255) b = 255;
					dst[x * sz / 256] = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
				}
			}
		}
	}
}

void ErrorMsg(const char *msg)
{
	pgFillAllvram(0);
	pgScreenFrame(1, 0);
	pgPrintCenter(11, (15 << 10) | (31 << 5) | 31, msg);
	pgwaitPress();
}