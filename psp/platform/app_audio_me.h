#ifndef APP_AUDIO_ME_H_
#define APP_AUDIO_ME_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "port.h"

/* S9xOpenSoundDevice is declared in soundux.h. */
void S9xCloseSoundDevice(void);
void InitSoundThread(void);
void StopSoundThread(void);
void S9xSuspendSoundProcess(void);
void S9xResumeSoundProcess(void);
void debug_dump(const char *filename);

#ifdef ME_SOUND
#include "me.h"
typedef struct {
	unsigned char *buffer[4];
	int buffer_idx;
	int sample_count;
	int freqratio;
	int freqerr;
	int *os9x_apuenabled_ptr;
	int *os9x_paused_ptr;
	int exit;
	int mixsample_flag;
} me_sound_t;

extern volatile me_sound_t __attribute__((aligned(64))) me_sound_data;
int me_MixSound(void *p);
int me_Dummy(int v);
void me_StartSound(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* APP_AUDIO_ME_H_ */
