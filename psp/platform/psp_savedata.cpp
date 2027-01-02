#include "psp_savedata.h"

#include <string.h>

#include <pspkernel.h>
#include <pspdisplay.h>

#include "psp.h"
#include "snes9x.h"
#include "memmap.h"
#include "port.h"
#include "cheats.h"

#include "core/savedata_layout.h"

extern "C" {
extern char LaunchDir[];
extern char SaveDir[256];
extern "C" const char *S9xGetSaveFilename(const char *ext);
}

extern "C" void checkdirs(void) {
	int i;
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

	/* Auto-create <LaunchDir>/SAVES silently without prompting the user. */
	savedata_layout_join(SaveDir, 256, LaunchDir, "/SAVES");
	sceIoMkdir(SaveDir, 0777);
	i = sceIoDopen(SaveDir);
	if (i >= 0) {
		sceIoDclose(i);
		return;
	}

	/* Fallback: ms0:/PSP/SAVEDATA/S9XTYLSAVES (or ef0: on PSP Go). */
	savedata_layout_default_saves(SaveDir, 256);
	sceIoMkdir("ms0:/PSP/SAVEDATA", 0777);
	sceIoMkdir(SaveDir, 0777);
	i = sceIoDopen(SaveDir);
	if (i >= 0) {
		sceIoDclose(i);
		return;
	}
	if (savedata_layout_try_ef0(SaveDir, 256)) {
		sceIoMkdir("ef0:/PSP/SAVEDATA", 0777);
		sceIoMkdir(SaveDir, 0777);
		i = sceIoDopen(SaveDir);
		if (i >= 0) {
			sceIoDclose(i);
			return;
		}
	}
	/* Last resort: keep <LaunchDir>/SAVES as target path. */
	savedata_layout_join(SaveDir, 256, LaunchDir, "/SAVES");
}

extern "C" void os9x_savecheats(void) {
	S9xSaveCheatFile((char *)S9xGetSaveFilename(".cht"));
}
