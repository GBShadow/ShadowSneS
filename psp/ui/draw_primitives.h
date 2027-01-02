#ifndef DRAW_PRIMITIVES_H_
#define DRAW_PRIMITIVES_H_

#ifdef __cplusplus
extern "C" {
#endif

void pgDrawFrame(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2, unsigned long color);
void pgFillBox(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2, unsigned long color);
void pgFillBoxHalfer(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2);
void pgFillvram(unsigned long color);
void pgFillAllvram(unsigned long color);

#ifdef __cplusplus
}
#endif

#endif /* DRAW_PRIMITIVES_H_ */