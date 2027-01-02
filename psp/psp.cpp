 #define PASSWORD_XORED "watashihaos9xpspdesu."

/*******************************************************************************
  Snes9x - Portable Super Nintendo Entertainment System (TM) emulator.

  (c) Copyright 1996 - 2002 Gary Henderson (gary.henderson@ntlworld.com) and
                            Jerremy Koot (jkoot@snes9x.com)

  (c) Copyright 2001 - 2004 John Weidman (jweidman@slip.net)

  (c) Copyright 2002 - 2004 Brad Jorsch (anomie@users.sourceforge.net),
                            funkyass (funkyass@spam.shaw.ca),
                            Joel Yliluoma (http://iki.fi/bisqwit/)
                            Kris Bleakley (codeviolation@hotmail.com),
                            Matthew Kendora,
                            Nach (n-a-c-h@users.sourceforge.net),
                            Peter Bortas (peter@bortas.org) and
                            zones (kasumitokoduck@yahoo.com)

  C4 x86 assembler and some C emulation code
  (c) Copyright 2000 - 2003 zsKnight (zsknight@zsnes.com),
                            _Demo_ (_demo_@zsnes.com), and Nach

  C4 C++ code
  (c) Copyright 2003 Brad Jorsch

  DSP-1 emulator code
  (c) Copyright 1998 - 2004 Ivar (ivar@snes9x.com), _Demo_, Gary Henderson,
                            John Weidman, neviksti (neviksti@hotmail.com),
                            Kris Bleakley, Andreas Naive

  DSP-2 emulator code
  (c) Copyright 2003 Kris Bleakley, John Weidman, neviksti, Matthew Kendora, and
                     Lord Nightmare (lord_nightmare@users.sourceforge.net

  OBC1 emulator code
  (c) Copyright 2001 - 2004 zsKnight, pagefault (pagefault@zsnes.com) and
                            Kris Bleakley
  Ported from x86 assembler to C by sanmaiwashi

  SPC7110 and RTC C++ emulator code
  (c) Copyright 2002 Matthew Kendora with research by
                     zsKnight, John Weidman, and Dark Force

  S-DD1 C emulator code
  (c) Copyright 2003 Brad Jorsch with research by
                     Andreas Naive and John Weidman

  S-RTC C emulator code
  (c) Copyright 2001 John Weidman

  ST010 C++ emulator code
  (c) Copyright 2003 Feather, Kris Bleakley, John Weidman and Matthew Kendora

  Super FX x86 assembler emulator code
  (c) Copyright 1998 - 2003 zsKnight, _Demo_, and pagefault

  Super FX C emulator code
  (c) Copyright 1997 - 1999 Ivar, Gary Henderson and John Weidman


  SH assembler code partly based on x86 assembler code
  (c) Copyright 2002 - 2004 Marcus Comstedt (marcus@mc.pp.se)


  Specific ports contains the works of other authors. See headers in
  individual files.

  Snes9x homepage: http://www.snes9x.com

  Permission to use, copy, modify and distribute Snes9x in both binary and
  source form, for non-commercial purposes, is hereby granted without fee,
  providing that this license information and copyright notice appear with
  all copies and any derived work.

  This software is provided 'as-is', without any express or implied
  warranty. In no event shall the authors be held liable for any damages
  arising from the use of this software.

  Snes9x is freeware for PERSONAL USE only. Commercial users should
  seek permission of the copyright holders first. Commercial use includes
  charging money for Snes9x or software derived from Snes9x.

  The copyright holders request that bug fixes and improvements to the code
  should be forwarded to them so everyone can benefit from the modifications
  in future versions.

  Super NES and Super Nintendo Entertainment System are trademarks of
  Nintendo Co., Limited and its subsidiary companies.
*******************************************************************************/
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "snes9x.h"
#include "memmap.h"
#include "debug.h"
#include "cpuexec.h"
#include "ppu.h"
#include "snapshot.h"
#include "apu.h"
#include "display.h"
#include "gfx.h"
#include "soundux.h"
//#define SOUNDDUX_151
#include "spc700.h"
#include "psp/counter.h"
//#include "spc7110.h"

#include "psp/psp.h"
#include "psp/filer.h"
#include "psp/menu.h"
#include "psp/imageio.h"

#include "danzeff.h"


#include "psp/openspc++/os9xZ_openspc.h"

#include "tile_psp.h"

#include <pspaudio.h>
#include <pspimpose.h>

/* Define the module info section */
//PSP_MODULE_INFO("snes9xTYL", 0x1000, 0, 4);
__asm__ (
	".global __lib_ent_top;"
	".global __lib_ent_bottom;"
	".global __lib_stub_top;"
	".global __lib_stub_bottom;");

PSP_MODULE_INFO(snes9xTYL, 0, 0, 4);
/* Define the main thread's attribute value (optional) */
//PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER|PSP_THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(256); /* smaller stack for kernel thread */
//7000 not enough
//9000 not enough rom ok next ng
//11000 user ok me anime ng
//12000 ok
//14000x
//28000x
PSP_HEAP_THRESHOLD_SIZE_KB(4096);

#ifdef PROFILE
profile_t profile_data;
#endif
#include "psp_net.h"
extern "C" {
#include "cheats.h"

#ifdef USE_ADHOC
#include "pspadhoc.h"
#endif

#include "img_jpeg.h"

#include "psp/blitter.h"

#include "decrypt.h"

#include "cptbl.h"
#include "library_meta.h"

#ifdef HOME_HOOK
#include "homehook.h"
#endif
#include "clock.h"
#ifdef ME_SOUND
#include "me.h"
#endif

#include "core/crc32.h"
#include "platform/app_globals.h"
#include "platform/app_audio_me.h"
#include "platform/app_s9x_bridge.h"
#include "features/viewer/app_osk_scroll.h"
#include "features/rom/app_rom_lifecycle.h"
#include "platform/psp_settings_io.h"
#include "platform/psp_savedata.h"
#include "platform/psp_beep_audio.h"
#include "platform/psp_usb.h"
#include "platform/psp_netplay_sync.h"
#include "platform/psp_state.h"
#include "platform/psp_sys.h"

#ifndef FW3X
int initUSBdrivers();
int endUSBdrivers();
#endif

/* globals moved to app_globals.cpp */
void initvar_withdefault(void);
static void restore_rom_settings(const char *romname);
static void make_snes_path(const char *name);
void welcome_message(void);
void load_background(void);
void load_icons(void);
void restore_background(void);
static void display_background(int add_render);
int _ge_callback(int intrcode, void *arg);
void SetGeCallback(void);
int xmain(void);

#ifndef NOKERNEL
static void MyExceptionHandler(PspDebugRegBlock *regs)
{
	pspDebugScreenInit();
	pspDebugScreenSetBackColor(0x00FF0000);
	pspDebugScreenSetTextColor(0xFFFFFFFF);
	pspDebugScreenClear();
	pspDebugScreenPrintf("I regret to inform you your psp has just crashed\n");
	pspDebugScreenPrintf("\nShit happens... :-(\n");
	pspDebugScreenPrintf("Exception Details:\n");
	pspDebugDumpException(regs);
	pspDebugScreenPrintf("\nWill exit to PSP menu in 10 seconds\n");
	pgWaitVn(60*10);
	sceKernelExitGame();
}
#endif

static int user_main(SceSize args, void* argp);


////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
int main(int argc,char **argv) {
	// Kernel mode thread
	/* Install our custom exception handler. If this was NULL then the default would be used */
#ifndef NOKERNEL
	pspDebugInstallErrorHandler(MyExceptionHandler);
#endif
	sceCtrlSetSamplingCycle(0);
	sceCtrlSetSamplingMode(0);
	/************/
  //pspDebugScreenInit();
  pgFillAllvram(0);
	sceDisplaySetMode( 0, SCREEN_WIDTH, SCREEN_HEIGHT );
	sceDisplaySetFrameBuf( (char*)VRAM_ADDR, 512, 1, 1 );

	pgScreenFrame(2,0);
	pgFillAllvram(0);

	strncpy(LaunchDir,argv[0],sizeof(LaunchDir)-1);
	LaunchDir[sizeof(LaunchDir)-1]=0;
	char *str_ptr=strrchr(LaunchDir,'/');
	if (str_ptr)
		*str_ptr=0;
  /* Clear the existing profile regs */
	//pspDebugProfilerClear();
	/* Enable profiling */
	//pspDebugProfilerEnable();
#if defined(ME_SOUND) || defined(HOME_HOOK)
	char str[256];
	int devkit_version = sceKernelDevkitVersion();
	SceUID mod;
#endif
#ifdef ME_SOUND // [Shoey/Chilly]
	// have to do this before ME enabled or BOOOOOOOMMMMMM!!!!!!
	scePowerSetClockFrequency(333,333,166);


    sprintf(str,"%s/%s",LaunchDir,"mediaengine.prx");
    if( (mod = pspSdkLoadStartModule(str, PSP_MEMORY_PARTITION_KERNEL)) < 0 )
    {
		ErrorExit(" Error  loading/mediaengine");
//        sceKernelDelayThread(3*1000*1000);
 		return 0;
    }

    me_data = (volatile struct me_struct*)malloc_64( sizeof( struct me_struct ) );  // [Shoey]
	if(!me_data)
	{
		ErrorExit(" malloc fail ME\n" );
		return 0;
	}
    me_data = (volatile struct me_struct*)(((int) me_data) | 0x40000000 );          // [Shoey]
    if( InitME( me_data, devkit_version ) )
    {
		ErrorExit(" Error Initializing ME\n" );
		return 0;
    }
#endif
#ifdef HOME_HOOK
//#ifndef ME_SOUND
//    // Don't call this if mediaengine.prx is already loaded
//    scePowerSetClockFrequency(333,333,166);
//#endif
    // Might want to set frequency here as well
    sprintf(str,"%s/%s",LaunchDir,"homehook.prx");
	  if ( (mod = pspSdkLoadStartModule(str, PSP_MEMORY_PARTITION_KERNEL)) < 0)
	  {
		ErrorExit(" Error loading/homehook");
//        sceKernelDelayThread(3*1000*1000);
 		return 0;
	  }
    initHomeButton(devkit_version);
#endif
//    sprintf(str,"%s/%s",LaunchDir,"clock.prx");
//	  if ( (mod = pspSdkLoadStartModule(str, PSP_MEMORY_PARTITION_KERNEL)) < 0)
//	  {
//		ErrorExit(" Error loading/clock");
////        sceKernelDelayThread(3*1000*1000);
// 		return 0;
//	  }
#ifndef FW3X
	//usb stuff
	//----------------
	loadUSBdrivers();
	//----------------
#endif

#ifdef USE_ADHOC
	//network stuff
	if (adhocLoadDrivers(&module_info) != 0) {
		//pspDebugScreenInit();
		//printf("Net driver load error\n");
		//pgWaitVn(60*2);
    //return 0;
    msgBoxLines(s9xTYL_msg[ADHOC_DRIVERLOAD_ERR], 60 * 2);
  }
#endif
#ifdef ME_SOUND
//  me_data = me_struct_init();               // [jonny]
//  me_startproc((u32)me_function, (u32)me_data); // [jonny]
#endif
	// create user thread, tweek stack size here if necessary
#ifdef ME_SOUND
//me_stopproc();
#endif
	//user_main(0,NULL);
  //user thread for network
	SceUID g_mainthread = sceKernelCreateThread("User Mode Thread", user_main,
            0x9,
            2*256 * 1024, // stack size (256KB is regular default)
            PSP_THREAD_ATTR_USER|PSP_THREAD_ATTR_VFPU, NULL);

  // start user thread, then wait for it to do everything else
  if (g_mainthread >= 0) {
    sceKernelStartThread(g_mainthread, 0, NULL);
    sceKernelWaitThreadEnd(g_mainthread, NULL);
  }

  sceKernelExitGame();
  return 0;
}



extern "C" int setup_callbacks(void);

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
static void low_level_init(){
	setup_callbacks();
	// init psp stuff
	pgFillAllvram(0);
	sceDisplaySetMode( 0, SCREEN_WIDTH, SCREEN_HEIGHT );
	sceDisplaySetFrameBuf( (char*)VRAM_ADDR, 512, 1, 1 );
	pgScreenFrame(2,0);
	pgFillAllvram(0);
	sceCtrlSetSamplingCycle( 0 );
	sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
	sceImposeSetHomePopup(0);
#ifndef ME_SOUND
	scePowerSetClockFrequency(222,222,111);
#endif
#ifdef ME_SOUND
	scePowerLock(0); //sleep mode cannot be triggered with this :-)
#endif

	//init timezone, language, ...
	getsysparam();

	// psp_msg
	psp_msg_init();

	// create dirs if needed
	checkdirs();

	//blitter
	blit_init();


	os9x_adhoc_active=0;
	os9x_getnewfile=1;//start by choosing a file
	in_emu=0;
	os9x_notfirstlaunch=0;
	os9x_netplay=0;
	os9x_netpadindex=0;
	// Default romPath prefers <LaunchDir>/roms/snes/, then <LaunchDir>/roms/, else LaunchDir
	{
		SceIoStat st;
		char cand[256];
		snprintf(cand, sizeof(cand), "%s/roms/snes", LaunchDir);
		if (sceIoGetstat(cand, &st) >= 0 && (st.st_attr & FIO_SO_IFDIR)) {
			snprintf(romPath, sizeof(romPath), "%s/roms/snes/", LaunchDir);
		} else {
			snprintf(cand, sizeof(cand), "%s/roms", LaunchDir);
			if (sceIoGetstat(cand, &st) >= 0 && (st.st_attr & FIO_SO_IFDIR)) {
				snprintf(romPath, sizeof(romPath), "%s/roms/", LaunchDir);
			} else {
				snprintf(romPath, sizeof(romPath), "%s/", LaunchDir);
			}
		}
	}
	lastRom[0]=0;
	//do some uncaching stuff
	os9x_paused_ptr=(int*)UNCACHE_PTR(&os9x_paused);
	os9x_apuenabled_ptr=(int*)UNCACHE_PTR(&os9x_apuenabled);

	sceKernelDcacheWritebackInvalidateAll();
	(stSoundStatus.sound_fd) = -1;
#ifndef SOUNDDUX_151
	S9xAllocSound();
#endif
	S9xInitAPU();

	SetGeCallback();

	//
	//sprintf(str_tmp,"%s/DATA/msg.ini",LaunchDir);
	//save_msg_list(str_tmp);
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
static void low_level_deinit(){
	blit_shutdown();

	msgBoxLines(s9xTYL_msg[INFO_EXITING], 0);

	os9x_beep_deinit();

	S9xDeinitAPU();
#ifndef SOUNDDUX_151
	S9xFreeSound();
#endif
	//OSK
	if (os9x_osk) danzeff_free();


	//network
#ifdef USE_ADHOC
	adhocTerm();
#endif
	sceKernelDelayThread(1000000); //a try to fix hang on 2.5
}

static int user_main(SceSize args, void* argp) {
#ifdef GFX_TILE_ME
	ME_GFX->count=0;
#endif
	low_level_init();

	initvar_withdefault();
	load_settings();

	//OSK
	if (os9x_osk) danzeff_load16(LaunchDir);

	load_background();

	load_icons();

	welcome_message();

	filer_init(s9xTYL_msg[FILER_TITLE], romPath);

	sprintf(os9x_viewfile_path,"%s/FAQS/",LaunchDir);

	//sound stuff for menu
	os9x_beep_init();

	if (os9x_autostart) {
		strcpy(rom_filename, romPath);
		strncat(rom_filename, lastRom, 255 - strlen(romPath));
		open_snes_rom();
	}

	while ( g_bLoop ) {

		if (os9x_getnewfile) {
			pgFillAllvram(0);
			pgScreenFrame(2,0);

			if (in_emu==1) {//currently emulating a game => save SRAM before loading new one
				if (!os9x_lowbat) {
					Memory.SaveSRAM( (char*)S9xGetSaveFilename(".SRM") );
					//S9xSaveCheatFile( (char*)S9xGetSaveFilename( ".cht" ) );
				}
				before_pause();
			}

			//initUSBdrivers();

			//1 is snes rom, 2 is spc file
			switch (os9x_getfile()) {
				case 0:
					if (in_emu==1) {
						after_pause();
					}
					os9x_getnewfile=0;
					pgFillAllvram(0);pgScreenFrame(2,0);
					break;
				case 1:
					if (in_emu==1) { //a snes rom was being emulated, close stuff
						close_snes_rom();
						in_emu=0;
					}
					save_settings();
					open_snes_rom();
				break;
				case 2:
					if (in_emu==1) { //a snes rom was being emulated, close stuff
						close_snes_rom();
						in_emu=0;
					}
					pgFillAllvram(0);pgScreenFrame(2,0);

					in_emu=2;
					//play spc, blocking
					msgBoxLines(s9xTYL_msg[BGMUSIC_PLAYING], 0);
					OSPC_Play(rom_filename,0,MAXVOLUME);
					blit_reinit();
					set_cpu_clock();

					//ask for a new file since we finished playing the current one
					os9x_getnewfile=1;
					os9x_notfirstlaunch=0;
					pgFillAllvram(0);pgScreenFrame(2,0);
					in_emu=0;
				break;
			}

#ifndef FW3X
			endUSBdrivers();
#endif
		}

		if ((in_emu==1) && ( !Settings.Paused )){
			S9xMainLoop();
		static int printed=false;
		extern uint32 g_nCount;
		if(g_nCount>200 && printed==false)
		{
			printed=true;
			debug_dump("PPU2100Dump");
		}
/*				char szBuf[16];
				sprintf(szBuf,"EXE:%d",IAPU_APUExecuting);
				pgPrintBG(0,3,0xffff,szBuf);	*/
		}
		//if(strlen(me_debug_str)!=0){
		//	FileLog(me_debug_str);me_debug_str[0]=0;
		//}
		if (g_bSleep){
#ifdef ME_SOUND
			os9x_specialaction|=OS9X_MENUACCESS;
			S9xProcessEvents(false);
#else
			S9xSetSoundMute(true);
			StopSoundThread();
			while(g_bSleep && g_bLoop) pgWaitV();
			if (g_bLoop) {
				pgWaitVn(60*3);//give some times to wake up, 3seconds
				resync_var();
				InitSoundThread();
				if (os9x_apuenabled==2)	S9xSetSoundMute( false );
				else S9xSetSoundMute( true );
				*os9x_paused_ptr=0;
			}
#endif
		}
#ifdef HOME_HOOK
    if( readHomeButton() > 0 )
    {
			os9x_specialaction|=OS9X_MENUACCESS;
			S9xProcessEvents(false);
    }
#endif
	}

	if (!os9x_lowbat) {
		save_settings();
		if (in_emu==1) {
			Memory.SaveSRAM( (char*)S9xGetSaveFilename(".SRM") );
			//S9xSaveCheatFile( (char*)S9xGetSaveFilename( ".cht" ) );
			save_rom_settings(Memory.ROMCRC32,Memory.ROMName);
		}
	}
	if (in_emu==1) {
		playtime_session_flush();
		close_snes_rom();
		in_emu=0;
	} else {
		playtime_session_flush();
		StopSoundThread();
	}

	low_level_deinit();

	if (bg_img) image_free(bg_img);
	for (int i=0;i<8;i++) if (icons[i]) {free(icons[i]);icons[i]=NULL;}

	return 0;
}


}
/////////////////////////////////////////////////////////////////////
// カウンタ実態

