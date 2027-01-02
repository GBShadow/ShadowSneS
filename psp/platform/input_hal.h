#ifndef INPUT_HAL_H_
#define INPUT_HAL_H_

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned long new_pad;
extern unsigned long old_pad;

int get_pad(void);
int get_pad2(int *lx, int *ly);
void pgwaitPress(void);

#ifdef __cplusplus
}
#endif

#endif /* INPUT_HAL_H_ */