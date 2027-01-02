#ifndef SHADOWSNES_MENU_OPTIONS_VIDEO_H
#define SHADOWSNES_MENU_OPTIONS_VIDEO_H

#include "menu_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

int menu_showfps(char *mode);
int menu_smoothing(char *mode);
int menu_speedlimit(char *mode);
int menu_vsync(char *mode);
int menu_palntsc(char *mode);
int menu_videomode(char *mode);
int menu_engine(char *mode);
int menu_screencalibrate(char *mode);
int menu_gamma(char *mode);
int menu_fskip(char *mode);
int menu_fpslimit(char *mode);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_OPTIONS_VIDEO_H */