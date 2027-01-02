#include "platform/app_module_common.h"
////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
bool8 S9xOpenSoundDevice( int mode, bool8 stereo, int buffer_size )
{
	(stSoundStatus.mute_sound)  = TRUE;
	if ( buffer_size <= 0 ){
		return FALSE;
	}
	(stSoundStatus.sound_switch) = 255;
	(stSoundStatus.buffer_size)  = buffer_size;
	(stSoundStatus.encoded)      = FALSE;
	// Initialize channel and allocate buffer
	(stSoundStatus.sound_fd) = sceAudioChReserve( -1, buffer_size, 0 );
	if ( (stSoundStatus.sound_fd) < 0 ){
		return FALSE;
	}
		(stSoundStatus.buffer_size) *= 2;
		(stSoundStatus.buffer_size) *= 2;
	if ( (stSoundStatus.buffer_size) > MAX_BUFFER_SIZE ){
		(stSoundStatus.buffer_size) = MAX_BUFFER_SIZE;
	}
	samples_error = 0;
	current_SoundBuffer = 0;
	S9xSetPlaybackRate( Settings.SoundPlaybackRate  );
	(stSoundStatus.mute_sound)  = FALSE;
	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void S9xCloseSoundDevice()
{
	if ( (stSoundStatus.sound_fd) >= 0 ){
		sceAudioChRelease( (stSoundStatus.sound_fd) );
		(stSoundStatus.sound_fd) = -1;
	}
}

////////////////////////////////////////////////////////////////////////////////////////
// Synchronous process of me-CPU and main-CPU by ruka

#ifdef ME_SOUND
volatile me_sound_t __attribute__((aligned(64))) me_sound_data;

#define	EVENT_SUSPEND	0
#define EVENT_RESUME	1

#define QUEUE_MASK		0x0F

typedef struct {
	uint8 wSuspend;			// me:w main:r
	uint8 wCallCount;		// me:w mian:r
	uint8  bMainQueuePtr;	// me:r main rw
	uint8  bMeQueuePtr;		// me rw
	uint32 dwTimeout;		// me:rw
	uint8 bMeWorking;		// me:w main:r
	uint8 abQueueData[31];	// me:r main:w
	uint32 dwDummy[6];		// aligned dummy
}PROCESS_EVENT;

volatile PROCESS_EVENT __attribute__((aligned(64))) g_stProcessEvent = {0}; // uncache access only
#endif




////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
#ifdef ME_SOUND

int me_Dummy(int v)
{
	return v;
}
#ifdef GFX_TILE_ME
void me_GFX_Execute();
#else
#define me_GFX_Execute()
#endif
#if 1
int me_MixSound(void *pv){
	me_sound_t *p = (me_sound_t*)pv;
	int i;
	u32 *src,*dst;
	memcpy(&APUPack,(void*)UNCACHE_PTR(&APUPack),sizeof(struct SAPUPACK));
	memcpy(&SoundData,(void*)UNCACHE_PTR(&SoundData),sizeof(SSoundData));
	memcpy((void*)NORMAL_PTR(IAPU.RAM),(void*)UNCACHE_PTR(IAPU.RAM),0x10000);
	volatile int *apuenabled_ptr = (volatile int *)p->os9x_apuenabled_ptr;
	volatile int *paused_ptr = (volatile int *)p->os9x_paused_ptr;
	int apuenabled = (*apuenabled_ptr==2)&&(!(*paused_ptr));
	APUPack.apu_event1_cpt1_me=apu_event1_cpt1;
	APUPack.apu_ram_write_cpt1_me=apu_ram_write_cpt1;
		if(me_resumeing)
		{
			//continue;
		}
		//check if reset or load snapshot occured
		if (apu_init_after_load) {
			int intc = pspSdkDisableInterrupts();
   // 		if ((apu_init_after_load)&1) {
			//	S9xResetSound (TRUE);
			//	//do it each time since it's updatable from menu
			//	for (i = 0; i < 256; i++) S9xAPUCycles [i] = (int)S9xAPUCycleLengths [i] * (int)(IAPU.OneCycle) *os9x_apu_ratio / 256;
	  //  		S9xSetEchoEnable (0);
   // 		}
			//if ((apu_init_after_load)&2) {
			//	//(IAPU.PC) = (IAPU.RAM) + (APURegisters.PC);

			//	//S9xAPUUnpackStatus ();
			//	//if (APUCheckDirectPage ()) (IAPU.DirectPage) = (IAPU.RAM) + 0x100;
			//	//else(IAPU.DirectPage) = (IAPU.RAM);
			//	//S9xFixSoundAfterSnapshotLoad ();
			//	//if ((*(p->os9x_apuenabled_ptr)==2)) S9xSetSoundMute( false );
			//}
			apu_init_after_load=0;
			pspSdkEnableInterrupts( intc );
		}
		for (;;) {
		if (p->exit) break;
		me_GFX_Execute();

		apuenabled = (*apuenabled_ptr==2)&&(!(*paused_ptr));
		if (p->mixsample_flag) {
			int next_buffer_idx = p->buffer_idx + 1;
			//p->buffer_idx++;
			if (next_buffer_idx>2) next_buffer_idx=0;

			src=(u32*)(p->buffer[3]);
			dst=(u32*)(p->buffer[next_buffer_idx]);
//			sprintf(me_debug_str,"a%d,p%d\n",*(p->os9x_apuenabled_ptr),*(p->os9x_paused_ptr));
			if (apuenabled){
			//	if(apuenabled){
				if (p->freqratio==(1<<16)) { // 1/1
					S9xMixSamples((uint8*)dst,p->sample_count);
				} else if (p->freqratio==(1<<15)) { // 1/2
					S9xMixSamples((uint8*)src,p->sample_count>>1);
	 				for (i=p->sample_count>>2;i;i--) {
			 			*dst++=*src;
		 				*dst++=*src++;
				 	}
				} else if (p->freqratio==(1<<14)) { // 1/4
			 		S9xMixSamples((uint8*)src,p->sample_count>>2);
				 	for (i=p->sample_count>>3;i;i--) {
			 			*dst++=*src;
			 			*dst++=*src;
			 			*dst++=*src;
			 			*dst++=*src++;
				 	}
				} else { //generic case, missing some real interpolation
					int samples_count_corrected;
					samples_count_corrected=((p->sample_count*(p->freqratio)+(p->freqerr))>>16);
					S9xMixSamples((uint8*)src,samples_count_corrected);
					for (i=p->sample_count>>1;i;i--) {
						*dst++=*src;
						p->freqerr+=p->freqratio;
						if ((p->freqerr)&(1<<16)) {
			  			p->freqerr&=(1<<16)-1;
				 			src++;
			 			}
				 	}
				}
			} else { // paused or apu not enabled
				//sprintf(me_debug_str,"a%d,p%d\n",*(p->os9x_apuenabled_ptr),*(p->os9x_paused_ptr));
				volatile int j = 0;
				for (int k = 0; k < 32 * 1024; k++) j = j + 1;
			}

			p->buffer_idx = next_buffer_idx;
			p->mixsample_flag=0;
		}

		APU_EXECUTE3 ();


	}

	APURegisters.PC = IAPU.PC - IAPU.RAM;
	S9xAPUPackStatus ();
	memcpy((void*)UNCACHE_PTR(&APUPack),&APUPack,sizeof(struct SAPUPACK));
	memcpy((void*)UNCACHE_PTR(IAPU.RAM),(void*)NORMAL_PTR(IAPU.RAM),0x10000);
	memcpy((void*)UNCACHE_PTR(&SoundData),&SoundData,sizeof(SSoundData));
	apu_event1_cpt1=APUPack.apu_event1_cpt1_me;
	apu_ram_write_cpt1=APUPack.apu_ram_write_cpt1_me;
	return 1;
}
#else
int me_MixSound(void *pv){
	me_sound_t *p = (me_sound_t*)pv;
	int i;
	u32 *src,*dst;
	uint8 *apu_ram_save;
//	Uncache_APU_Cycles=Uncache_APU_Cycles+1000;
//apu_init_after_load=0;
//	testval=testval+50000;
//return 0;

	//memcpy(&APUPack,(void*)UNCACHE_PTR(&save_APUPACK_value),sizeof(struct SAPUPACK));
	//memcpy((void*)NORMAL_PTR(IAPU.RAM),(void*)UNCACHE_PTR(save_IAPU_RAM),0x10000);
	volatile int dummy=0;
	for (;;) {
//		while(*os9x_paused_ptr){dummy=dummy+1;}
		if (p->exit) break;
		//if(*p->os9x_paused_ptr){me_sleep(p->os9x_paused_ptr);continue;}
		if(me_resumeing)continue;
		//if(stSoundStatus.mute_sound)
		//	sprintf(me_debug_str,"stSoundStatus.mute_sound:%d\n",stSoundStatus.mute_sound);

		//check if reset or load snapshot occured
		if (apu_init_after_load) {
			int intc = pspSdkDisableInterrupts();
   // 		if ((apu_init_after_load)&1) {
			//	S9xResetSound (TRUE);
			//	//do it each time since it's updatable from menu
			//	for (i = 0; i < 256; i++) S9xAPUCycles [i] = (int)S9xAPUCycleLengths [i] * (int)(IAPU.OneCycle) *os9x_apu_ratio / 256;
	  //  		S9xSetEchoEnable (0);
   // 		}
			//if ((apu_init_after_load)&2) {
			//	(IAPU.PC) = (IAPU.RAM) + (APURegisters.PC);

			//	S9xAPUUnpackStatus ();
			//	if (APUCheckDirectPage ()) (IAPU.DirectPage) = (IAPU.RAM) + 0x100;
			//	else(IAPU.DirectPage) = (IAPU.RAM);
			//	S9xFixSoundAfterSnapshotLoad ();
			//	if ((*(p->os9x_apuenabled_ptr)==2)) S9xSetSoundMute( false );
			//}
			apu_init_after_load=0;
			pspSdkEnableInterrupts( intc );
		}


		if (p->mixsample_flag) {
			int next_buffer_idx = p->buffer_idx + 1;
			//p->buffer_idx++;
			if (next_buffer_idx>2) next_buffer_idx=0;

			src=(u32*)(p->buffer[3]);
			dst=(u32*)(p->buffer[next_buffer_idx]);
//			sprintf(me_debug_str,"a%d,p%d\n",*(p->os9x_apuenabled_ptr),*(p->os9x_paused_ptr));
			if ((*(p->os9x_apuenabled_ptr)==2)&&(!(*(p->os9x_paused_ptr))) ){
				if (p->freqratio==(1<<16)) { // 1/1
					S9xMixSamples((uint8*)dst,p->sample_count);
				} else if (p->freqratio==(1<<15)) { // 1/2
					S9xMixSamples((uint8*)src,p->sample_count>>1);
	 				for (i=p->sample_count>>2;i;i--) {
			 			*dst++=*src;
		 				*dst++=*src++;
				 	}
				} else if (p->freqratio==(1<<14)) { // 1/4
			 		S9xMixSamples((uint8*)src,p->sample_count>>2);
				 	for (i=p->sample_count>>3;i;i--) {
			 			*dst++=*src;
			 			*dst++=*src;
			 			*dst++=*src;
			 			*dst++=*src++;
				 	}
				} else { //generic case, missing some real interpolation
					int samples_count_corrected;
					samples_count_corrected=((p->sample_count*(p->freqratio)+(p->freqerr))>>16);
					S9xMixSamples((uint8*)src,samples_count_corrected);
					for (i=p->sample_count>>1;i;i--) {
						*dst++=*src;
						p->freqerr+=p->freqratio;
						if ((p->freqerr)&(1<<16)) {
			  			p->freqerr&=(1<<16)-1;
				 			src++;
			 			}
				 	}
				}
			} else { // paused or apu not enabled
				//sprintf(me_debug_str,"a%d,p%d\n",*(p->os9x_apuenabled_ptr),*(p->os9x_paused_ptr));
				volatile int j = 0;
				for (int k = 0; k < 32 * 1024; k++) j = j + 1;
			}

			p->buffer_idx = next_buffer_idx;
			p->mixsample_flag=0;
		}
		//else{sprintf(me_debug_str,"mixsample_flag:%d\n",p->mixsample_flag);}

		APU_EXECUTE3 ();


	}
	APURegisters.PC = IAPU.PC - IAPU.RAM;
	S9xAPUPackStatus ();
	memcpy((void*)UNCACHE_PTR(&APUPack),&APUPack,sizeof(struct SAPUPACK));
	memcpy((void*)UNCACHE_PTR(IAPU.RAM),(void*)NORMAL_PTR(IAPU.RAM),0x10000);
	memcpy((void*)UNCACHE_PTR(&SoundData),&SoundData,sizeof(SSoundData));
	//memcpy((void*)UNCACHE_PTR(&save_APUPACK_value),&APUPack,sizeof(struct SAPUPACK));
	//memcpy((void*)UNCACHE_PTR(save_IAPU_RAM),(void*)NORMAL_PTR(IAPU.RAM),0x10000);
	return 1;
}
#endif

extern "C" void debug_dump(const char* filename);
////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void me_StartSound (){

	RESET_APU_COUNTER();

	//debug_dump("");
	memcpy((void*)UNCACHE_PTR(&APUPack),&APUPack,sizeof(struct SAPUPACK));
	memcpy((void*)UNCACHE_PTR(IAPU.RAM),(void*)NORMAL_PTR(IAPU.RAM),0x10000);
	memcpy((void*)UNCACHE_PTR(&SoundData),&SoundData,sizeof(SSoundData));

	me_sound_t *p=(me_sound_t *)((int)(&me_sound_data)|0x40000000);

	//サウンドバグ暫定3
	sceKernelDcacheWritebackInvalidateAll();
	CallME(me_data, (int)(&me_Dummy),0, -1, 0, 0, 0); // all we want is the ME to inv its dcache

	p->buffer[0]=(uint8 *)( ((int)SoundBuffer[0])|0x40000000 );
	p->buffer[1]=(uint8 *)( ((int)SoundBuffer[1])|0x40000000 );
	p->buffer[2]=(uint8 *)( ((int)SoundBuffer[2])|0x40000000 );
	p->buffer[3]=(uint8 *)( ((int)SoundBuffer[3])|0x40000000 );
	p->buffer_idx=2;
	p->mixsample_flag=0;
	p->sample_count=((stSoundStatus.buffer_size))>>1;
	p->freqratio=snd_freqratio;
	p->os9x_apuenabled_ptr=(int*)( ((int)&os9x_apuenabled)|0x40000000);
	p->os9x_paused_ptr=(int*)( ((int)&os9x_paused)|0x40000000);
	p->exit=0;

	//debug_count++;
	BeginME(me_data, (int)(&me_MixSound), (int)p,-1,0,0, 0);
}
#endif
