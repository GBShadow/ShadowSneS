#ifndef PSP_NETPLAY_SYNC_H_
#define PSP_NETPLAY_SYNC_H_

#ifdef __cplusplus
extern "C" {
#endif

int load_buffer_settings(char *buffer);

#ifdef USE_ADHOC
int save_buffer_settings(char *buffer);
void net_send_state(void);
void net_flush_net(int to_send);
int  net_waitpause_state(int show_menu);
void net_send_settings(void);
void net_receive_settings(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* PSP_NETPLAY_SYNC_H_ */
