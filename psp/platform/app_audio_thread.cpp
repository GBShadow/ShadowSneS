#include "platform/app_module_common.h"
#include "core/input_autofire.h"
extern int os9x_audio_volume;
static int S9xProcessSound (SceSize ,void *) {
	int i;
#ifndef ME_SOUND
	uint8 *apu_ram_save;
#endif
	u32 sample_count=(stSoundStatus.buffer_size)>>1;
//debug_log( "Thread start!" );
	memset((char*)SoundBuffer[0],0,sample_count*2);
	memset((char*)SoundBuffer[1],0,sample_count*2);

#ifndef ME_SOUND
	apu_ram_save=IAPU.RAM;
	memcpy(&IAPU,&IAPUuncached,sizeof(struct SIAPU));
	IAPU.RAM=apu_ram_save;
	memcpy(IAPU.RAM,IAPUuncached.RAM,0x10000);

	memmove(&APUPack.APU,&APUuncached,sizeof(struct SAPU));
#endif
	//do it each time since it's updatable from menu
	for (i = 0; i < 256; i++) S9xAPUCycles [i] = (int)S9xAPUCycleLengths [i] * (int)(IAPU.OneCycle) *os9x_apu_ratio / 256;
#ifndef ME_SOUND
	memcpy(&APURegisters,&APURegistersUncached,sizeof(struct SAPURegisters));

	IAPU.DirectPage+=(IAPU.RAM)-(IAPUuncached.RAM);
	IAPU.PC+=(IAPU.RAM)-(IAPUuncached.RAM);
#endif
#ifdef ME_SOUND
	//sceKernelDcacheWritebackInvalidateAll();
	me_StartSound();
	me_sound_t *p=(me_sound_t *)((int)(&me_sound_data)|0x40000000);
	volatile bool8 *thread_sound_ptr = &Settings.ThreadSound;
	//sceKernelDelayThread(1000);
	do {
		if (!*thread_sound_ptr) break;
		while (p->mixsample_flag && *thread_sound_ptr) {
			sceKernelDelayThread(100);
		}
		if (!*thread_sound_ptr) break;
		//play buffer
		i=p->buffer_idx;
		p->mixsample_flag=1;

		if ((os9x_apuenabled==2)&&(!os9x_paused)) {
			int vol = os9x_audio_volume_scale(MAXVOLUME, os9x_audio_volume);
			sceAudioOutputPannedBlocking( (stSoundStatus.sound_fd), vol, vol, (char*)((int)SoundBuffer[i]|0x00000000));
		} else {
			// [Shoey] Uncommented next 2 lines
			//memset((char*)SoundBuffer[current_SoundBuffer],0,sample_count*2);
			//sceAudioOutputPannedBlocking( (so->sound_fd), MAXVOLUME, MAXVOLUME, (char*)((int)SoundBuffer[i]|0x00000000));
			sceKernelDelayThread(200*1000);//200ms wait
		}
	} while (*thread_sound_ptr);
	p->exit=1;
	WaitME(me_data);
	memcpy(&APUPack,(void*)UNCACHE_PTR(&APUPack),sizeof(struct SAPUPACK));
	memcpy(&SoundData,(void*)UNCACHE_PTR(&SoundData),sizeof(SSoundData));
	memcpy((void*)NORMAL_PTR(IAPU.RAM),(void*)UNCACHE_PTR(IAPU.RAM),0x10000);

#else
	volatile bool8 *thread_sound_ptr = &Settings.ThreadSound;
	do {
		int i;
		u32 *src,*dst;

		//check if reset or load snapshot occured
		int pending_apu_init = __atomic_exchange_n(&apu_init_after_load, 0, __ATOMIC_ACQ_REL);
		if (pending_apu_init) {
			if (pending_apu_init & 1) {
				S9xResetSound (TRUE);

				apu_ram_save=IAPU.RAM;
				memcpy(&IAPU,&IAPUuncached,sizeof(struct SIAPU));
				IAPU.RAM=apu_ram_save;
				memcpy(IAPU.RAM,IAPUuncached.RAM,0x10000);

//				memcpy(&APUPack.APU,&APUuncached,sizeof(struct SAPU));
				//do it each time since it's updatable from menu
				for (i = 0; i < 256; i++) S9xAPUCycles [i] = (int)S9xAPUCycleLengths [i] * (int)(IAPU.OneCycle) *os9x_apu_ratio / 256;

				memcpy(&APURegisters,&APURegistersUncached,sizeof(struct SAPURegisters));
				IAPU.DirectPage+=(IAPU.RAM)-(IAPUuncached.RAM);
  			IAPU.PC+=(IAPU.RAM)-(IAPUuncached.RAM);

    		S9xSetEchoEnable (0);
    	}
			if (pending_apu_init & 2) {
				(IAPU.PC) = (IAPU.RAM) + (APURegisters.PC);

				S9xAPUUnpackStatus ();
				if (APUCheckDirectPage ()) (IAPU.DirectPage) = (IAPU.RAM) + 0x100;
				else(IAPU.DirectPage) = (IAPU.RAM);
				S9xFixSoundAfterSnapshotLoad ();
				if (os9x_apuenabled==2) S9xSetSoundMute( false );
			}
		}

		if ((os9x_apuenabled==2)&&(!os9x_paused)&&((apu_init_after_load)==0) ) {
			if (snd_freqratio==(1<<16)) { // 1/1
	  			S9xMixSamples((uint8*)SoundBuffer[current_SoundBuffer],sample_count);//stereo & 16bits
	  		} else if (snd_freqratio==(1<<15)) { // 1/2
	  			S9xMixSamples((uint8*)SoundBuffer[2],sample_count>>1);//stereo & 16bits
				src=(u32*)SoundBuffer[2];
	  			dst=(u32*)SoundBuffer[current_SoundBuffer];
	  			for (i=sample_count>>2;i;i--) {
	  				*dst++=*src;
	  				*dst++=*src++;
	  			}
	  		} else { //generic case, missing some real interpolation
	  			S9xMixSamples((uint8*)SoundBuffer[2],(sample_count*snd_freqratio)>>16);//stereo & 16bits
				src=(u32*)SoundBuffer[2];
	  			dst=(u32*)SoundBuffer[current_SoundBuffer];
	  			for (i=sample_count>>1;i;i--) {
	  				*dst++=*src;
	  				snd_freqerr+=snd_freqratio;
	  				if (snd_freqerr&(1<<16)) {
		  				snd_freqerr&=(1<<16)-1;
	  					src++;
	  				}
	  			}
			}
	  		i=current_SoundBuffer;
			{
				int vol = os9x_audio_volume_scale(MAXVOLUME, os9x_audio_volume);
  				sceAudioOutputPannedBlocking( (stSoundStatus.sound_fd), vol, vol, (char*)SoundBuffer[i]);
			}
  			current_SoundBuffer^=1;
		} else {
  			//memset((char*)SoundBuffer[current_SoundBuffer],0,sample_count*2);
  			//sceAudioOutputPannedBlocking( (so->sound_fd), MAXVOLUME, MAXVOLUME, (char*)SoundBuffer[i]);
  			sceKernelDelayThread(200*1000);//200ms wait
  		}

  	//i=current_SoundBuffer;
  	//sceAudioOutputPannedBlocking( (so->sound_fd), MAXVOLUME, MAXVOLUME, (char*)SoundBuffer[i]);
  	//current_SoundBuffer^=1;

  } while (*thread_sound_ptr);



#endif

#ifndef ME_SOUND
	(APURegisters.PC) = (IAPU.PC) - (IAPU.RAM);
	S9xAPUPackStatus ();
	memcpy(&APURegistersUncached,&APURegisters,sizeof(struct SAPURegisters));

	apu_ram_save=IAPUuncached.RAM;
	memcpy(&IAPUuncached,&IAPU,sizeof(struct SIAPU));
	IAPUuncached.RAM=apu_ram_save;
	memcpy(IAPUuncached.RAM,IAPU.RAM,0x10000);

	IAPUuncached.DirectPage+=(IAPUuncached.RAM)-(IAPU.RAM);
	IAPUuncached.PC+=(IAPUuncached.RAM)-(IAPU.RAM);


	//*((int*)(APUPack.APU.OutPorts))=*((int*)(APUPack.APU.OutPorts));//to avoid losing OutPorts value
	memmove(&APUuncached,&APUPack.APU,sizeof(struct SAPU));
	//	debug_log( "thread end");
#endif
  return (0);
}
// main->call
void S9xSuspendSoundProcess(void)
{
#ifdef ME_SOUND
	me_resumeing=true;
	/*
	volatile PROCESS_EVENT *pEvent = (PROCESS_EVENT *)UNCACHE_PTR(&g_stProcessEvent);
	pEvent->abQueueData[pEvent->bMainQueuePtr] = EVENT_SUSPEND;
	pEvent->bMainQueuePtr = (pEvent->bMainQueuePtr + 1) &QUEUE_MASK;
	if (pEvent->bMeWorking) {
		// waits until me starts suspending.
		while (!pEvent->wSuspend) {
			{
				pgPrintBG(0,7,0xFFFF,"possivel travamento");
				pgScreenFlipV();
			}
			;
		}
	}
*/
#endif
}

// main->call
void S9xResumeSoundProcess(void)
{
#ifdef ME_SOUND
	sceKernelDcacheWritebackInvalidateAll();
	me_resumeing=false;
	/*PROCESS_EVENT *pEvent = (PROCESS_EVENT *)UNCACHE_PTR(&g_stProcessEvent);
	pEvent->abQueueData[pEvent->bMainQueuePtr] = EVENT_RESUME;
	pEvent->bMainQueuePtr = (pEvent->bMainQueuePtr + 1) &QUEUE_MASK;
	*/
#endif
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
extern "C" void InitSoundThread(){
//	if (os9x_apuenabled<2) return;
	if (g_sndthread!=-1) return;
	//me_startproc((u32)me_function, (u32)me_data); // [jonny]

	g_sndthread = sceKernelCreateThread( "sound thread", (SceKernelThreadEntry)S9xProcessSound, 0x8, 256*1024, 0, 0 );
	if ( g_sndthread < 0 ){
		ErrorExit( "Thread failed" );
		return;
	}
	Settings.SoundPlaybackRate = os9x_sndfreq;
	snd_freqratio = (u32)(Settings.SoundPlaybackRate)*(1<<16) / 44100;
	snd_freqerr=0;
	samples_error=0;
	current_SoundBuffer=0;
	S9xSetPlaybackRate( Settings.SoundPlaybackRate  );
	//sceKernelDcacheWritebackInvalidateAll();

	Settings.ThreadSound = true;
	sceKernelStartThread( g_sndthread, 0, 0 );

	sceKernelDelayThread(100*1000);
	while (apu_init_after_load) {
		sceKernelDelayThread(100*1000);
	}
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void StopSoundThread(){
	if ( g_sndthread !=-1 ){
		Settings.ThreadSound = false;
		sceKernelWaitThreadEnd( g_sndthread, NULL );
		sceKernelDeleteThread( g_sndthread );
		//me_stopproc();
		g_sndthread=-1;
	}
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
