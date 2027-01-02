#ifndef APP_GLOBALS_H_
#define APP_GLOBALS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <psptypes.h>
#include <pspkernel.h>
#include <pspctrl.h>
#include <time.h>

#include "snes9x.h"
#include "port.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "cheats.h"
#ifdef __cplusplus
}
#endif

#include "psp_net.h"
#include "psp/pg.h"
#include "psp/imageio.h"

#define PASSWORD_XORED "watashihaos9xpspdesu."
#define AUTO_FSKIP 10
#define SKEEZIX_FSKIP 11
#define MIN_AUTOFRAME_LAG 200

/* globals */
extern struct SCheatData Cheat;
extern int os9x_apu_ratio,os9x_fpslimit;
extern int os9x_usballowed;
extern char str_tmp[256];
extern char LaunchDir[256];
extern char SaveDir[256];
extern char romPath[256];
extern char lastRom[256];
extern char os9x_viewfile_path[256];
extern char os9x_nickname[256];
extern int os9x_timezone,os9x_daylsavings;
extern int os9x_language;
extern int os9x_menumusic,os9x_menufx,os9x_menupadbeep;
extern int os9x_autostart,os9x_osk;
extern int os9x_btn_positive_code;
extern int os9x_btn_negative_code;
extern const char *os9x_btn_positive_str;
extern const char *os9x_btn_negative_str;
extern IMAGE* bg_img;
extern int bg_img_mul;
extern int bg_img_num;
#ifdef __cplusplus
extern "C" {
#endif
extern IMAGE *icons[8];
extern int icons_col[8];
#ifdef __cplusplus
}
#endif
extern u16 os9x_savestate_mini[128*120];
extern int os9x_notfirstlaunch;
extern unsigned int __attribute__((aligned(64))) list[262144*4];
extern int debug_count;
extern char debug_str_value[128];
extern char * debug_str;
extern char me_debug_str_value[128];
extern char * me_debug_str;
extern int os9x_netplay,os9x_conId;
extern uint8  __attribute__((aligned(64))) pkt_recv[NET_PKT_LEN],pkt_send[NET_PKT_LEN];
extern int os9x_updatepadcpt,os9x_updatepadFrame;
extern int os9x_padfirstcall;
extern int os9x_adhoc_active;
extern int os9x_padindex,os9x_netpadindex;
extern char os9x_IPaddr[32];
extern int os9x_vsync;
extern int os9x_screenLeft,os9x_screenTop,os9x_screenHeight,os9x_screenWidth;
extern int os9x_renderingpass,os9x_snesheight,os9x_forcepal_ntsc;
extern int os9x_externstate_mode,os9x_autosavesram;
extern int os9x_lowbat,os9x_autosavetimer;
extern int os9x_TurboMode;
extern int os9x_BG0,os9x_BG1,os9x_BG2,os9x_BG3,os9x_OBJ,os9x_easy,os9x_hack,os9x_applyhacks;
extern int os9x_SA1_exec;
extern int os9x_inputs[32],os9x_inputs_analog;
extern int os9x_snespad,os9x_oldsnespad,os9x_specialaction,os9x_specialaction_old;
extern int os9x_netsnespad[NET_DELAY][5];
extern int os9x_netcrc32[NET_DELAY][5];
extern int os9x_netsynclost;
extern int os9x_oldframe;
extern int os9x_getnewfile;
extern int os9x_showfps,os9x_showpass;
extern int os9x_padvalue,os9x_padvalue_ax,os9x_padvalue_ay;
extern int os9x_cpuclock;
extern uint32 os9x_ColorsChanged;
extern uint32 os9x_gammavalue;
extern int os9x_fastsprite;
extern int32 os9x_ShowSub;
extern int os9x_render;
extern int os9x_smoothing;
extern int os9x_fskipvalue;
extern uint32 os9x_autofskip_SkipFrames;
extern uint32 os9x_autofskip_MaxSkipFrames;
extern int os9x_CyclesPercentage;
extern int os9x_apuenabled;
extern int* os9x_apuenabled_ptr;
extern int os9x_DisableHDMA;
#ifdef DEBUGGER
extern int os9x_DisableIRQ;
#endif
extern int os9x_speedlimit;
extern int os9x_sndfreq;
extern char rom_filename[256];
extern char shortrom_filename[64];
extern volatile int me_resume_flag_value;
extern volatile int *me_resume_flag_p;
#define me_resumeing (*me_resume_flag_p)
extern int in_emu;
extern SceKernelTimeval	s_tvStart;
extern int s_iFrame,s_iFrameAuto,s_iFrameReal;
extern int s_TotalFrame;
extern int os9x_paused;
extern int *os9x_paused_ptr;
extern volatile int g_bLoop;
extern volatile int g_sndthread,g_updatethread,g_mainthread;
extern volatile int g_bSleep;
extern int samples_error;
extern int current_SoundBuffer;
extern volatile uint16 __attribute__((aligned(64))) SoundBuffer[4][MAX_BUFFER_SIZE];
extern u32 snd_freqratio, snd_freqerr;
#ifdef ME_SOUND
extern volatile struct me_struct *me_data;
#endif
extern SceKernelTimeval next1;
extern SceKernelTimeval next1_autofs;
extern SceKernelTimeval os9x_autosavetimer_tv;
extern char os9x_devicename[256];
extern u16 *clut256;
extern int swap_buf;
extern int bypass_rom_settings;
extern int menu_modified;
extern uint32 g_nCount;
extern clock_t g_ulStart;

/* functions */
void resync_var(void);
void ErrorExit(const char *msg);
int scroll_message_input(char *name,int limit);
void update_pad(void);
void set_cpu_clock(void);
extern unsigned char message[2048];

#ifdef __cplusplus
}
#endif

#endif /* APP_GLOBALS_H_ */
