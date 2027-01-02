#ifndef PSP_STATE_H_
#define PSP_STATE_H_

#ifdef __cplusplus
extern "C" {
#endif

int  os9x_getstate(char *ext, char *str_time);
int  os9x_savesram(void);
int  os9x_save(const char *ext);
int  os9x_S9Xsave(const char *ext);
int  os9x_load(const char *ext);
int  os9x_loadfname(const char *fname);

#ifdef __cplusplus
}
#endif

#endif /* PSP_STATE_H_ */
