// Input HAL extracted from psp/pg.c / psp/filer.c.

#include "psp.h"
#include <pspctrl.h>
#include <string.h>

#include "pg.h"
#include "input_hal.h"

unsigned long new_pad = 0;
unsigned long old_pad = 0;

int get_pad(void)
{
	SceCtrlData paddata;

	memset(&paddata, 0, sizeof(paddata));

	sceCtrlPeekBufferPositive(&paddata, 1);
	/* Analog pad state */
	if (paddata.Ly >= 0xD0) paddata.Buttons |= PSP_CTRL_DOWN;
	if (paddata.Ly <= 0x30) paddata.Buttons |= PSP_CTRL_UP;
	if (paddata.Lx <= 0x30) paddata.Buttons |= PSP_CTRL_LEFT;
	if (paddata.Lx >= 0xD0) paddata.Buttons |= PSP_CTRL_RIGHT;

	paddata.Buttons &= ALL_PAD_BUTTONS;

	return paddata.Buttons;
}

int get_pad2(int *lx, int *ly)
{
	SceCtrlData paddata;

	memset(&paddata, 0, sizeof(paddata));

	sceCtrlPeekBufferPositive(&paddata, 1);
	if (lx) *lx = paddata.Lx;
	if (ly) *ly = paddata.Ly;

	paddata.Buttons &= ALL_PAD_BUTTONS;

	return paddata.Buttons;
}

void pgwaitPress(void)
{
	while (get_pad() & ALL_PAD_BUTTONS) ;
	while (!get_pad()) ;
	while (get_pad() & ALL_PAD_BUTTONS) ;
}