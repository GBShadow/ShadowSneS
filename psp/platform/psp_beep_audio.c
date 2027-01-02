#include "psp_beep_audio.h"

#include <pspaudio.h>

#include "psp.h"

extern int os9x_menupadbeep;

static int snd_beep1_handle[6];
static int snd_beep1_current;
#include "../assets/snd_beep1.inc"
#include "../assets/snd_beep2.inc"

void os9x_beep_init(void) {
	int i;
	for (i = 0; i < 6; i++) {
		snd_beep1_handle[i] = sceAudioChReserve(-1, ((size_snd_beep2 - 44) / 8) & (~63), 0);
	}
	snd_beep1_current = 0;
}

void os9x_beep_deinit(void) {
	int i;
	for (i = 0; i < 6; i++) {
		sceAudioChRelease(snd_beep1_handle[i]);
	}
	snd_beep1_current = 0;
}

void os9x_beep1(void) {
	if (!os9x_menupadbeep)
		return;
	if (!sceAudioGetChannelRestLen(snd_beep1_handle[snd_beep1_current])) {
		sceAudioOutput(snd_beep1_handle[snd_beep1_current], MAXVOLUME / 12, (char *)(&(snd_beep1[44])));
		snd_beep1_current++;
		if (snd_beep1_current == 6)
			snd_beep1_current = 0;
	}
}

void os9x_beep2(void) {
	if (!os9x_menupadbeep)
		return;
	/*
	if (!sceAudioGetChannelRestLen(snd_beep2_handle[snd_beep2_current])) {
		sceAudioOutput(snd_beep2_handle[snd_beep2_current], MAXVOLUME / 12, (char *)(&(snd_beep2[44])));
		snd_beep2_current++;
		if (snd_beep2_current == 3)
			snd_beep2_current = 0;
	}
	*/
	if (!sceAudioGetChannelRestLen(snd_beep1_handle[snd_beep1_current])) {
		sceAudioOutput(snd_beep1_handle[snd_beep1_current], MAXVOLUME / 12, (char *)(&(snd_beep2[44])));
		snd_beep1_current++;
		if (snd_beep1_current == 6)
			snd_beep1_current = 0;
	}
}
