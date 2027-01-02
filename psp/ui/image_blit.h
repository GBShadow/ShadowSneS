#ifndef IMAGE_BLIT_H_
#define IMAGE_BLIT_H_

#include "psp/imageio.h"

#ifdef __cplusplus
extern "C" {
#endif

void image_put(int x0, int y0, IMAGE *img, int fade, int add, int transp_col, int sz);
void image_put_light(int x0, int y0, IMAGE *img, int fade, int add, int transp_col, int smoothing);
void image_put_mul(int x0, int y0, IMAGE *img, int mul, int add);
void ErrorMsg(const char *msg);

#ifdef __cplusplus
}
#endif

#endif /* IMAGE_BLIT_H_ */