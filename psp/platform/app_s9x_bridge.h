#ifndef APP_S9X_BRIDGE_H_
#define APP_S9X_BRIDGE_H_

#include "port.h"

#ifdef __cplusplus
extern "C" {
#endif

void before_pause(void);
void after_pause(void);
void SetGeCallback(void);
void S9xSetPalette(void);
uint32 S9xReadJoypad(int which1);
void S9xSyncSpeed(void);
const char *S9xGetFilename(const char *e);
const char *S9xGetSaveFilename(const char *e);
bool8 S9xInitUpdate(void);
bool8 S9xDeinitUpdate(int Width, int Height, bool8 sixteen_bit);
void S9xInitDisplay(int argc, char **argv);
void S9xExit(void);
const char *S9xBasename(const char *f);

#ifdef __cplusplus
}
#endif

#endif /* APP_S9X_BRIDGE_H_ */
