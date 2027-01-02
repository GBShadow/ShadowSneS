#include "psp_settings_io.h"

#include <stdio.h>
#include <string.h>

#include "psp.h"
#include "snes9x.h"
#include "port.h"
#include "memmap.h"
#include "ppu.h"
#include "gfx.h"

extern int os9x_apu_ratio;
extern int os9x_audio_volume;
extern int os9x_autofire_preset;
extern int os9x_hack;
extern int os9x_sndfreq;
extern int os9x_padindex;
extern int os9x_inputs[32];
extern int os9x_inputs_analog;
extern int os9x_apuenabled;
extern int os9x_softrendering;
extern int os9x_fskipvalue;
extern int os9x_speedlimit;
extern int os9x_vsync;
extern int os9x_showfps;
extern int os9x_cpuclock;
extern int os9x_render;
extern int os9x_smoothing;
extern int os9x_OBJ;
extern int os9x_BG0;
extern int os9x_BG1;
extern int os9x_BG2;
extern int os9x_BG3;
extern int os9x_easy;
extern int os9x_fastsprite;
extern uint32 os9x_gammavalue;
extern int os9x_forcepal_ntsc;
extern int os9x_autosavetimer;
extern int os9x_autosavesram;
extern int os9x_screenTop;
extern int os9x_screenLeft;
extern int os9x_screenWidth;
extern int os9x_screenHeight;
extern int os9x_fpslimit;
extern int os9x_SA1_exec;
extern uint32 os9x_autofskip_MaxSkipFrames;
extern int os9x_menumusic;
extern int os9x_menufx;
extern int os9x_usballowed;
extern int os9x_autostart;
extern int os9x_osk;
extern int os9x_menupadbeep;
extern char LaunchDir[];
extern char romPath[];
extern char lastRom[];
extern int bg_img_num;
extern const char **s9xTYL_msg;

void check_settings(void) {
	if (os9x_apu_ratio < 16)
		os9x_apu_ratio = 192;
	if (os9x_apu_ratio > 512)
		os9x_apu_ratio = 192;
	if (os9x_audio_volume < 0)
		os9x_audio_volume = 0;
	if (os9x_audio_volume > 100)
		os9x_audio_volume = 100;
	if (os9x_autofire_preset < 0 || os9x_autofire_preset > 5)
		os9x_autofire_preset = 0;
	os9x_hack = os9x_hack & (PPU_IGNORE_FIXEDCOLCHANGES | PPU_IGNORE_WINDOW | PPU_IGNORE_ADDSUB | PPU_IGNORE_PALWRITE | GFX_FASTMODE7 | HIRES_FIX);
	if ((os9x_sndfreq != 11025) && (os9x_sndfreq != 22050) && (os9x_sndfreq != 33075) && (os9x_sndfreq != 44100))
		os9x_sndfreq = 44100;
	if (os9x_padindex < 0 || os9x_padindex > 5)
		os9x_padindex = 0;
#ifndef HOME_HOOK
	{
		int i;
		for (i = 0; i < PSP_BUTTONS_TOTAL; i++)
			if (os9x_inputs[i] == OS9X_MENUACCESS)
				break;
		if (i == PSP_BUTTONS_TOTAL)
			os9x_inputs[PSP_TL_TR] = OS9X_MENUACCESS;
		if ((i >= PSP_AUP) && (i <= PSP_ARIGHT)) {
			if (!os9x_inputs_analog)
				os9x_inputs[PSP_TL_TR] = OS9X_MENUACCESS;
		}
	}
#endif
}

/* crc = 0 for default */
extern "C" int save_rom_settings(int game_crc32, const char *name) {
	FILE *f;
	char tmp_str[256];
	int l;
	if (game_crc32)
		snprintf(tmp_str, sizeof(tmp_str), "%s/PROFILES/s9xTYL_%08X.ini", LaunchDir, game_crc32);
	else
		snprintf(tmp_str, sizeof(tmp_str), "%s/PROFILES/s9xTYL_default.ini", LaunchDir);
	f = fopen(tmp_str, "wb");
	if (!f) {
		ErrorMsg("cannot save settings");
		return -1;
	}
	l = (VERSION_MAJOR << 16) | VERSION_MINOR;
	fwrite(&l, 1, 4, f);
	fwrite(&os9x_apuenabled, 1, 4, f);
	fwrite(&os9x_sndfreq, 1, 4, f);
	fwrite(&os9x_softrendering, 1, 4, f);
	fwrite(&os9x_fskipvalue, 1, 4, f);
	fwrite(&os9x_speedlimit, 1, 4, f);
	fwrite(&os9x_vsync, 1, 4, f);
	fwrite(&os9x_showfps, 1, 4, f);
	fwrite(&os9x_cpuclock, 1, 4, f);
	fwrite(&os9x_render, 1, 4, f);
	fwrite(&os9x_smoothing, 1, 4, f);
	fwrite(&os9x_OBJ, 1, 4, f);
	fwrite(&os9x_BG0, 1, 4, f);
	fwrite(&os9x_BG1, 1, 4, f);
	fwrite(&os9x_BG2, 1, 4, f);
	fwrite(&os9x_BG3, 1, 4, f);
	fwrite(&os9x_easy, 1, 4, f);
	fwrite(&os9x_fastsprite, 1, 4, f);
	fwrite(&os9x_gammavalue, 1, 4, f);
	fwrite(&os9x_hack, 1, 4, f);
	fwrite(&os9x_forcepal_ntsc, 1, 4, f);
	fwrite(&os9x_autosavetimer, 1, 4, f);
	fwrite(&os9x_inputs[0], 1, 32 * 4, f);
	strncpy(tmp_str, name, 63);
	tmp_str[63] = 0;
	fwrite(tmp_str, 1, 64, f);
	fwrite(&os9x_autosavesram, 1, 4, f);
	fwrite(&os9x_screenTop, 1, 4, f);
	fwrite(&os9x_screenLeft, 1, 4, f);
	fwrite(&os9x_screenWidth, 1, 4, f);
	fwrite(&os9x_screenHeight, 1, 4, f);
	fwrite(&os9x_apu_ratio, 1, 4, f);
	fwrite(&os9x_padindex, 1, 4, f);
	fwrite(&os9x_inputs_analog, 1, 4, f);
	fwrite(&os9x_fpslimit, 1, 4, f);
	fwrite(&os9x_SA1_exec, 1, 4, f);
	fwrite(&os9x_autofskip_MaxSkipFrames, 1, 4, f);
	fwrite(&os9x_audio_volume, 1, 4, f);
	fwrite(&os9x_autofire_preset, 1, 4, f);
	fclose(f);
	return 0;
}

extern "C" int load_rom_settings(int game_crc32) {
	FILE *f;
	char tmp_str[256], rom_name[64];
	int l;
	if (game_crc32)
		snprintf(tmp_str, sizeof(tmp_str), "%s/PROFILES/s9xTYL_%08X.ini", LaunchDir, game_crc32);
	else
		snprintf(tmp_str, sizeof(tmp_str), "%s/PROFILES/s9xTYL_default.ini", LaunchDir);
	f = fopen(tmp_str, "rb");
	if (!f) {
		return -1;
	}
	if (fread(&l, 1, 4, f) != 4) {
		fclose(f);
		return -3;
	}
	if (l < ((VERSION_MAJOR_COMP << 16) | VERSION_MINOR_COMP)) {
		msgBoxLines(s9xTYL_msg[SETTINGS_IGNORED], 20);
		fclose(f);
		return -2;
	}

#define READ_SETTING(a)                      \
	do {                                     \
		if (fread(&l, 1, 4, f) == 4)         \
			a = l;                           \
		else {                               \
			fclose(f);                       \
			check_settings();                \
			return -3;                       \
		}                                    \
	} while (0)

#define READ_SETTING_SIZE(buff, sz)          \
	do {                                     \
		if (fread(tmp_str, 1, sz, f) == sz) \
			memcpy(buff, tmp_str, sz);       \
		else {                               \
			fclose(f);                       \
			check_settings();                \
			return -3;                       \
		}                                    \
	} while (0)

	READ_SETTING(os9x_apuenabled);
	READ_SETTING(os9x_sndfreq);
	READ_SETTING(os9x_softrendering);
	READ_SETTING(os9x_fskipvalue);
	READ_SETTING(os9x_speedlimit);
	READ_SETTING(os9x_vsync);
	READ_SETTING(os9x_showfps);
	READ_SETTING(os9x_cpuclock);
	READ_SETTING(os9x_render);
	READ_SETTING(os9x_smoothing);
	READ_SETTING(os9x_OBJ);
	READ_SETTING(os9x_BG0);
	READ_SETTING(os9x_BG1);
	READ_SETTING(os9x_BG2);
	READ_SETTING(os9x_BG3);
	READ_SETTING(os9x_easy);
	READ_SETTING(os9x_fastsprite);
	READ_SETTING(os9x_gammavalue);
	READ_SETTING(os9x_hack);
	READ_SETTING(os9x_forcepal_ntsc);
	READ_SETTING(os9x_autosavetimer);
	READ_SETTING_SIZE(&os9x_inputs[0], 32 * 4);
	READ_SETTING_SIZE(rom_name, 64);
	rom_name[63] = 0;
	READ_SETTING(os9x_autosavesram);
	READ_SETTING(os9x_screenTop);
	READ_SETTING(os9x_screenLeft);
	READ_SETTING(os9x_screenWidth);
	READ_SETTING(os9x_screenHeight);
	READ_SETTING(os9x_apu_ratio);
	READ_SETTING(os9x_padindex);
	READ_SETTING(os9x_inputs_analog);
	READ_SETTING(os9x_fpslimit);
	if (fread(&l, 1, 4, f) == 4)
		os9x_SA1_exec = l;
	if (fread(&l, 1, 4, f) == 4)
		os9x_autofskip_MaxSkipFrames = l;
	if (fread(&l, 1, 4, f) == 4)
		os9x_audio_volume = l;
	if (fread(&l, 1, 4, f) == 4)
		os9x_autofire_preset = l;
	fclose(f);

	check_settings();

	rom_name[63] = 0;
	snprintf(tmp_str, sizeof(tmp_str), s9xTYL_msg[SETTINGS_FOUND], rom_name);
	msgBoxLines(tmp_str, 30);
	return 0;

#undef READ_SETTING
#undef READ_SETTING_SIZE
}

extern "C" int save_settings(void) {
	FILE *f;
	char tmp_str[256];
	int l;
	snprintf(tmp_str, sizeof(tmp_str), "%s/s9xTYL.ini", LaunchDir);
	f = fopen(tmp_str, "wb");
	if (!f) {
		ErrorMsg("cannot save settings");
		return -1;
	}
	l = (VERSION_MAJOR << 16) | VERSION_MINOR;
	fwrite(&l, 1, 4, f);
	fwrite(romPath, 1, 256, f);
	fwrite(lastRom, 1, 256, f);
	fwrite(&os9x_menumusic, 1, 4, f);
	fwrite(&os9x_menufx, 1, 4, f);
	fwrite(&os9x_usballowed, 1, 4, f);
	fwrite(&bg_img_num, 1, 4, f);
	fwrite(&os9x_menupadbeep, 1, 4, f);
	fwrite(&os9x_autostart, 1, 4, f);
	fwrite(&os9x_osk, 1, 4, f);
	fclose(f);
	return 0;
}

extern "C" int load_settings(void) {
	FILE *f;
	char tmp_str[256];
	int l;
	snprintf(tmp_str, sizeof(tmp_str), "%s/s9xTYL.ini", LaunchDir);
	f = fopen(tmp_str, "rb");
	if (!f) {
		return -1;
	}
	if (fread(&l, 1, 4, f) != 4) {
		fclose(f);
		return -3;
	}
	if (l < ((VERSION_MAJOR_COMP << 16) | VERSION_MINOR_COMP)) {
		msgBoxLines(s9xTYL_msg[SETTINGS_IGNORED], 20);
		fclose(f);
		return -2;
	}

#define READ_SETTING(a)                      \
	do {                                     \
		if (fread(&l, 1, 4, f) == 4)         \
			a = l;                           \
		else {                               \
			fclose(f);                       \
			return -3;                       \
		}                                    \
	} while (0)

#define READ_SETTING_SIZE(buff, sz)          \
	do {                                     \
		if (fread(tmp_str, 1, sz, f) == sz) \
			memcpy(buff, tmp_str, sz);       \
		else {                               \
			fclose(f);                       \
			return -3;                       \
		}                                    \
	} while (0)

	READ_SETTING_SIZE(romPath, 256);
	romPath[255] = 0;
	READ_SETTING_SIZE(lastRom, 256);
	lastRom[255] = 0;
	READ_SETTING(os9x_menumusic);
	READ_SETTING(os9x_menufx);
	READ_SETTING(os9x_usballowed);
	READ_SETTING(bg_img_num);
	READ_SETTING(os9x_menupadbeep);
	if (fread(&l, 1, 4, f) == 4)
		os9x_autostart = l;
	if (fread(&l, 1, 4, f) == 4)
		os9x_osk = l;

	fclose(f);
	return 0;

#undef READ_SETTING
#undef READ_SETTING_SIZE
}
