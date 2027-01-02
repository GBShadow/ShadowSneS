#ifndef PSP_BEEP_AUDIO_H_
#define PSP_BEEP_AUDIO_H_

#ifdef __cplusplus
extern "C" {
#endif

void os9x_beep_init(void);
void os9x_beep_deinit(void);
void os9x_beep1(void);
void os9x_beep2(void);

#ifdef __cplusplus
}
#endif

#endif /* PSP_BEEP_AUDIO_H_ */
