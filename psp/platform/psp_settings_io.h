#ifndef PSP_SETTINGS_IO_H_
#define PSP_SETTINGS_IO_H_

#ifdef __cplusplus
extern "C" {
#endif

/* Returns 0 on success, negative on error. No handle leaks on error paths. */
void check_settings(void);
int  save_rom_settings(int game_crc32, const char *name);
int  load_rom_settings(int game_crc32);
int  save_settings(void);
int  load_settings(void);

#ifdef __cplusplus
}
#endif

#endif /* PSP_SETTINGS_IO_H_ */
