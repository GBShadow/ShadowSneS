#include "psp_savedata.h"

#include <string.h>

#include <pspkernel.h>
#include <pspdisplay.h>
#include <psputility.h>
#include <psputility_savedata.h>

#include "psp.h"
#include "snes9x.h"
#include "memmap.h"
#include "port.h"
#include "cheats.h"

#include "core/savedata_layout.h"
#include "savedata_res.h"

extern "C" {
extern char LaunchDir[];
extern char SaveDir[256];
extern const char **s9xTYL_msg;
extern "C" const char *S9xGetSaveFilename(const char *ext);
}

extern "C" void checkdirs(void) {
	int i;
	const char *src;
	char *dst;
	char profiles_path[256];

	savedata_layout_join(profiles_path, sizeof(profiles_path), LaunchDir, "/PROFILES");
	i = sceIoDopen(profiles_path);
	if (i < 0) {
		sceIoMkdir(profiles_path, 0777);
	} else {
		sceIoDclose(i);
	}

	if (savedata_layout_resolve_saves(SaveDir, 256, LaunchDir) == 1) {
		return;
	}

	msgBoxLines(s9xTYL_msg[ASK_SAVEDIR], 0);
	while (1) {
		i = get_pad();
		if (i)
			while (get_pad())
				pgWaitV();
		if (i & PSP_CTRL_CIRCLE) {
			src = LaunchDir;
			dst = SaveDir;
			while (*src)
				*dst++ = *src++;
			strcpy(dst, "/SAVES");
			sceIoMkdir(SaveDir, 0777);
			return;
		}
		if (i & PSP_CTRL_CROSS)
			break;
	}

	{
		SceUtilitySavedataParam savedata;
		memset(&savedata, 0, sizeof(SceUtilitySavedataParam));

		savedata.base.size = sizeof(SceUtilitySavedataParam);
		savedata.base.language = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
		savedata.base.buttonSwap = PSP_UTILITY_ACCEPT_CROSS;
		savedata.base.graphicsThread = 0x11;
		savedata.base.accessThread = 0x13;
		savedata.base.fontThread = 0x12;
		savedata.base.soundThread = 0x10;

		savedata.mode = PSP_UTILITY_SAVEDATA_AUTOSAVE;
		savedata.overwrite = 1;

		strcpy(savedata.gameName, "S9XTYL");
		strcpy(savedata.saveName, "SAVES");

		strcpy(savedata.sfoParam.title, "ShadowSneS");
		strcpy(savedata.sfoParam.savedataTitle, "Dados Salvos");
		strcpy(savedata.sfoParam.detail, "Saves SRAM (ShadowSneS)");
		savedata.sfoParam.parentalLevel = 1;

		savedata.pic1FileData.buf = pic1;
		savedata.pic1FileData.bufSize = size_pic1;
		savedata.pic1FileData.size = size_pic1;

		savedata.icon0FileData.buf = icon0;
		savedata.icon0FileData.bufSize = size_icon0;
		savedata.icon0FileData.size = size_icon0;

		savedata.icon1FileData.buf = NULL;
		savedata.icon1FileData.bufSize = 0;
		savedata.icon1FileData.size = 0;

		savedata.snd0FileData.buf = NULL;
		savedata.snd0FileData.bufSize = 0;
		savedata.snd0FileData.size = 0;

		savedata.focus = PSP_UTILITY_SAVEDATA_FOCUS_FIRSTEMPTY;

		sceUtilitySavedataInitStart(&savedata);

		while (1) {
			sceKernelDelayThread(4096);
			switch (sceUtilitySavedataGetStatus()) {
			case PSP_UTILITY_DIALOG_VISIBLE:
				sceUtilitySavedataUpdate(1);
				break;
			case PSP_UTILITY_DIALOG_QUIT:
				sceUtilitySavedataShutdownStart();
				i = sceIoDopen(SaveDir);
				if (i >= 0) {
					sceIoDclose(i);
					return;
				}
				*SaveDir = 'm';
				*(SaveDir + 1) = 's';
				return;
			}
		}
	}
}

extern "C" void os9x_savecheats(void) {
	S9xSaveCheatFile((char *)S9xGetSaveFilename(".cht"));
}
