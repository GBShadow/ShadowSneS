#ifndef PSP_SYS_H_
#define PSP_SYS_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

unsigned long get_background_num(void);
void load_background(void);
void load_icons(void);
void show_background(int mul, int add);
void getsysparam(void);

int  os9x_savesnap(void);
int  os9x_loadsnap(char *fname, unsigned short *snes_image, int *height);
int  os9x_remove(const char *ext);

char *os9x_shortfilename(char *filename);
char *os9x_filename_ext(char *filename);

int  os9x_findhacks(int game_crc32);
void check_battery(void);

#ifdef __cplusplus
}
#endif

#endif /* PSP_SYS_H_ */
