#ifndef APP_ROM_LIFECYCLE_H_
#define APP_ROM_LIFECYCLE_H_

#ifdef __cplusplus
extern "C" {
#endif

int init_snes_rom(void);
void close_snes_rom(void);
void open_snes_rom(void);
void MyCounter_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_ROM_LIFECYCLE_H_ */
