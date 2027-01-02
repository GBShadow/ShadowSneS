#ifndef APP_OSK_SCROLL_H_
#define APP_OSK_SCROLL_H_

#ifdef __cplusplus
extern "C" {
#endif

void os9x_osk_decode_to_sjis(const unsigned short *outtext, char *name, int limit);
int scroll_message(char **msg_lines, int lines, int start_pos, int intro_message, const char *title);
void welcome_message(void);
int os9x_getfile(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_OSK_SCROLL_H_ */
