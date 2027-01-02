#include "platform/app_module_common.h"


float vfpumulsin(float mul,float angle,float range);

int inputBoxOK(const char *msg);
void msgBox(const char *msg,int delay_vblank=10);
int msgBoxLines(const char *msg,int delay_vblank=10);
int save_rom_settings(int game_crc32,const char *name);

extern long pg_drawframe;

extern int menu_modified;

int bypass_rom_settings;

char os9x_devicename[256];

u16 *clut256;


int swap_buf;


SceKernelTimeval next1 = { 0, 0 };
SceKernelTimeval next1_autofs = { 0, 0 };

SceKernelTimeval os9x_autosavetimer_tv = {0,0};

int os9x_load(const char *ext);
int os9x_remove(const char *ext);
int os9x_loadfname(const char *fname);
int os9x_save(const char *ext);
int os9x_S9Xsave(const char *ext);


extern struct SCheatData Cheat;


extern "C" const char *S9xGetSaveFilename( const char *e );

int os9x_apu_ratio,os9x_fpslimit;
int os9x_usballowed;

char str_tmp[256];
char LaunchDir[256];
char SaveDir[256];
char romPath[256];
char lastRom[256];
char os9x_viewfile_path[256];

char os9x_nickname[256];
int os9x_timezone,os9x_daylsavings;
int os9x_language=PSP_SYSTEMPARAM_LANGUAGE_ENGLISH; //need to be initialized for early error messages! (before calling getsysparam)
int os9x_menumusic,os9x_menufx,os9x_menupadbeep;
int os9x_autostart,os9x_osk;
int os9x_btn_positive_code;
int os9x_btn_negative_code;
const char *os9x_btn_positive_str;
const char *os9x_btn_negative_str;

IMAGE* bg_img;
int bg_img_mul;
int bg_img_num;

extern "C" {
IMAGE *icons[8];
int icons_col[8];
}
u16 os9x_savestate_mini[128*120];

int os9x_notfirstlaunch;

unsigned int __attribute__((aligned(64))) list[262144*4];

int debug_count=0;
int debug_counts[100];
char debug_str_value[128]="";
char * debug_str=debug_str_value;
char me_debug_str_value[128]="";
char * me_debug_str=(char*)UNCACHE_PTR(&me_debug_str_value);
#include "gammatab.h"

#define AUTO_FSKIP 10
#define SKEEZIX_FSKIP 11
#define MIN_AUTOFRAME_LAG 200  //0,2 ms

int os9x_netplay,os9x_conId; //conId : 2 is client, 1 is server


uint8  __attribute__((aligned(64))) pkt_recv[NET_PKT_LEN],pkt_send[NET_PKT_LEN];

int os9x_updatepadcpt,os9x_updatepadFrame;
int os9x_padfirstcall;
int os9x_adhoc_active;
int os9x_padindex,os9x_netpadindex;
char os9x_IPaddr[32];
int os9x_vsync;
int os9x_screenLeft,os9x_screenTop,os9x_screenHeight,os9x_screenWidth;
int os9x_renderingpass,os9x_snesheight,os9x_forcepal_ntsc;
int os9x_externstate_mode,os9x_autosavesram;
int os9x_lowbat,os9x_autosavetimer;
int os9x_TurboMode;

int os9x_BG0,os9x_BG1,os9x_BG2,os9x_BG3,os9x_OBJ,os9x_easy,os9x_hack,os9x_applyhacks;
int os9x_SA1_exec;

int os9x_inputs[32],os9x_inputs_analog;
int os9x_audio_volume = 100;
int os9x_autofire_preset = 0;
int os9x_snespad,os9x_oldsnespad,os9x_specialaction,os9x_specialaction_old;
int os9x_netsnespad[NET_DELAY][5];
int os9x_netcrc32[NET_DELAY][5];
int os9x_netsynclost;
int os9x_oldframe;

int os9x_getnewfile=0;
int os9x_showfps,os9x_showpass;
int os9x_padvalue,os9x_padvalue_ax,os9x_padvalue_ay;

int os9x_cpuclock;
extern "C" {uint32 os9x_ColorsChanged;}
uint32 os9x_gammavalue;
int os9x_fastsprite;
int32 os9x_ShowSub;
int os9x_render;
int os9x_softrendering,os9x_smoothing;

int os9x_fskipvalue;
uint32 os9x_autofskip_SkipFrames;
uint32 os9x_autofskip_MaxSkipFrames;
int os9x_CyclesPercentage;
int os9x_apuenabled;
int* os9x_apuenabled_ptr;
int os9x_DisableHDMA;
#ifdef DEBUGGER
int os9x_DisableIRQ;
#endif
int os9x_speedlimit;

int os9x_sndfreq;

char rom_filename[256];
char shortrom_filename[64];

volatile int me_resume_flag_value=0;
volatile int *me_resume_flag_p=&me_resume_flag_value;
#define me_resumeing (*me_resume_flag_p)

//int testval;

int in_emu;

/*******************************/

SceKernelTimeval	s_tvStart;
int s_iFrame,s_iFrameAuto,s_iFrameReal;
int				s_TotalFrame;


int os9x_paused=0;
int *os9x_paused_ptr;

volatile int			g_bLoop = true;
volatile int				g_sndthread = -1,g_updatethread= -1,g_mainthread=-1;
volatile int g_bSleep;

int samples_error;
int current_SoundBuffer=0;
u32 snd_freqratio,snd_freqerr;
volatile uint16 __attribute__((aligned(64))) SoundBuffer[4][MAX_BUFFER_SIZE];



void ErrorExit(const char *msg)
{
	FILE* f;
	char tmp_str[256];
	snprintf(tmp_str,sizeof(tmp_str),"%s/erorr.txt",LaunchDir);
	f = fopen(tmp_str,"wb");
	if (f) {
		if (msg) fwrite(msg,1,strlen(msg),f);
		fclose(f);
	}
    sceKernelExitGame();
}

#ifdef ME_SOUND
volatile struct me_struct *me_data = NULL;
#endif

extern "C" int psp_ExitCheck(void) {
	return !g_bLoop;
}
