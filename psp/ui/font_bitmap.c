// Font bitmap rendering extracted from psp/pg.c (crisp 1:1, pg_shadow = 0 by default).
#include <string.h>
#include "font_bitmap.h"
#ifndef HOST_TEST_BUILD
#include "psp.h"
#include "pg.h"
#include "display_hal.h"
#include "draw_primitives.h"
#endif
/* Crisp ShadowGBA-style bitmap rendering: no drop shadow, no antialias blur. */
int pg_shadow = 0;
int pg_init_with_bg = 0;
/* Font data provided by separately compiled assets. */
extern const unsigned char font[];
extern const unsigned char hankaku_font12[];
extern const unsigned char latin1_font12[96 * 12];
extern const unsigned short zenkaku_font12[82548];
#ifndef HOST_TEST_BUILD
static void pgPutChar(unsigned long x, unsigned long y, unsigned long color,
	unsigned long bgcolor, unsigned char ch, char drawfg, char drawbg, char mag)
{
	char *vptr0;
	char *vptr;
	unsigned char *cfont;
	unsigned long cx, cy;
	unsigned long b;
	char mx, my;
	if (ch > 255) return;
	cfont = (unsigned char *)font + ch * 8;
	vptr0 = pgGetVramAddr(x, y);
	for (cy = 0; cy < 8; cy++) {
		for (my = 0; my < mag; my++) {
			vptr = vptr0;
			b = 0x80;
			for (cx = 0; cx < 8; cx++) {
				for (mx = 0; mx < mag; mx++) {
					if ((*cfont & b) != 0) {
						if (drawfg) *(unsigned short *)vptr = (unsigned short)color;
					} else {
						if (drawbg) *(unsigned short *)vptr = (unsigned short)bgcolor;
					}
					vptr += PIXELSIZE * 2;
				}
				b = b >> 1;
			}
			vptr0 += LINESIZE * 2;
		}
		cfont++;
	}
}
static void Draw_Char_Hankaku(int x, int y, unsigned char c, int col,
	unsigned short *vbuff, int pitch, int init_with_bg)
{
	unsigned short *vr;
	unsigned char *fnt;
	unsigned char pt;
	unsigned char ch;
	int x1, y1;
	(void)init_with_bg;
	ch = c;
	if (ch < 0x20) ch = 0;
	else if (ch < 0x80) ch -= 0x20;
	else if (ch < 0xa0) ch = 0;
	else ch -= 0x40;
	fnt = (unsigned char *)&hankaku_font12[ch * 12];
	if (vbuff) vr = &vbuff[y * pitch + x];
	else { vr = (unsigned short *)pgGetVramAddr(x, y); pitch = LINESIZE; }
	for (y1 = 0; y1 < 12; y1++) {
		pt = *fnt++;
		for (x1 = 0; x1 < 6; x1++) {
			if (pt & 1)
				vr[y1 * pitch + x1] = (unsigned short)col;
			pt = pt >> 1;
		}
	}
}

static void Draw_Char_Latin1(int x, int y, unsigned char code, int col,
	unsigned short *vbuff, int pitch)
{
	unsigned short *vr;
	const unsigned char *fnt;
	unsigned char pt;
	int x1, y1;
	if (code < 0xA0) return;
	fnt = &latin1_font12[(code - 0xA0) * 12];
	if (vbuff) vr = &vbuff[y * pitch + x];
	else { vr = (unsigned short *)pgGetVramAddr(x, y); pitch = LINESIZE; }
	for (y1 = 0; y1 < 12; y1++) {
		pt = *fnt++;
		for (x1 = 0; x1 < 6; x1++) {
			if (pt & 1)
				vr[y1 * pitch + x1] = (unsigned short)col;
			pt = pt >> 1;
		}
	}
}

#endif

long pg_sjis_to_zenkaku_index(unsigned char u, unsigned char d, long max_glyphs)
{
	static const unsigned short font404[] = {
		0xA2AF, 11, 0xA2C2, 8, 0xA2D1, 11, 0xA2EB, 7,
		0xA2FA, 4, 0xA3A1, 15, 0xA3BA, 7, 0xA3DB, 6,
		0xA3FB, 4, 0xA4F4, 11, 0xA5F7, 8, 0xA6B9, 8,
		0xA6D9, 38, 0xA7C2, 15, 0xA7F2, 13, 0xA8C1, 720,
		0xCFD4, 43, 0xF4A5, 1030, 0, 0
	};
	unsigned short code;
	long n;
	int j;

	code = (unsigned short)((u << 8) + d);
	if (code >= 0xE000) code -= 0x4000;
	code = (unsigned short)(((((code >> 8) & 0xFF) - 0x81) << 9) + (code & 0x00FF));
	if ((code & 0x00FF) >= 0x80) code--;
	if ((code & 0x00FF) >= 0x9E) code += 0x62;
	else code -= 0x40;
	code += 0x2121 + 0x8080;

	n = (long)(((code >> 8) & 0xFF) - 0xA1) * (0xFF - 0xA1)
		+ (long)(code & 0xFF) - 0xA1;
	j = 0;
	while (font404[j]) {
		if (code >= font404[j]) {
			if (code <= font404[j] + font404[j + 1] - 1) {
				return -1;
			}
			n -= font404[j + 1];
		}
		j += 2;
	}
	if (n < 0 || n >= max_glyphs) {
		return -1;
	}
	return n;
}

#ifndef HOST_TEST_BUILD
static void Draw_Char_Zenkaku(int x, int y, unsigned char u, unsigned char d,
	int col, unsigned short *vbuff, int pitch, int init_with_bg)
{
	unsigned short *vr;
	unsigned short *fnt;
	unsigned short pt;
	int x1, y1;
	long n;

	(void)init_with_bg;
	n = pg_sjis_to_zenkaku_index(u, d, (long)(sizeof(zenkaku_font12) / sizeof(zenkaku_font12[0]) / 12));
	if (n < 0) return;
	fnt = (unsigned short *)&zenkaku_font12[n * 12];

	if (vbuff) vr = &vbuff[y * pitch + x];
	else { vr = (unsigned short *)pgGetVramAddr(x, y); pitch = LINESIZE; }

	for (y1 = 0; y1 < 12; y1++) {
		pt = *fnt++;
		for (x1 = 0; x1 < 12; x1++) {
			if (pt & 1)
				vr[y1 * pitch + x1] = (unsigned short)col;
			pt = pt >> 1;
		}
	}
}

static int pg_shadow_light = 0;

static int mh_print_buff(int x, int y, int Mx, int My, const char *str, int col,
	unsigned short *vbuff, int pitch)
{
	unsigned char ch = 0, bef = 0;
	pg_shadow_light = (((col & 31) + ((col >> 5) & 31) + ((col >> 10) & 31)) < 20) ? 1 : 0;

	while (*str != 0) {
		ch = *str++;
		if (bef != 0) {
			if ((x + 12 <= Mx) && (y + 12 <= My) && (x >= 0) && (y >= 0)) {
				Draw_Char_Zenkaku(x, y, bef, ch, col, vbuff, pitch, pg_init_with_bg);
			}
			x += 12;
			bef = 0;
		} else if ((ch == 0xC2 || ch == 0xC3) &&
			((unsigned char)str[0] >= 0x80 && (unsigned char)str[0] <= 0xBF)) {
			unsigned char next = (unsigned char)*str++;
			unsigned char latin1 = (unsigned char)(((ch & 0x03) << 6) | (next & 0x3F));
			if (latin1 >= 0xA0) {
				if ((x + 6 <= Mx) && (y + 12 <= My) && (x >= 0) && (y >= 0)) {
					Draw_Char_Latin1(x, y, latin1, col, vbuff, pitch);
				}
				x += 6;
			}
		} else {
			if (((ch >= 0x80) && (ch < 0xa0)) || (ch >= 0xe0)) {
				bef = ch;
			} else {
				if ((x + 6 <= Mx) && (y + 12 <= My) && (x >= 0) && (y >= 0)) {
					Draw_Char_Hankaku(x, y, ch, col, vbuff, pitch, pg_init_with_bg);
				}
				x += 6;
			}
		}
	}
	return x;
}

void mh_print(int x, int y, const char *str, int col)
{
	mh_print_buff(x, y, 480, 272, str, col, NULL, 0);
}

void mh_printLimit(int x, int y, int Mx, int My, const char *str, int col)
{
	mh_print_buff(x, y, Mx, My, str, col, NULL, 0);
}

void mh_print_light(int x, int y, const char *str, int col, int smoothing)
{
	(void)smoothing;
	mh_print(x, y, str, col);
}

void mh_printSel(int x, int y, const char *str, int col)
{
	pgFillBoxHalfer(4, y, 456, y + 8);
	mh_print(x, y, str, col);
}

void mh_printSel_light(int x, int y, const char *str, int col, int smoothing)
{
	pgFillBoxHalfer(4, y, 456, y + 8);
	mh_print_light(x, y, str, col, smoothing);
}

int mh_length(const char *str)
{
	unsigned char ch = 0, bef = 0;
	int len = 0;
	while (*str != 0) {
		ch = *str++;
		if (bef != 0) {
			len += 12;
			bef = 0;
		} else if ((ch == 0xC2 || ch == 0xC3) &&
			((unsigned char)str[0] >= 0x80 && (unsigned char)str[0] <= 0xBF)) {
			str++;
			len += 6;
		} else {
			if (((ch >= 0x80) && (ch < 0xa0)) || (ch >= 0xe0)) {
				bef = ch;
			} else {
				len += 6;
			}
		}
	}
	return len;
}

int mh_trimlength(const char *str)
{
	unsigned char ch = 0, bef = 0;
	int len = 0;
	int old_pos = 0, pos = 0;

	while (*str != 0) {
		ch = *str++;
		pos++;
		if (bef != 0) {
			len += 12;
			if (len > 480) return old_pos;
			old_pos = pos;
			bef = 0;
		} else if ((ch == 0xC2 || ch == 0xC3) &&
			((unsigned char)str[0] >= 0x80 && (unsigned char)str[0] <= 0xBF)) {
			str++;
			pos++;
			len += 6;
			if (len > 480) return old_pos;
			old_pos = pos;
		} else {
			if (((ch >= 0x80) && (ch < 0xa0)) || (ch >= 0xe0)) {
				bef = ch;
			} else {
				len += 6;
				if (len > 480) return old_pos;
				old_pos = pos;
			}
		}
	}
	return len;
}

void mh_printCenter(unsigned long y, const char *str, unsigned long color)
{
	unsigned long x = (480 - mh_length(str)) >> 1;
	mh_print(x, y, str, color);
}

void pgPrint(unsigned long x, unsigned long y, unsigned long color, const char *str)
{
	while (*str != 0 && x < CMAX_X && y < CMAX_Y) {
		pgPutChar(x * 8, y * 8, color, 0, *str, 1, 0, 1);
		str++;
		x++;
		if (x >= CMAX_X) {
			x = 0;
			y++;
		}
	}
}

void pgPrintCenter(unsigned long y, unsigned long color, const char *str)
{
	unsigned long x = (480 - strlen(str) * 8) >> 4;
	while (*str != 0 && x < CMAX_X && y < CMAX_Y) {
		pgPutChar(x * 8, y * 8, color, 0, *str, 1, 0, 1);
		str++;
		x++;
		if (x >= CMAX_X) {
			x = 0;
			y++;
		}
	}
}

void pgPrintSel(unsigned long x, unsigned long y, unsigned long color, char *str)
{
	char *str2;
	int xm, ym;

	xm = x; ym = y;
	str2 = str;
	while (*str != 0 && xm < CMAX_X && ym < CMAX_Y) {
		str++;
		xm++;
		if (xm >= CMAX_X) {
			xm = 0;
			ym++;
		}
	}
	pgFillBoxHalfer(16, y * 8, 464, ym * 8 + 8);
	pgPrint(x, y, color, str2);
}

void pgPrintBG(unsigned long x, unsigned long y, unsigned long color, const char *str)
{
	while (*str != 0 && x < CMAX_X && y < CMAX_Y) {
		pgPutChar(x * 8, y * 8, color, 0, *str, 1, 1, 1);
		str++;
		x++;
		if (x >= CMAX_X) {
			x = 0;
			y++;
		}
	}
}

void pgPrintBGRev(unsigned long x, unsigned long y, unsigned long color, const char *str)
{
	pg_drawframe ^= 1;
	while (*str != 0 && x < CMAX_X && y < CMAX_Y) {
		pgPutChar(x * 8, y * 8, color, 0, *str, 1, 1, 1);
		str++;
		x++;
		if (x >= CMAX_X) {
			x = 0;
			y++;
		}
	}
	pg_drawframe ^= 1;
}

void pgPrintAllBG(unsigned long x, unsigned long y, unsigned long color, const char *str)
{
	while (*str != 0 && x < CMAX_X && y < CMAX_Y) {
		pgPutChar(x * 8, y * 8, color, 0, *str, 1, 1, 1);
		pg_drawframe ^= 1;
		pgPutChar(x * 8, y * 8, color, 0, *str, 1, 1, 1);
		pg_drawframe ^= 1;
		str++;
		x++;
		if (x >= CMAX_X) {
			x = 0;
			y++;
		}
	}
}

void pgPrint4(unsigned long x, unsigned long y, unsigned long color, unsigned long color2, const char *str)
{
	while (*str != 0 && x < CMAX4_X && y < CMAX4_Y) {
		pgPutChar(x * 32, y * 32, color, 0, *str, 1, 0, 4);
		pgPutChar(x * 32 + 1, y * 32 + 1, color, 0, *str, 1, 0, 4);
		pgPutChar(x * 32 + 2, y * 32 + 2, color, 0, *str, 1, 0, 4);
		pgPutChar(x * 32 + 3, y * 32 + 3, color, 0, *str, 1, 0, 4);
		pgPutChar(x * 32 + 4, y * 32 + 4, color2, 0, *str, 1, 0, 4);
		str++;
		x++;
		if (x >= CMAX4_X) {
			x = 0;
			y++;
		}
	}
}

void pgPrintDec(int x, int y, short col, unsigned int dec)
{
	char string[12];
	int i, a;

	for (i = 0; i < 11; i++) {
		a = dec % 10;
		dec /= 10;
		string[10 - i] = 0x30 + a;
	}
	string[i] = 0;
	a = 0;
	while ((string[a] == '0') && (a < i - 1)) a++;
	pgPrint(x, y, col, string + a);
}

#endif
