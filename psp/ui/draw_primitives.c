// Draw primitives extracted from psp/pg.c.

#include "psp.h"
#include <string.h>

#include "pg.h"
#include "display_hal.h"
#include "draw_primitives.h"

#define pg_vramtop ((char *)0x04000000)

void pgDrawFrame(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2, unsigned long color)
{
	char *vptr0;
	unsigned long i;

	vptr0 = pgGetVramAddr(0, 0);
	for (i = x1; i <= x2; i++) {
		((unsigned short *)vptr0)[i * PIXELSIZE + y1 * LINESIZE] = color;
		((unsigned short *)vptr0)[i * PIXELSIZE + y2 * LINESIZE] = color;
	}
	for (i = y1; i <= y2; i++) {
		((unsigned short *)vptr0)[x1 * PIXELSIZE + i * LINESIZE] = color;
		((unsigned short *)vptr0)[x2 * PIXELSIZE + i * LINESIZE] = color;
	}
}

void pgFillBox(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2, unsigned long color)
{
	char *vptr0;
	unsigned long i, j;

	vptr0 = pgGetVramAddr(0, 0);
	for (i = y1; i <= y2; i++) {
		for (j = x1; j <= x2; j++) {
			((unsigned short *)vptr0)[j * PIXELSIZE + i * LINESIZE] = color;
		}
	}
}

void pgFillBoxHalfer(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2)
{
	char *vptr0;
	unsigned long i, j;
	unsigned long color;

	vptr0 = pgGetVramAddr(0, 0);
	for (i = y1; i <= y2; i++) {
		for (j = x1; j <= x2; j++) {
			color = ((unsigned short *)vptr0)[j * PIXELSIZE + i * LINESIZE];
			((unsigned short *)vptr0)[j * PIXELSIZE + i * LINESIZE] =
				((((color >> 10) & 31) >> 1) << 10) |
				((((color >> 5) & 31) >> 1) << 5) |
				((color & 31) >> 1);
		}
	}
}

void pgFillvram(unsigned long color)
{
	char *vptr0;
	unsigned long i;

	vptr0 = pgGetVramAddr(0, 0);
	for (i = 0; i < FRAMESIZE / 2; i++) {
		*(unsigned short *)vptr0 = color;
		vptr0 += PIXELSIZE * 2;
	}
}

void pgFillAllvram(unsigned long color)
{
	u32 *vptr0;
	unsigned long i;
	u32 px = (u32)(color & 0xFFFFu);
	px |= (px << 16);

	vptr0 = (u32 *)((u8 *)pg_vramtop + 0x40000000);
	for (i = 0; i < (2 * FRAMESIZE) / 4; i++) {
		*vptr0++ = px;
	}
}