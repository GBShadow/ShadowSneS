// Display HAL extracted from psp/pg.c (ERR-002: pg_cpu_fb + sceGuCopyImage).

#include "psp.h"
#include <pspgu.h>
#include <pspdisplay.h>
#include <pspkernel.h>
#include <string.h>

#include "pg.h"
#include "display_hal.h"

long pg_screenmode;
long pg_showframe;
long pg_drawframe = 0;

static int pg_menu_fb_mode = 0;
static unsigned short __attribute__((aligned(64))) pg_cpu_fb[LINESIZE * 272];
static unsigned int __attribute__((aligned(64))) pg_gu_list[64];

#define pg_vramtop ((char *)0x04000000)

void pgSetMenuFbMode(int enabled)
{
	if (!enabled && pg_menu_fb_mode) {
		/* Clear BOTH display buffers via GE DMA before returning to gameplay so no menu
		 * ghosting lingers on pillarbox sidebars (e.g. zoom 4/3) in PPSSPP. */
		memset(pg_cpu_fb, 0, sizeof(pg_cpu_fb));
		sceKernelDcacheWritebackRange(pg_cpu_fb, sizeof(pg_cpu_fb));
		sceGuStart(GU_DIRECT, pg_gu_list);
		sceGuCopyImage(GU_PSM_5551, 0, 0, 480, 272, LINESIZE, pg_cpu_fb,
		               0, 0, LINESIZE, (void *)0x04000000);
		sceGuCopyImage(GU_PSM_5551, 0, 0, 480, 272, LINESIZE, pg_cpu_fb,
		               0, 0, LINESIZE, (void *)(0x04000000 + FRAMESIZE));
		sceGuFinish();
		sceGuSync(0, 0);
	}
	pg_menu_fb_mode = enabled ? 1 : 0;
	if (pg_menu_fb_mode) {
		memset(pg_cpu_fb, 0, sizeof(pg_cpu_fb));
	}
}

char *pgGetVramAddr(unsigned long x, unsigned long y)
{
	if (pg_menu_fb_mode) {
		return (char *)(pg_cpu_fb + x + y * LINESIZE);
	}
	return pg_vramtop + pg_drawframe * FRAMESIZE + x * PIXELSIZE * 2 + y * LINESIZE * 2 + 0x40000000;
}

void pgCopyScreen(void)
{
	if (pg_menu_fb_mode) return;
	char *src, *dst;
	dst = pgGetVramAddr(0, 0);
	pg_drawframe ^= 1;
	src = pgGetVramAddr(0, 0);
	pg_drawframe ^= 1;
	memcpy(dst, src, FRAMESIZE);
}

void pgWaitVn(unsigned long count)
{
	for (; count > 0; --count) {
		sceDisplayWaitVblankStart();
	}
}

void pgWaitV(void)
{
	sceDisplayWaitVblankStart();
}

void pgScreenFrame(long mode, long frame)
{
	pg_screenmode = mode;
	frame = (frame ? 1 : 0);
	pg_showframe = frame;
	if (mode == 0) {
		/* screen off */
		pg_drawframe = frame;
		sceDisplaySetFrameBuf(0, 0, 0, 1);
	} else if (mode == 1) {
		/* show/draw same */
		pg_drawframe = frame;
		sceDisplaySetFrameBuf(pg_vramtop + (pg_showframe ? FRAMESIZE : 0), LINESIZE, PIXELSIZE, 1);
	} else if (mode == 2) {
		/* show/draw different */
		pg_drawframe = (frame ? 0 : 1);
		sceDisplaySetFrameBuf(pg_vramtop + (pg_showframe ? FRAMESIZE : 0), LINESIZE, PIXELSIZE, 1);
	}
}

void pgScreenFlip(void)
{
	unsigned int target_off;
	pg_showframe = pg_drawframe;
	pg_drawframe++;
	pg_drawframe &= 1;
	target_off = (unsigned int)(pg_showframe * FRAMESIZE);
	if (pg_menu_fb_mode) {
		/* Flush CPU RAM buffer and transfer via GE DMA so PPSSPP invalidates any
		 * stale GPU gameplay framebuffer (e.g. Zelda) immediately without resize. */
		sceKernelDcacheWritebackRange(pg_cpu_fb, sizeof(pg_cpu_fb));
		sceGuStart(GU_DIRECT, pg_gu_list);
		sceGuCopyImage(GU_PSM_5551, 0, 0, 480, 272, LINESIZE, pg_cpu_fb,
		               0, 0, LINESIZE, (void *)(0x04000000 + target_off));
		sceGuFinish();
		sceGuSync(0, 0);
	}
	sceDisplaySetFrameBuf(pg_vramtop + target_off, LINESIZE, PIXELSIZE, PSP_DISPLAY_SETBUF_NEXTFRAME);
}

void pgScreenFlipV(void)
{
	pgWaitV();
	pgScreenFlip();
}

void pgScreenFlipV2(void)
{
	pgWaitV();
	pgScreenFlip();
}