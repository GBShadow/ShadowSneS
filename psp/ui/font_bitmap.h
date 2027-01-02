#ifndef FONT_BITMAP_H_
#define FONT_BITMAP_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int pg_shadow;
extern int pg_init_with_bg;

void pgPrint(unsigned long x, unsigned long y, unsigned long color, const char *str);
void pgPrintCenter(unsigned long y, unsigned long color, const char *str);
void pgPrintSel(unsigned long x, unsigned long y, unsigned long color, char *str);
void pgPrintBG(unsigned long x, unsigned long y, unsigned long color, const char *str);
void pgPrintBGRev(unsigned long x, unsigned long y, unsigned long color, const char *str);
void pgPrintAllBG(unsigned long x, unsigned long y, unsigned long color, const char *str);
void pgPrint4(unsigned long x, unsigned long y, unsigned long color, unsigned long color2, const char *str);
void pgPrintDec(int x, int y, short col, unsigned int dec);

void mh_print(int x, int y, const char *str, int col);
void mh_printLimit(int x, int y, int Mx, int My, const char *str, int col);
void mh_print_light(int x, int y, const char *str, int col, int smoothing);
void mh_printSel(int x, int y, const char *str, int col);
void mh_printSel_light(int x, int y, const char *str, int col, int smoothing);
void mh_printCenter(unsigned long y, const char *str, unsigned long color);
int mh_length(const char *str);
int mh_trimlength(const char *str);
int mh_print_buffVert(int x, int y, int Mx, int My, const char *str, int col, unsigned short *vbuff, int pitch);

long pg_sjis_to_zenkaku_index(unsigned char u, unsigned char d, long max_glyphs);

#ifdef __cplusplus
}
#endif

#endif /* FONT_BITMAP_H_ */