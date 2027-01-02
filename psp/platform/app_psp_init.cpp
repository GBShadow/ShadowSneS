#include "platform/app_module_common.h"

static int exit_callback(int arg1, int arg2, void *common) {
	(void)arg1;
	(void)arg2;
	(void)common;
	g_bLoop = 0;
	os9x_specialaction = 0;
	return 0;
}

static int power_callback(int unknown, int pwrflags, void *common) {
	(void)unknown;
	(void)common;
	if (pwrflags & (PSP_POWER_CB_POWER_SWITCH | PSP_POWER_CB_SUSPENDING)) {
		g_bSleep = 1;
	} else if (pwrflags & PSP_POWER_CB_RESUME_COMPLETE) {
		g_bSleep = 0;
	}
	return 0;
}

static int callback_thread(SceSize args, void *argp) {
	(void)args;
	(void)argp;
	int cbid = sceKernelCreateCallback("ShadowSneS Exit Callback", exit_callback, NULL);
	if (cbid >= 0) {
		sceKernelRegisterExitCallback(cbid);
	}
	cbid = sceKernelCreateCallback("ShadowSneS Power Callback", power_callback, NULL);
	if (cbid >= 0) {
		scePowerRegisterCallback(0, cbid);
	}
	sceKernelSleepThreadCB();
	return 0;
}

extern "C" int setup_callbacks(void) {
	int thid = sceKernelCreateThread("ShadowSneS Callback Thread", callback_thread, 0x11, 0xFA0, 0, NULL);
	if (thid >= 0) {
		sceKernelStartThread(thid, 0, NULL);
	}
	return thid;
}

extern "C" void initvar_withdefault() {
	bg_img_num=-1; //bg will be randomized

	os9x_menumusic=0; //no music
	os9x_menufx=0; //menu background FX disabled
	os9x_menupadbeep=1; //beep when selecting something
	os9x_autostart = 0; //do not auto-boot
	os9x_osk = 1; //danzeff
	os9x_usballowed=0; //no usb

	os9x_apu_ratio=256; //100%
	os9x_fpslimit=0; //AUTO
	os9x_padindex=0;

	g_bSleep=0;
	//////
	os9x_padvalue=0;
	os9x_padvalue_ax=0x80;
	os9x_padvalue_ay=0x80;
	//
	os9x_screenLeft=os9x_screenTop=os9x_screenWidth=os9x_screenHeight=0;

	os9x_autosavetimer=0;
	os9x_autosavesram=0;
	os9x_lowbat=0;
	check_battery();
	//if (scePowerIsBatteryExist()) os9x_lowbat=scePowerIsLowBattery();
	os9x_applyhacks=1;
	os9x_BG0=1;
	os9x_BG1=1;
	os9x_BG2=1;
	os9x_BG3=1;
	os9x_OBJ=1;
	os9x_easy=0;
	os9x_render=2;  //zoom 4/3 (tv mode)
	os9x_showfps=0;
	os9x_showpass=0;
	os9x_vsync=0;
	os9x_cpuclock=300;
	os9x_SA1_exec=1;

	os9x_apuenabled=2;

	os9x_gammavalue=0;
	os9x_fastsprite=0;
	os9x_softrendering=4;//psp accel+approx soft
	os9x_smoothing=1;
	os9x_fskipvalue=0;
	os9x_autofskip_MaxSkipFrames=9;
	os9x_autofskip_SkipFrames=0;
	os9x_speedlimit=1;

	os9x_forcepal_ntsc=1; //most pal games have black bottom borders
	os9x_sndfreq = 44100;
	/** not in menu at the moment **/
	os9x_ShowSub=0;
	os9x_CyclesPercentage=100;
	os9x_DisableHDMA=0;
#ifdef DEBUGGER
	os9x_DisableIRQ=0;
#endif

	// special hack
	os9x_hack=0;

	//default inputs
	os9x_inputs_analog=0;
	memset(os9x_inputs,0,sizeof(os9x_inputs));
	os9x_inputs[PSP_UP]=SNES_UP_MASK;
	os9x_inputs[PSP_DOWN]=SNES_DOWN_MASK;
	os9x_inputs[PSP_LEFT]=SNES_LEFT_MASK;
	os9x_inputs[PSP_RIGHT]=SNES_RIGHT_MASK;
	os9x_inputs[PSP_START]=SNES_START_MASK;
	os9x_inputs[PSP_SELECT]=SNES_SELECT_MASK;
	os9x_inputs[PSP_CIRCLE]=SNES_A_MASK;
	os9x_inputs[PSP_CROSS]=SNES_B_MASK;
	os9x_inputs[PSP_SQUARE]=SNES_Y_MASK;
	os9x_inputs[PSP_TRIANGLE]=SNES_X_MASK;
	os9x_inputs[PSP_TL]=SNES_TL_MASK;
	os9x_inputs[PSP_TR]=SNES_TR_MASK;
	/*os9x_inputs[PSP_AUP]=OS9X_FRAMESKIP_UP;
	os9x_inputs[PSP_ADOWN]=OS9X_FRAMESKIP_DOWN;
	os9x_inputs[PSP_ALEFT]=OS9X_MENUACCESS;
	os9x_inputs[PSP_ARIGHT]=OS9X_TURBO;*/
#ifndef HOME_HOOK
  os9x_inputs[PSP_TL_TR]=OS9X_MENUACCESS; // [Shoey]
#endif
	os9x_inputs[PSP_TL_SELECT]=OS9X_TURBO;
	os9x_inputs[PSP_TL_START]=OS9X_GFXENGINE;
	os9x_inputs[PSP_TR_SELECT]=OS9X_FRAMESKIP_UP;
	os9x_inputs[PSP_TR_START]=OS9X_FRAMESKIP_DOWN;
	//os9x_inputs[PSP_NOTE]=OS9X_GFXENGINE;

	os9x_specialaction=os9x_specialaction_old=0;

	//
}


