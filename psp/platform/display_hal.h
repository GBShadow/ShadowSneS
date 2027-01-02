#ifndef DISPLAY_HAL_H_
#define DISPLAY_HAL_H_

#ifdef __cplusplus
extern "C" {
#endif

void pgWaitV(void);
void pgWaitVn(unsigned long count);
void pgScreenFrame(long mode, long frame);
void pgScreenFlip(void);
void pgScreenFlipV(void);
void pgScreenFlipV2(void);
char *pgGetVramAddr(unsigned long x, unsigned long y);
void pgCopyScreen(void);
void pgSetMenuFbMode(int enabled);

extern long pg_screenmode;
extern long pg_showframe;
extern long pg_drawframe;

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_HAL_H_ */