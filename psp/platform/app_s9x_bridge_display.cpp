#include "platform/app_module_common.h"

static uint8 __attribute__((aligned(64)))	GFX_SubScreen[SNES_WIDTH * SNES_HEIGHT_EXTENDED * 2];
static uint8 __attribute__((aligned(64)))	GFX_ZBuffer[SNES_WIDTH * SNES_HEIGHT_EXTENDED * 2];
static uint8 __attribute__((aligned(64)))	GFX_SubZBuffer[SNES_WIDTH * SNES_HEIGHT_EXTENDED * 2];
bool8 S9xDeinitUpdate (int Width, int Height, bool8 sixteen_bit) {


	//if (os9x_hack & HIRES_FIX) {
	//	hires_swap++;
	//	if (hires_swap>=3) hires_swap=0;
	//	switch (hires_swap) {
	//		case 0:hires_offset=0;hires_offset2=0;hires_offsetV=0;hires_offsetV2=0;
	//			break;
	//		case 1:hires_offset=1;hires_offset2=0;hires_offsetV=1;hires_offsetV2=0;
	//			break;
	//		case 2:hires_offset=0;hires_offset2=1;hires_offsetV=0;hires_offsetV2=1;
	//			break;
	//	}
	//}

	if (os9x_softrendering>=2) {
		switch (os9x_render) {
			case 0:
  						//could be faster since no stretch, use copyimage
  						guDrawBuffer((u16*)(0x44000000+512*272*2*2+256*240*2+2*256*256*2),256,os9x_snesheight,256,256,os9x_snesheight);
  						break;
			case 1:
							guDrawBuffer((u16*)(0x44000000+512*272*2*2+256*240*2+2*256*256*2),256,os9x_snesheight,256,256*272/os9x_snesheight,272);
				break;
			case 2:
							guDrawBuffer((u16*)(0x44000000+512*272*2*2+256*240*2+2*256*256*2),256,os9x_snesheight,256,272*4/3,272);
							//pgBitBltFull((unsigned long*)(0x44000000+512*272*2*2+256*240*2+2*256*256*2),os9x_snesheight,0,272);
				break;
			case 3:
							guDrawBuffer((u16*)(0x44000000+512*272*2*2+256*240*2+2*256*256*2),256,os9x_snesheight,256,320*272/os9x_snesheight,272);
				break;
			case 4:
							guDrawBuffer((u16*)(0x44000000+512*272*2*2+256*240*2+2*256*256*2),256,os9x_snesheight,256,480,272);
				break;
			case 5:
							guDrawBuffer((u16*)(0x44000000+512*272*2*2+256*240*2+2*256*256*2),256,os9x_snesheight-16,256,480,272);
				break;
		}
  } else {
		switch (os9x_render) {
			case 0:
				//could be faster since no stretch, use copyimage
				guDrawBuffer((u16*)(GPUPack.GFX.Screen),256,os9x_snesheight,256,256,os9x_snesheight);
				break;
			case 1:	guDrawBuffer((u16*)(GPUPack.GFX.Screen),256,os9x_snesheight,256,256*272/os9x_snesheight,272);
				break;
			case 2:	guDrawBuffer((u16*)(GPUPack.GFX.Screen),256,os9x_snesheight,256,272*4/3,272);
				break;
			case 3:	guDrawBuffer((u16*)(GPUPack.GFX.Screen),256,os9x_snesheight,256,320*272/os9x_snesheight,272);
				break;
			case 4:	guDrawBuffer((u16*)(GPUPack.GFX.Screen),256,os9x_snesheight,256,480,272);
				break;
			case 5:	guDrawBuffer((u16*)(GPUPack.GFX.Screen),256,os9x_snesheight-16,256,480,272);
				break;
		}
	}

	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void S9xInitDisplay(int argc, char **argv)
{
//	Settings.Transparency = TRUE;
	Settings.SixteenBit   = TRUE;
	Settings.SupportHiRes = 0; //interpolate;
	memset( GFX_SubScreen,  0, SNES_WIDTH * SNES_HEIGHT_EXTENDED * 2 );
	memset( GFX_ZBuffer,    0, SNES_WIDTH * SNES_HEIGHT_EXTENDED  );
	memset( GFX_SubZBuffer, 0, SNES_WIDTH * SNES_HEIGHT_EXTENDED  );
	GPUPack.GFX.Pitch      = 256 * 2;
	//screen & zbuffer share the same memory location since they should not be used
	//at the same time for the same location
  GPUPack.GFX.Screen   = (uint8*)(0x44000000+512*272*2*2);
  GPUPack.GFX.SubScreen  = (uint8*)GFX_SubScreen;
	GPUPack.GFX.ZBuffer    = (uint8*)GFX_ZBuffer;
	GPUPack.GFX.SubZBuffer = (uint8*)GFX_SubZBuffer;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void S9xExit (){
	g_bLoop=0;
#if 0
	// Cleanup the games resources etc (if required)
	//debug_log("Exit Callback");

	//Settings.Paused = TRUE;

	//*os9x_paused_ptr=1;
	//StopSoundThread();
	//scePowerSetClockFrequency(222,222,111);
	sceKernelDelayThread(1000000); //a try to fix hang on 2.5
	if (g_sndthread>=0) sceKernelTerminateThread(g_sndthread);
	if (g_updatethread>=0) sceKernelTerminateThread(g_updatethread);
	//if (g_mainthread>=0) sceKernelTerminateThread(g_mainthread);

	if (!os9x_lowbat) {
		save_settings();
		if (in_emu==1) {
			Memory.SaveSRAM( (char*)S9xGetSaveFilename(".SRM") );
			//S9xSaveCheatFile( (char*)S9xGetSaveFilename( ".cht" ) );
			save_rom_settings(Memory.ROMCRC32,Memory.ROMName);
		}
		//pgWaitVn(60*1);//give some times to save files
	}

	// S9xCloseSoundDevice();
	//g_bLoop = false;
	// Exit game

	sceKernelExitGame();
#endif
	return;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
const char *S9xBasename (const char *f)
{
  const char *p;
  if ((p = strrchr (f, '/')) != NULL || (p = strrchr (f, '\\')) != NULL)
    return (p + 1);
  return (f);
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
bool8 S9xOpenSnapshotFile (const char *fname, bool8 read_only, STREAM *file) {
  if (read_only) {
      if (!(*file = OPEN_STREAM(fname,"rb"))) return(false);
	} else {
    if (!(*file = OPEN_STREAM(fname,"wb"))) return(false);
	}
	char *ext;
	ext=strrchr(fname,'.');
	if (ext&&(strlen(ext)==4)) {
		if ((ext[1]=='z')&&(ext[2]=='a')) {
			if (os9x_externstate_mode) {
				msgBoxLines(s9xTYL_msg[LOADSAVE_EXPORTS9XSTATE], 0);
				os9x_externstate_mode=0;
			}
		}
  }


  if (os9x_externstate_mode) return true;

  if (read_only) {//reading savestate
		READ_STREAM(os9x_savestate_mini,128*120*2,*file);
	} else { //writing savestate
		int x,y;
		u16 *snes_image;
		if (os9x_softrendering<2)	snes_image=(u16*)(0x44000000+512*272*2*2);
		else snes_image=(u16*)(0x44000000+2*512*272*2+256*240*2+2*256*256*2);
		for (y=0;y<os9x_snesheight/2;y++)
			for (x=0;x<128;x++) {
				int col2a=snes_image[(y*2)*256+(x*2)];
				int col2b=snes_image[(y*2+1)*256+(x*2)];
				int col2c=snes_image[(y*2)*256+(x*2+1)];
				int col2d=snes_image[(y*2+1)*256+(x*2+1)];
				int col2;
				col2=((((((col2a>>10)&31)+((col2b>>10)&31)+((col2c>>10)&31)+((col2d>>10)&31))>>2)/**2/3*/)<<10);
				col2|=((((((col2a>>5)&31)+((col2b>>5)&31)+((col2c>>5)&31)+((col2d>>5)&31))>>2)/**2/3*/)<<5);
				col2|=((((((col2a>>0)&31)+((col2b>>0)&31)+((col2c>>0)&31)+((col2d>>0)&31))>>2)/**2/3*/)<<0);
				os9x_savestate_mini[y*128+x]=col2;
			}
		WRITE_STREAM(os9x_savestate_mini,128*120*2,*file);
	}
  return (true);
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void S9xCloseSnapshotFile (STREAM file) {
  CLOSE_STREAM (file);
}

#include "platform/psp_state.h"
#include "platform/psp_settings_io.h"
#include "platform/psp_savedata.h"
#include "platform/psp_beep_audio.h"
#include "platform/psp_usb.h"
#include "platform/psp_netplay_sync.h"
#include "platform/psp_sys.h"

/* explicit forward decls for netplay sync (header should provide these) */
extern "C" void net_flush_net(int to_send);
extern "C" void net_send_state(void);
extern "C" void net_send_settings(void);

extern "C" {
void S9xProcessEvents( bool8 block ) {
	static int cpt=0;
	if (!(cpt&2047)) scePowerTick(0); //send powertick to avoid auto off
	if (!(cpt&2047)) {//check every 34s
		//check if battery is low
		check_battery();
	}
	cpt++;
	cpt++;
	/* Poll PSP_CTRL_HOME every frame so short HOME taps are never missed by update_pad() throttling */
	{
		static u32 prev_home_evt = 0;
		SceCtrlData home_ctl;
		u32 cur_home;
		sceCtrlPeekBufferPositive(&home_ctl, 1);
		cur_home = (home_ctl.Buttons & PSP_CTRL_HOME) ? 1u : 0u;
		if (cur_home && !prev_home_evt) {
			os9x_specialaction |= OS9X_MENUACCESS;
		}
		prev_home_evt = cur_home;
	}
	if (os9x_specialaction&OS9X_MENUACCESS) {
		if ((in_emu==1)&&os9x_netplay) {		//net pause
			net_flush_net(2);
		}
		before_pause();
		if (!os9x_lowbat) {
			if (CPU.SRAMModified) {
				Memory.SaveSRAM( (char*)S9xGetSaveFilename(".SRM") );
				CPU.SRAMModified=0;
			}
		}
		//initUSBdrivers();

		root_menu();

#ifndef FW3X
		endUSBdrivers();
#endif
		os9x_specialaction=0;
		if (!os9x_lowbat) {
			if (menu_modified) {
				save_rom_settings(Memory.ROMCRC32,Memory.ROMName);
				save_settings();
			}
		}
		if ((in_emu==1)&&os9x_netplay&&os9x_getnewfile) {
			msgBoxLines(s9xTYL_msg[ADHOC_CLOSING], 60);
#ifdef USE_ADHOC
			os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
#else
			os9x_netplay=0;os9x_adhoc_active=0;
#endif
		}

		if ((in_emu==1)&&os9x_netplay) {		//net unpause
			set_cpu_clock();
			net_send_state();
			net_send_settings();
		}
		after_pause();
	}
	if ((os9x_specialaction&OS9X_GFXENGINE)&& (!(os9x_specialaction_old&OS9X_GFXENGINE))) {
		const char *str = NULL;

		os9x_softrendering++;
		if (os9x_softrendering==5) os9x_softrendering=0;
		//invalidate all cache
		ZeroMemory (IPPU.TileCached [TILE_2BIT], MAX_2BIT_TILES<<1);
  		ZeroMemory (IPPU.TileCached [TILE_4BIT], MAX_4BIT_TILES<<1);
  		ZeroMemory (IPPU.TileCached [TILE_8BIT], MAX_8BIT_TILES<<1);
  		tile_askforreset(-1);

		switch (os9x_softrendering) {
			case 0:
				str = s9xTYL_msg[VIDEO_ENGINE_APPROX];
				break;
			case 1:
				str = s9xTYL_msg[VIDEO_ENGINE_ACCUR];
				break;
			case 2:
				str = s9xTYL_msg[VIDEO_ENGINE_ACCEL];
				break;
			case 3:
				str = s9xTYL_msg[VIDEO_ENGINE_ACCEL_ACCUR];
				break;
			case 4:
				str = s9xTYL_msg[VIDEO_ENGINE_ACCEL_APPROX];
				break;
		}
		msgBoxLines(str, 30);
		//reset timer for synchro stuff
		next1.tv_sec = next1.tv_usec = 0;
  }
	if ((os9x_specialaction&OS9X_FRAMESKIP_DOWN)&& (!(os9x_specialaction_old&OS9X_FRAMESKIP_DOWN))) {
		const char *str;

		if (os9x_fskipvalue) os9x_fskipvalue--;
		else os9x_fskipvalue=AUTO_FSKIP;

		if (os9x_fskipvalue==AUTO_FSKIP) {
			Settings.SkipFrames=AUTO_FRAMERATE;
			os9x_autofskip_SkipFrames=0;
			os9x_speedlimit=1;

			str = s9xTYL_msg[VIDEO_FSKIP_AUTO];
		} else {
			static char _str[64];

			Settings.SkipFrames=os9x_fskipvalue;

			snprintf(_str, sizeof(_str), s9xTYL_msg[VIDEO_FSKIP_MANUAL], os9x_fskipvalue);
			str = _str;
		}
		msgBoxLines(str,10);
		//reset timer for synchro stuff
		next1.tv_sec = next1.tv_usec = 0;
	}
	if ((os9x_specialaction&OS9X_FRAMESKIP_UP) && (!(os9x_specialaction_old&OS9X_FRAMESKIP_UP))) {
		const char *str;

		if (os9x_fskipvalue<AUTO_FSKIP) os9x_fskipvalue++;
		else os9x_fskipvalue=0;
		if (os9x_fskipvalue==AUTO_FSKIP) {
			Settings.SkipFrames=AUTO_FRAMERATE;
			os9x_speedlimit=1;
			os9x_autofskip_SkipFrames=0;

			str = s9xTYL_msg[VIDEO_FSKIP_AUTO];
		} else {
			static char _str[64];

			Settings.SkipFrames=os9x_fskipvalue;

			snprintf(_str, sizeof(_str), s9xTYL_msg[VIDEO_FSKIP_MANUAL], os9x_fskipvalue);
			str = _str;
		}
		msgBoxLines(str,10);
		//reset timer for synchro stuff
		next1.tv_sec = next1.tv_usec = 0;
	}
	if ((os9x_specialaction&OS9X_TURBO)&& (!(os9x_specialaction_old&OS9X_TURBO))) {
		if (os9x_TurboMode) {
			pgPrintAllBG(CMAX_X-5,33,0xffff,"     ");
			//reset timer for synchro stuff
			next1.tv_sec = next1.tv_usec = 0;
		}
		os9x_TurboMode^=1;
	}
	if ((os9x_specialaction&OS9X_SAVE_STATE)&& (!(os9x_specialaction_old&OS9X_SAVE_STATE))) {
		if ((in_emu==1)&&os9x_netplay) {		//net pause
			net_flush_net(2);
		}
		before_pause();

		switch (os9x_lowbat) {
			case 1:
				if(!inputBox(s9xTYL_msg[MENU_STATE_WARNING_LOWBAT])) break;
			default:
				msgBoxLines(s9xTYL_msg[MENU_STATE_ISSAVING], 10);
				os9x_save(".zat");
		}

		if ((in_emu==1)&&os9x_netplay) {		//net unpause
			set_cpu_clock();
			net_send_state();
			net_send_settings();
		}
		after_pause();
	}
	if ((os9x_specialaction&OS9X_LOAD_STATE)&& (!(os9x_specialaction_old&OS9X_LOAD_STATE))) {
		SceIoStat stat;

		if ((in_emu==1)&&os9x_netplay) {		//net pause
			net_flush_net(2);
		}
		before_pause();

		if (sceIoGetstat(S9xGetSaveFilename(".zat"),&stat)>=0) {
			if (inputBox(s9xTYL_msg[MENU_STATE_CONFIRMLOAD])) {
				msgBoxLines(s9xTYL_msg[MENU_STATE_ISLOADING], 10);
				os9x_load(".zat");
			}
		} else msgBoxLines(s9xTYL_msg[MENU_STATE_NOSTATE], 10);

		if ((in_emu==1)&&os9x_netplay) {		//net unpause
			set_cpu_clock();
			net_send_state();
			net_send_settings();
		}
		after_pause();
	}
	if (os9x_autosavetimer) {
		SceKernelTimeval now;
		int diff;
		sceKernelLibcGettimeofday( &now, 0 );
		diff  = (now.tv_sec - os9x_autosavetimer_tv.tv_sec) * 1000000 + now.tv_usec - os9x_autosavetimer_tv.tv_usec;
		diff/=1000000;
		if ( diff>=60*os9x_autosavetimer ) {
			os9x_autosavetimer_tv=now;
			if (!os9x_lowbat) {
				msgBoxLines(s9xTYL_msg[LOADSAVE_AUTOSAVETIMER], 0);
				os9x_save(".zat");
				//reset timer for synchro stuff
				next1.tv_sec = next1.tv_usec = 0;
			}
		}
	}
	os9x_specialaction_old=os9x_specialaction;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
}
