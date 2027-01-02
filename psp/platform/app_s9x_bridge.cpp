#include "platform/app_module_common.h"
void S9xSetPalette(){
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void S9xMessage( int type, int number, const char* message ){
	msgBoxLines(message,30);
	//S9xSetInfoString( message );
	if ((type==-1)||(type==S9X_ERROR)) pgwaitPress();
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
bool8 S9xReadSuperScopePosition (int &x, int &y, uint32 &buttons)
{
	return FALSE;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
bool8 S9xReadMousePosition (int which, int &x, int &y, uint32 &buttons)
{
	return FALSE;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
uint32 S9xReadJoypad( int which1 ) {
	int val;
//#ifdef USE_ADHOC
	if (os9x_netplay) {
		if (which1<5) val=os9x_netsnespad[0][which1];
		else val=0;
	} else
//#endif
	{
		if ( which1 == os9x_padindex) val=os9x_snespad;
		else val=0;
	}
	return val | 0x80000000;
}



////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void S9xSyncSpeed()
{
	static int waited=1;
	SceKernelTimeval now;

	s_TotalFrame++;

	os9x_updatepadcpt++;

	if (os9x_netplay) {
		if (os9x_updatepadcpt>=NET_UPDATE_INTERVAL) {
			os9x_updatepadcpt=0;
			os9x_updatepadFrame++;
			update_pad(); //1 frame / 4
		}
	} else {
		if (os9x_updatepadcpt>=OFFLINE_UPDATE_INTERVAL) {
			update_pad(); //1 frame / 2
			os9x_updatepadcpt=0;
		}
	}

	s_iFrame++;
	s_iFrameAuto++;

	S9xProcessEvents( FALSE );

	sceKernelLibcGettimeofday( &now, 0 );
	if ( next1.tv_sec == 0 ){
		next1 = now;
		++next1.tv_usec;
	}
	if ( next1_autofs.tv_sec == 0 ){
		next1_autofs = now;
		++next1_autofs.tv_usec;
	}

	if ( os9x_TurboMode ){
		if( ++IPPU.FrameSkip >= Settings.TurboSkipFrames ){
			IPPU.FrameSkip = 0;
			IPPU.SkippedFrames = 0;
			IPPU.RenderThisFrame = TRUE;
		} else {
			++IPPU.SkippedFrames;
			IPPU.RenderThisFrame = FALSE;
		}
		return;
	}

	if (os9x_speedlimit){
		waited=0;

		if (IPPU.RenderThisFrame) {//if we have draw a frame, sync speed
		  if ( timercmp( &next1, &now, < ) ){
		  	//too slow
				/*unsigned int lag;
				lag = (now.tv_sec - next1.tv_sec) * 1000000 + now.tv_usec - next1.tv_usec;
				if ( lag >= 1000000*1 ){ //1s lag => reset
					next1 = now;
				} else if (lag <= MIN_AUTOFRAME_LAG) waited=1;*/
				//reset time
				next1 = now;
		  } else {
		  	//too fast,
		  	//wait to sync
		  	waited = (now.tv_sec - next1.tv_sec) * 1000000 + now.tv_usec - next1.tv_usec;
		  	while ( timercmp( &next1, &now, > ) ){
				long remain = (next1.tv_sec - now.tv_sec) * 1000000L + (next1.tv_usec - now.tv_usec);
				if (remain > 2000) {
					sceKernelDelayThread((SceUInt)(remain - 1500));
				}
				sceKernelLibcGettimeofday( &now, 0 );
		  	}
		  }
		}

	  // update next timer value
	  if (!os9x_fpslimit) {
	  	next1.tv_usec += ((Settings.PAL?1000000/50:1000000/60));
	  } else {
	  	next1.tv_usec += 1000000/os9x_fpslimit;
	  }
	  while ( next1.tv_usec >= 1000000 ){
	  	next1.tv_sec += 1;
      next1.tv_usec -= 1000000;
	  }
	}

	if (Settings.SkipFrames==AUTO_FRAMERATE) {
		//AUTO FRAME SKIPPING
		if (IPPU.RenderThisFrame) {
			//WE HAVE RENDERED A FRAME, so sync was performed
	  	if (!waited && (os9x_autofskip_SkipFrames<os9x_autofskip_MaxSkipFrames) ) {
	  		//it was too slow
				os9x_autofskip_SkipFrames++;
			} else {
				//it was too fast
				//perhaps add a limit to wait => if (wait>LIMIT) os9x_autofskip_SkipFrames--...
				if (os9x_autofskip_SkipFrames) os9x_autofskip_SkipFrames--;
			}
		}
		IPPU.RenderThisFrame = ++IPPU.SkippedFrames > os9x_autofskip_SkipFrames;
		if ( IPPU.RenderThisFrame ) IPPU.SkippedFrames = 0;
	} else {
		IPPU.RenderThisFrame = ++IPPU.SkippedFrames > Settings.SkipFrames;
		if ( IPPU.RenderThisFrame ) IPPU.SkippedFrames = 0;
	}


}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
const char *S9xGetFilename( const char *e )
{
	static char filename [_MAX_PATH + 1];
	char drive [_MAX_DRIVE + 1];
	char dir [_MAX_DIR + 1];
	char fname [_MAX_FNAME + 1];
	char ext [_MAX_EXT + 1];

	_splitpath (Memory.ROMFilename, drive, dir, fname, ext);
	_makepath (filename, drive, dir, fname, e);

	return (filename);
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
extern "C" const char *S9xGetSaveFilename( const char *e ) {
	static char filename[_MAX_PATH + 1];
	const char *base;
	const char *dot;
	size_t dir_len, name_len, ext_len;

	dir_len = strlen(SaveDir);
	if (dir_len >= sizeof(filename)) dir_len = sizeof(filename) - 1;
	memcpy(filename, SaveDir, dir_len);

	base = strrchr(Memory.ROMFilename, '/');
	if (!base) {
		base = Memory.ROMFilename;
		if (dir_len > 0 && filename[dir_len - 1] != '/' && dir_len < sizeof(filename) - 1)
			filename[dir_len++] = '/';
	}
	dot = strrchr(base, '.');
	if (!dot || dot < base) dot = base + strlen(base);

	name_len = (size_t)(dot - base);
	if (name_len >= sizeof(filename) - dir_len) name_len = sizeof(filename) - 1 - dir_len;
	memcpy(filename + dir_len, base, name_len);

	ext_len = e ? strlen(e) : 0;
	if (ext_len >= sizeof(filename) - dir_len - name_len) ext_len = sizeof(filename) - 1 - dir_len - name_len;
	if (ext_len > 0) memcpy(filename + dir_len + name_len, e, ext_len);
	filename[dir_len + name_len + ext_len] = '\0';

	return (filename);
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
bool8 S9xInitUpdate() {
	os9x_renderingpass=0;

	if (os9x_softrendering>=2) {//GU mode
		sceGuStart(0,list);



		/* setup view port */
		//sceGuOffset(2048 - (256/2),2048 - (240/2));
		//sceGuViewport(2048,2048,256,240);
		sceGuDrawBufferList(GU_PSM_5551,(void*)(512*272*2*2+256*240*2+2*256*256*2),256);

		/*clear screen */
		sceGuScissor(0,0,256,os9x_snesheight);
		sceGuClearColor(0);
		//sceGuClearDepth(0);
		sceGuClear(GU_COLOR_BUFFER_BIT/*|GU_DEPTH_BUFFER_BIT*/);

		sceGuFinish();

	}

	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
extern "C" void resync_var(){

    if (os9x_fskipvalue==AUTO_FSKIP) {
    	Settings.SkipFrames=AUTO_FRAMERATE;
    	os9x_autofskip_SkipFrames=0;
    	os9x_speedlimit=1;
    } else Settings.SkipFrames=os9x_fskipvalue;

    //uncaching stuff
    int tmp=os9x_apuenabled;
    *os9x_apuenabled_ptr=tmp;
		Settings.NextAPUEnabled = Settings.APUEnabled = (os9x_apuenabled==1)||(os9x_apuenabled==2);

		/*if ((!os9x_apuenabled)||(os9x_apuenabled==3))*/ os9x_hack|=APU_FIX;

		os9x_snesheight=(Settings.PAL&&(!os9x_forcepal_ntsc)?240:224);

		set_cpu_clock();

		sceKernelLibcGettimeofday( &s_tvStart, 0 );
		os9x_autosavetimer_tv=s_tvStart;

		//reset timer for synchro stuff
		next1.tv_sec = next1.tv_usec = 0;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void SetGeCallback(void);

void before_pause(){
	sceGuSync(0, 0);
	sceGuSetCallback(GU_CALLBACK_FINISH, NULL);
	sceKernelDcacheWritebackInvalidateAll();
	pgScreenFrame(2, 0);
	//os9x_paused=1;
	os9x_paused=*os9x_paused_ptr=1;
//#ifndef ME_SOUND
	StopSoundThread();
//#endif
#ifndef ME_SOUND
	scePowerSetClockFrequency(222,222,111);
#endif
	//scePowerSetClockFrequency(300,300,150);
	Settings.Paused = TRUE;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void after_pause(){
	pgFillAllvram(0);
	Settings.Paused = false;
	//os9x_paused=0;
	os9x_paused=*os9x_paused_ptr=0;
	//reinit blitter
	blit_reinit();
	SetGeCallback();
	//invalidate all gfx caches
	ZeroMemory (IPPU.TileCached [TILE_2BIT], MAX_2BIT_TILES<<1);
  ZeroMemory (IPPU.TileCached [TILE_4BIT], MAX_4BIT_TILES<<1);
  ZeroMemory (IPPU.TileCached [TILE_8BIT], MAX_8BIT_TILES<<1);
  tile_askforreset(-1);
  //
	resync_var();
#ifdef ME_SOUND
	if (os9x_apuenabled==2)	S9xSetSoundMute( false );
	else S9xSetSoundMute( true );
#endif
	InitSoundThread();
#ifndef ME_SOUND
	if (os9x_apuenabled==2)	S9xSetSoundMute( false );
	else S9xSetSoundMute( true );
#endif
}
////////////////////////////////////////////////////////////////////////////////////////
// Ge Callback
////////////////////////////////////////////////////////////////////////////////////////
SceKernelTimeval	now;
	unsigned long long	diff;
	static int fps_val=0;
	static int real_fps_val=0;
int g_cbid;
#define pg_vramtop ((char *)0x04000000)
// Ge render callback
static volatile int g_ge_last_pass = 0;
static volatile int g_ge_overlay_pending = 0;
static void GeCallback(int id)
{
	if (id != 1) return;
	swap_buf^=1;
	pg_drawframe=swap_buf^1;

	if (os9x_showpass) {
		g_ge_last_pass = os9x_renderingpass;
		g_ge_overlay_pending = 1;
	}
	os9x_renderingpass=0;

	if (os9x_TurboMode || os9x_lowbat) {
		g_ge_overlay_pending = 1;
	}

	s_iFrameReal++;
	if (os9x_showfps) {
		static u32 s_last_fps_us = 0;
		u32 now_us = sceKernelGetSystemTimeLow();
		if (s_last_fps_us == 0) {
			s_last_fps_us = now_us;
		} else {
			u32 elapsed = (now_us - s_last_fps_us) / 1000000u;
			if (elapsed >= 2u) {
				fps_val = s_iFrame / (int)elapsed;
				real_fps_val = s_iFrameReal / (int)elapsed;
				s_last_fps_us = now_us;
				s_iFrame = 0;
				s_iFrameReal = 0;
				g_ge_overlay_pending = 1;
			}
		}
	}
	//MyCounter_drawCount();
/*	{
		char st[108];
///////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////////
//		volatile PROCESS_EVENT *pEvent = (PROCESS_EVENT *)UNCACHE_PTR(&g_stProcessEvent);
//		sprintf(st,"%02X, %02X, %02X, %02X, %02X",
//			pEvent->wCallCount, pEvent->wSuspend, pEvent->bMeWorking, pEvent->bMeQueuePtr, pEvent->bMainQueuePtr);
//		pgPrintBG(0,2,0xFFFF,st);
		SAPUEVENTS *pEvent2 = (SAPUEVENTS *)UNCACHE_PTR(&stAPUEvents);\
		sprintf(st,"E1[%04X,%04X] E2[%04X,%04X], RW[%04X,%04X]",
			pEvent2->apu_event1_cpt1&0xFFFF, pEvent2->apu_event1_cpt2&0xFFFF,
			pEvent2->apu_event2_cpt1&0xFFFF, pEvent2->apu_event2_cpt2&0xFFFF,
			pEvent2->apu_ram_write_cpt1&0xFFFF, pEvent2->apu_ram_write_cpt2&0xFFFF);
		pgPrintBG(0,2,0xFFFF,st);
		sprintf(st,"%08X, %08X, %08X",
			pEvent2->APU_Cycles, pEvent2->apu_glob_cycles, cpu_glob_cycles);
		pgPrintBG(0,3,0xFFFF,st);
		sprintf(st,"[%08X,%08X,%08X,%08X]",
			pEvent2->adwParam[0], pEvent2->adwParam[1], pEvent2->adwParam[2], pEvent2->adwParam[3]);
		pgPrintBG(0,4,0xFFFF,st);
	}*/

	/*{
		char st[32];
		sprintf(st,"%08X",os9x_updatepadFrame);
		pgPrintBG(CMAX_X-10,7,0xFFFF,st);
	}*/

	sceDisplaySetFrameBuf(pg_vramtop+(pg_drawframe?FRAMESIZE:0),LINESIZE,1,
		os9x_vsync ? PSP_DISPLAY_SETBUF_NEXTFRAME: PSP_DISPLAY_SETBUF_IMMEDIATE);
}

void SetGeCallback(void)
{
	sceGuSetCallback(GU_CALLBACK_FINISH, GeCallback);
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
