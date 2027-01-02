#include "platform/app_module_common.h"
int init_snes_rom() {
	///////////////////
	//Settings
	///////////////////
	memset( &Settings, 0, sizeof( Settings ) );
	memset( &Cheat, 0, sizeof( struct SCheatData ) );
	// ROM Options
	Settings.SDD1Pack = true;
  Settings.ForceLoROM = false;
  Settings.ForceInterleaved = false;
  Settings.ForceNotInterleaved = false;
  Settings.ForceInterleaved = false;
  Settings.ForceInterleaved2 = false;
  Settings.ForcePAL = false;
  Settings.ForceNTSC = false;
  Settings.ForceHeader = false;
  Settings.ForceNoHeader = false;
  // Sound options
  Settings.SoundSync = 0;
  Settings.InterpolatedSound = true;
  Settings.SoundEnvelopeHeightReading = true;
  Settings.DisableSoundEcho = false;
  Settings.DisableMasterVolume = false;
  Settings.Mute = FALSE;
  Settings.SoundSkipMethod = 0;
  Settings.SoundPlaybackRate = os9x_sndfreq;
  Settings.SixteenBitSound = true;
  Settings.Stereo = true;
  Settings.AltSampleDecode = 0;//os9x_sampledecoder;
  Settings.ReverseStereo = FALSE;
  Settings.SoundBufferSize = 1024;//4;
  Settings.SoundMixInterval = 0;//20;
	Settings.DisableSampleCaching=TRUE;
	Settings.FixFrequency = true;
	// Tracing options
  Settings.TraceDMA = false;
  Settings.TraceHDMA = false;
  Settings.TraceVRAM = false;
  Settings.TraceUnknownRegisters = false;
  Settings.TraceDSP = false;
  // Joystick options
  Settings.SwapJoypads = false;
  Settings.JoystickEnabled = false;
	// ROM timing options (see also H_Max above)
  Settings.PAL = false;
  Settings.FrameTimePAL = 20;
  Settings.FrameTimeNTSC = 17;
  // CPU options
  Settings.CyclesPercentage = os9x_CyclesPercentage;
  Settings.Shutdown = true;
  Settings.ShutdownMaster = true;
  Settings.NextAPUEnabled = Settings.APUEnabled = (os9x_apuenabled==1)||(os9x_apuenabled==2);
#ifdef DEBUGGER
  Settings.DisableIRQ = os9x_DisableIRQ;
#endif
  Settings.Paused = false;
  Settings.H_Max = SNES_CYCLES_PER_SCANLINE;
  Settings.HBlankStart = (256 * Settings.H_Max) / SNES_HCOUNTER_MAX;
  if (os9x_fskipvalue==AUTO_FSKIP) {
  	Settings.SkipFrames=AUTO_FRAMERATE;
  	os9x_autofskip_SkipFrames=0;
  } else Settings.SkipFrames=os9x_fskipvalue;
  // ROM image and peripheral options
  Settings.ForceSuperFX = false;
  Settings.ForceNoSuperFX = false;
  Settings.MultiPlayer5 = true;
  Settings.Mouse = true;
  Settings.SuperScope = true;
  Settings.MultiPlayer5Master = true;
  Settings.SuperScopeMaster = true;
  Settings.MouseMaster = true;
  Settings.SuperFX = false;
  // SNES graphics options
  Settings.BGLayering = false;
  Settings.DisableGraphicWindows = false;
  Settings.ForceTransparency = false;
  Settings.ForceNoTransparency = false;
  Settings.DisableHDMA = os9x_DisableHDMA;
  Settings.Mode7Interpolate = false;
  Settings.DisplayFrameRate = false;

  Settings.SixteenBit = 1;
  Settings.Transparency = 1;
  Settings.SupportHiRes = false;

  Settings.AutoSaveDelay = 1;
  Settings.ApplyCheats = true;

  os9x_TurboMode = 0;
  Settings.TurboSkipFrames = 20;
  Settings.AutoMaxSkipFrames = 10;

  Settings.ForcedPause = 0;
  Settings.StopEmulation = TRUE;
  Settings.Paused = FALSE;
  Settings.HBlankStart = (256 * Settings.H_Max) / SNES_HCOUNTER_MAX;

  ///////////////////
  ///////////////////
  if (  !Memory.Init() ) {
  	msgBoxLines(s9xTYL_msg[ERR_INIT_SNES], 2 * 60);
		return -1;
	}
	S9xInitSound( Settings.SoundPlaybackRate, Settings.Stereo, Settings.SoundBufferSize );
	S9xSetSoundMute( TRUE );

	uint32 saved_flags = CPU.Flags;

	//msgBoxLines("Loading ROM...",0);
	pgCopyScreen();

	if ( !Memory.LoadROM( rom_filename ) ){
		Memory.Deinit();
		msgBoxLines(s9xTYL_msg[ERR_LOADING_ROM], 60 * 2);
		return -1;
	} else {
		Memory.LoadSRAM( (char*)S9xGetSaveFilename( ".SRM" ) );

		if (!bypass_rom_settings) {
			if (int ret=load_rom_settings(Memory.ROMCRC32)) {
				if (ret==-3) {
					msgBoxLines(s9xTYL_msg[SETTINGS_NOTCOMPLETE], 60 * 3);
				}
				else {
					msgBoxLines(s9xTYL_msg[SETTINGS_NOTFOUND], 10);
					if (load_rom_settings(0)) {
						if (!os9x_lowbat) save_rom_settings(0,"default");
					}
				}
			}
		} else {
			msgBoxLines(s9xTYL_msg[SETTINGS_FORCING_DEFAULT], 10);
			if (load_rom_settings(0)) {
					if (!os9x_lowbat) save_rom_settings(0,"default");
			}
		}


		//net stuff, called here to have settings loaded and so server can broadcast them
		if (os9x_netplay) {
#ifdef USE_ADHOC
				if (os9x_adhoc_active) { //if adhoc active, close it first
					adhocTerm();
					os9x_adhoc_active=0;
				}
				if (psp_initadhocgame()) { //try to initiate a adhoc game
					msgBoxLines(s9xTYL_msg[ADHOC_INIT_ERR], 60);
					adhocTerm();  //unavailable, no netplay
					os9x_adhoc_active=0;
					os9x_netplay=0;
				} else {
					os9x_adhoc_active=1; //netplay ready
					os9x_padfirstcall=1;
					os9x_applyhacks=0;

					if (os9x_conId==1) { //server
						sceKernelDelayThread(4000000); //wait 4s
						net_send_settings();
					} else {
						net_receive_settings();

					}

				}
#endif
		}

		if ((os9x_applyhacks)&&(os9x_findhacks(Memory.ROMCRC32))) {
			msgBox("Speedhacks encontrados, aplicando...",30);
		}
	}

	CPU.Flags = saved_flags;

	S9xInitDisplay(0, NULL);
	if ( !S9xGraphicsInit() ){
		Memory.Deinit();
		msgBoxLines(s9xTYL_msg[ERR_INIT_GFX], 60 * 2);
		return -1;
	}




	if (os9x_apuenabled==2){
		S9xSetSoundMute( false );
	}
#ifdef __DEBUG_SNES_
	os9x_load(DEBUG_SAVE_SLOT);
#endif

	os9x_paused=*os9x_paused_ptr=0;
	resync_var();
	InitSoundThread();
	if (os9x_apuenabled==2)	S9xSetSoundMute( false );
	else S9xSetSoundMute( true );

	in_emu=1;

	s_iFrame = 0;
	s_TotalFrame = 0;
	os9x_updatepadFrame = 0;
	os9x_snespad=0;
	os9x_oldsnespad=0;
	memset(os9x_netsnespad,0,sizeof(os9x_netsnespad));;memset(os9x_netcrc32,0,sizeof(os9x_netcrc32));
	os9x_netsynclost=0;
	os9x_oldframe=0;
	os9x_updatepadcpt=0;

	return 0;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void close_snes_rom(){
	os9x_paused=*os9x_paused_ptr=1;
	StopSoundThread();
#ifndef ME_SOUND
	scePowerSetClockFrequency(222,222,111);
#endif
	Settings.Paused = TRUE;

	S9xGraphicsDeinit();
	Memory.Deinit();

	S9xCloseSoundDevice();
}

//struct SAPUPACK
//{
//	struct SAPURegisters APURegisters;	// 8bytes
//	struct SIAPU IAPU;					// 20bytes
//	struct SAPU APU;					// 228bytes
//};
#if 0
void me_apu_debug_me_StartSound (){
	me_sound_t *p=(me_sound_t *)((int)(&me_sound_data)|0x40000000);

	sceKernelDcacheWritebackInvalidateAll();
	CallME(me_data, (int)(&me_Dummy),0, -1, 0, 0, 0); // all we want is the ME to inv its dcache

	//p->buffer[0]=(uint8 *)( ((int)SoundBuffer[0])|0x40000000 );
	//p->buffer[1]=(uint8 *)( ((int)SoundBuffer[1])|0x40000000 );
	//p->buffer[2]=(uint8 *)( ((int)SoundBuffer[2])|0x40000000 );
	//p->buffer[3]=(uint8 *)( ((int)SoundBuffer[3])|0x40000000 );
	//if(p->buffer_idx<0 || p->buffer_idx>2)
	//	p->buffer_idx=2;
	//p->sample_count=((stSoundStatus.buffer_size))>>1;
	//p->freqratio=snd_freqratio;
	//p->os9x_apuenabled_ptr=(int*)( ((int)&os9x_apuenabled)|0x40000000);
	//p->os9x_paused_ptr=(int*)( ((int)&os9x_paused)|0x40000000);
	p->exit=0;
	BeginME(me_data, (int)(&me_MixSound), (int)p,-1,0,-1, 0);
}
int me_apu_debug_S9xProcessSound (SceSize ,void *) {
	int i;
	uint8 *apu_ram_save;
	//u32 sample_count=(stSoundStatus.buffer_size)>>1;
	//memset((char*)SoundBuffer[0],0,sample_count*2);
	//memset((char*)SoundBuffer[1],0,sample_count*2);
	//for (i = 0; i < 256; i++) S9xAPUCycles [i] = (int)S9xAPUCycleLengths [i] * (int)(IAPU.OneCycle) *os9x_apu_ratio / 256;
	//me_apu_debug_me_StartSound();
	me_sound_t *p=(me_sound_t *)((int)(&me_sound_data)|0x40000000);
	p->mixsample_flag=0;
	me_apu_debug_me_StartSound();
	do {
		if (!Settings.ThreadSound) break;
		i=p->buffer_idx;
		p->mixsample_flag=1;
		if ((os9x_apuenabled==2)&&(!os9x_paused)) {
			sceAudioOutputPannedBlocking( (stSoundStatus.sound_fd), MAXVOLUME, MAXVOLUME, (char*)((int)SoundBuffer[i]|0x00000000));
			//sprintf(me_debug_str,"mixsample_flag:%d\n",p->mixsample_flag);
		} else {
			sprintf(me_debug_str,"a:%dp:%d\n",os9x_apuenabled,os9x_paused);
			sceKernelDelayThread(200*1000);//200ms wait
		}
	} while (Settings.ThreadSound);
	p->exit=1;
	WaitME(me_data);
  return (0);
}
void me_apu_debug(int flag)
{
	if(flag==0)
	{
//		os9x_paused=*os9x_paused_ptr=1;
		StopSoundThread();
//		Settings.Paused = TRUE;

		msgBoxLines(s9xTYL_msg[APU_DEBUGGING], 10);

//		pgFillAllvram(0);
//		Settings.Paused = false;
		//os9x_paused=0;
//		os9x_paused=*os9x_paused_ptr=0;
		//reinit blitter
//		blit_reinit();
		//invalidate all gfx caches
//		ZeroMemory (IPPU.TileCached [TILE_2BIT], MAX_2BIT_TILES<<1);
//		ZeroMemory (IPPU.TileCached [TILE_4BIT], MAX_4BIT_TILES<<1);
//		ZeroMemory (IPPU.TileCached [TILE_8BIT], MAX_8BIT_TILES<<1);
//		tile_askforreset(-1);
//		resync_var();
//		if (os9x_apuenabled==2)	S9xSetSoundMute( false );
//		else S9xSetSoundMute( true );
			apu_init_after_load|=4;

			//InitSoundThread();

		if (g_sndthread!=-1) {ErrorExit( "Thread Exist" );return;}
		g_sndthread = sceKernelCreateThread( "sound thread", (SceKernelThreadEntry)me_apu_debug_S9xProcessSound, 0x8, 256*1024, 0, 0 );
		if ( g_sndthread < 0 ){ErrorExit( "Thread failed" );return;}
//		Settings.SoundPlaybackRate = os9x_sndfreq;
//		snd_freqratio = (u32)(Settings.SoundPlaybackRate)*(1<<16) / 44100;
//		snd_freqerr=0;
//		samples_error=0;
////		current_SoundBuffer=0;
//		S9xSetPlaybackRate( Settings.SoundPlaybackRate  );
		Settings.ThreadSound = true;
		sceKernelStartThread( g_sndthread, 0, 0 );
		sceKernelDelayThread(100*1000);
		while (apu_init_after_load) {
			sceKernelDelayThread(100*1000);
		}

	}
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void open_snes_rom() {
	if (init_snes_rom()) {
		close_snes_rom();
		return;
	}
	os9x_getnewfile=0;
	os9x_notfirstlaunch=1;
	pgFillAllvram(0);pgScreenFrame(2,0);
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////

uint32 g_nCount;
clock_t g_ulStart;

void MyCounter_Init(void)
{
	g_nCount = 0;
	g_ulStart = sceKernelLibcClock();
	debug_count=0;
	//for(int i=0;i<100;i++)debug_counts[i]=0;
}
static void MyCounter_drawCount()
{
	//if(!os9x_showcounter)
	//	return;
	if(!os9x_showfps)
		return;

	if (g_ulStart != 0xFFFFFFFF) {
		clock_t dwTime = sceKernelLibcClock();
		if (20000000 < dwTime - g_ulStart) {
			g_ulStart = 0xFFFFFFFF;
		}
		else {
			g_nCount++;
		}
	}
	char szBuf[16];
	sprintf(szBuf,"%d",g_nCount);
	pgPrintBG(0,0,0xffff,szBuf);
return;
	//pgPrintBG(0,1,0xffff,debug_str);
	//sprintf(szBuf,"%d",debug_count);
	//pgPrintBG(0,2,0xffff,szBuf);
	////pgPrintBG(0,2,0xffff,debug_str);
	//pgPrintBG(0,3,0xffff,me_debug_str);


	//sprintf(szBuf,"%d:%d:%d",debug_counts[0],debug_counts[1],debug_counts[2]);
	//pgPrintBG(0,4,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[3],debug_counts[4],debug_counts[5]);
	//pgPrintBG(0,5,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[6],debug_counts[7],debug_counts[8]);
	//pgPrintBG(0,6,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[9],debug_counts[10],debug_counts[11]);
	//pgPrintBG(0,7,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[12],debug_counts[13],debug_counts[14]);
	//pgPrintBG(0,8,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[15],debug_counts[16],debug_counts[17]);
	//pgPrintBG(0,9,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[18],debug_counts[19],debug_counts[20]);
	//pgPrintBG(0,10,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[21],debug_counts[22],debug_counts[23]);
	//pgPrintBG(0,11,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[24],debug_counts[25],debug_counts[26]);
	//pgPrintBG(0,12,0xffff,szBuf);
	//sprintf(szBuf,"%d:%d:%d",debug_counts[30],debug_counts[31],debug_counts[32]);//IPPU.ClipFixMaxCount;
	//pgPrintBG(0,14,0x8fff,szBuf);
	//sprintf(szBuf,"BG:%d",PPU.BGMode);
	//pgPrintBG(0,15,0xffff,szBuf);
	//sprintf(szBuf,"SC%d:MC%d",debug_counts[SUBSCREEN_COLOUR_WINDOW],debug_counts[MAINSCREEN_COLOUR_WINDOW]);//subscreen colour window handling
	//pgPrintBG(0,16,0xffff,szBuf);

	//sprintf(szBuf,"FIX:%d,%d,%d,%d,%d",debug_counts[FIXCOLORCOUNT_ON_NO_COLOUR_WINDOW],debug_counts[FIXCOLORCOUNT_ON_COLOUR_WINDOW],
	//	debug_counts[44],debug_counts[45],debug_counts[46]);
	//pgPrintBG(0,18,0xffff,szBuf);
	//sprintf(szBuf,"COL:%d,%d,%d",debug_counts[MAINCOLORCOUNT_NO_CLIP],debug_counts[MAINCOLORCOUNT_CLIP],debug_counts[PALETTE_CAHNGE_COUNT]);
	//pgPrintBG(0,19,0xffff,szBuf);
	//sprintf(szBuf,"TRANS:%d,%d",debug_counts[TRANCE_COUNT],debug_counts[NO_TRANCE_COUNT]);
	//pgPrintBG(0,20,0xffff,szBuf);

	//sprintf(szBuf,"STRC:%d,%d",Settings.SRTC,Memory.HiROM);
	//pgPrintBG(0,18,0xffff,szBuf);

	//
	//
	for(int i=0;i<100;i++)debug_counts[i]=0;
	//
	//sprintf(szBuf,"%d",APURegistersUncached.PC);
	//pgPrintBG(0,4,0xffff,szBuf);
	//sprintf(szBuf,"M%d",apu_glob_cycles_Main>>5);
	//pgPrintBG(0,5,0xffff,szBuf);
	//sprintf(szBuf,"A%d",apu_event1_cpt1>>5);
	//pgPrintBG(0,6,0xffff,szBuf);

}

time_t GetCurrentTime()
{
	SceKernelTimeval tv = {0, 0};
	time_t cur_time;
	sceKernelLibcGettimeofday(&tv, NULL);
	cur_time = (time_t)tv.tv_sec;
	cur_time += os9x_timezone * 60 + os9x_daylsavings * 3600;
	return cur_time;
}
