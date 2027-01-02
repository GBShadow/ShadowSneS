#include "psp_netplay_sync.h"
#include "psp_settings_io.h"

#include <stdio.h>
#include <string.h>

#include "psp.h"
#include "snes9x.h"
#include "port.h"
#include "memmap.h"
#include "cpuexec.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef USE_ADHOC
#include "adhoc/pspadhoc.h"
#endif
#include "psp_usb.h"

extern int os9x_apuenabled;
extern int os9x_sndfreq;
extern int os9x_fskipvalue;
extern int os9x_speedlimit;
extern int os9x_vsync;
extern int os9x_cpuclock;
extern int os9x_render;
extern int os9x_hack;
extern int os9x_forcepal_ntsc;
extern int os9x_autosavetimer;
extern int os9x_autosavesram;
extern int os9x_apu_ratio;
extern int os9x_fpslimit;
extern const char **s9xTYL_msg;
extern char LaunchDir[];

#ifdef USE_ADHOC
extern int os9x_netplay;
extern int os9x_adhoc_active;
extern int os9x_updatepadFrame;
extern int os9x_oldframe;
extern int os9x_snespad;
extern unsigned short os9x_netsnespad[8];
extern uint32 os9x_netcrc32[10];
extern int os9x_netsynclost;
extern int os9x_oldsnespad;
extern int os9x_updatepadcpt;
extern int os9x_padfirstcall;
extern int os9x_lowbat;
extern int menu_modified;
extern int in_emu;
extern int os9x_getnewfile;
extern unsigned char pkt_send[];
extern unsigned char pkt_recv[];
extern int os9x_specialaction;
extern void root_menu(void);
extern void msgBoxLines(const char *text, int wait);

extern void before_pause(void);
extern void after_pause(void);
extern void root_menu(void);
extern int save_rom_settings(int game_crc32, const char *name);
extern int save_settings(void);
extern int os9x_save(const char *ext);
extern int os9x_load(const char *ext);
extern "C" const char *S9xGetSaveFilename(const char *ext);
#endif

/* crc = 0 for default */
#ifdef USE_ADHOC
extern "C" int save_buffer_settings(char *buffer) {
	int buffer_ofs = 0;
	int l;

	l = (VERSION_MAJOR << 16) | VERSION_MINOR;
	memcpy(&(buffer[buffer_ofs]), &l, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_apuenabled, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_sndfreq, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_softrendering, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_fskipvalue, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_speedlimit, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_vsync, 4);
	buffer_ofs += 4;
	/* memcpy(&(buffer[buffer_ofs]),&os9x_showfps,4);buffer_ofs+=4; */
	memcpy(&(buffer[buffer_ofs]), &os9x_cpuclock, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_render, 4);
	buffer_ofs += 4;
	/* memcpy(&(buffer[buffer_ofs]),&os9x_smoothing,4); buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_OBJ,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_BG0,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_BG1,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_BG2,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_BG3,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_easy,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_fastsprite,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_gammavalue,4);buffer_ofs+=4; */
	memcpy(&(buffer[buffer_ofs]), &os9x_hack, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_forcepal_ntsc, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_autosavetimer, 4);
	buffer_ofs += 4;
	/* memcpy(&(buffer[buffer_ofs]),&os9x_inputs[0],32*4);buffer_ofs+=32*4; */
	/* strncpy(tmp_str,name,63); */
	/* tmp_str[63]=0; */
	/* memcpy(&(buffer[buffer_ofs]),tmp_str,64);buffer_ofs+=64; */
	memcpy(&(buffer[buffer_ofs]), &os9x_autosavesram, 4);
	buffer_ofs += 4;
	/* memcpy(&(buffer[buffer_ofs]),&os9x_screenTop,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_screenLeft,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_screenWidth,4);buffer_ofs+=4; */
	/* memcpy(&(buffer[buffer_ofs]),&os9x_screenHeight,4);buffer_ofs+=4; */
	memcpy(&(buffer[buffer_ofs]), &os9x_apu_ratio, 4);
	buffer_ofs += 4;
	memcpy(&(buffer[buffer_ofs]), &os9x_fpslimit, 4);
	buffer_ofs += 4;

	return 0;
}
#endif

extern "C" int load_buffer_settings(char *buffer) {
	int buffer_ofs = 0;
	int l;

	memcpy(&l, buffer, 4);
	buffer_ofs += 4;
	if (l != ((VERSION_MAJOR << 16) | VERSION_MINOR)) {
		msgBoxLines(s9xTYL_msg[SETTINGS_DIFF], 20);
		return -2;
	}

#define READ_SETTING(a)                      \
	do {                                     \
		memcpy(&a, &(buffer[buffer_ofs]), 4);\
		buffer_ofs += 4;                     \
	} while (0)

	READ_SETTING(os9x_apuenabled);
	READ_SETTING(os9x_sndfreq);
	READ_SETTING(os9x_softrendering);
	READ_SETTING(os9x_fskipvalue);
	READ_SETTING(os9x_speedlimit);
	READ_SETTING(os9x_vsync);
	/* READ_SETTING(os9x_showfps) */
	READ_SETTING(os9x_cpuclock);
	READ_SETTING(os9x_render);
	/* READ_SETTING(os9x_smoothing) */
	/* READ_SETTING(os9x_OBJ) */
	/* READ_SETTING(os9x_BG0) */
	/* READ_SETTING(os9x_BG1) */
	/* READ_SETTING(os9x_BG2) */
	/* READ_SETTING(os9x_BG3) */
	/* READ_SETTING(os9x_easy) */
	/* READ_SETTING(os9x_fastsprite) */
	/* READ_SETTING(os9x_gammavalue) */
	READ_SETTING(os9x_hack);
	READ_SETTING(os9x_forcepal_ntsc);
	READ_SETTING(os9x_autosavetimer);
	/* READ_SETTING_SIZE(&os9x_inputs[0],32*4) */
	/* READ_SETTING_SIZE(rom_name,64) */
	READ_SETTING(os9x_autosavesram);
	/* READ_SETTING(os9x_screenTop) */
	/* READ_SETTING(os9x_screenLeft) */
	/* READ_SETTING(os9x_screenWidth) */
	/* READ_SETTING(os9x_screenHeight) */
	READ_SETTING(os9x_apu_ratio);
	READ_SETTING(os9x_fpslimit);

	check_settings();
	return 0;

#undef READ_SETTING
}

#ifdef USE_ADHOC
extern "C" void net_send_state(void) {
	char *filename;
	uint8 c;
	unsigned int length;

	os9x_save(".znt");
	filename = (char *)S9xGetSaveFilename(".znt");
	if (psp_net_send_file(filename)) {
		msgBoxLines(s9xTYL_msg[ADHOC_NETWORKERR_1], 60);
		os9x_netplay = 0;
		adhocTerm();
		os9x_adhoc_active = 0;
	}
	os9x_updatepadFrame = 0;
	os9x_oldframe = 0;
	os9x_snespad = 0;
	memset(os9x_netsnespad, 0, sizeof(os9x_netsnespad));
	memset(os9x_netcrc32, 0, sizeof(os9x_netcrc32));
	os9x_netsynclost = 0;
	os9x_oldsnespad = 0;
	os9x_updatepadcpt = 0;
	os9x_padfirstcall = 1;
	if (!os9x_load(".znt")) {
		msgBoxLines(s9xTYL_msg[ADHOC_CANNOTFIND], 60);
	}
	remove(filename);
	length = 1;
	adhocRecvSendAck(&c, &length);
}

extern "C" void net_flush_net(int to_send) {
	unsigned int length;
	pkt_send[0] = to_send;
	adhocSend(pkt_send, NET_PKT_LEN);
	msgBoxLines(s9xTYL_msg[ADHOC_FLUSHING], 10);
	do {
		length = NET_PKT_LEN;
	} while (adhocRecvBlocked(pkt_recv, &length, RECV_MAX_RETRY) > 0);
}

extern "C" int net_waitpause_state(int show_menu) {
	int ret;
	char *filename;
	uint8 c;

	before_pause();
	if (show_menu) {
		if (!os9x_lowbat) {
			if (CPUPack.CPU.SRAMModified) {
				Memory.SaveSRAM((char *)S9xGetSaveFilename(".SRM"));
				CPUPack.CPU.SRAMModified = 0;
			}
		}
		root_menu();
#ifndef FW3X
		endUSBdrivers();
#endif
		os9x_specialaction = 0;
		if (!os9x_lowbat) {
			if (menu_modified) {
				save_rom_settings(Memory.ROMCRC32, Memory.ROMName);
				save_settings();
			}
		}
		if ((in_emu == 1) && os9x_netplay && os9x_getnewfile) {
			msgBoxLines(s9xTYL_msg[ADHOC_CLOSING], 60);
			os9x_netplay = 0;
			adhocTerm();
			os9x_adhoc_active = 0;
		}
	}

	if (os9x_netplay) {
		msgBoxLines(s9xTYL_msg[ADHOC_WAITING_OTHER], 10);
		filename = (char *)S9xGetSaveFilename(".znt");
		if ((ret = psp_net_recv_file(filename)) < 0) {
			msgBoxLines(s9xTYL_msg[ADHOC_NETWORKERR_1], 60);
			os9x_netplay = 0;
			adhocTerm();
			os9x_adhoc_active = 0;
			after_pause();
			return ret;
		}

		os9x_updatepadFrame = 0;
		os9x_oldframe = 0;
		os9x_snespad = 0;
		memset(os9x_netsnespad, 0, sizeof(os9x_netsnespad));
		memset(os9x_netcrc32, 0, sizeof(os9x_netcrc32));
		os9x_netsynclost = 0;
		os9x_oldsnespad = 0;
		os9x_updatepadcpt = 0;
		os9x_padfirstcall = 1;

		if (!os9x_load(".znt")) {
			msgBoxLines(s9xTYL_msg[ADHOC_CANNOTFIND], 60);
		}
		remove(filename);

		c = 0;
		adhocSendRecvAck(&c, 1);
	}
	after_pause();
	return 0;
}

extern "C" void net_send_settings(void) {
	unsigned int length;
	FILE *f;
	char filename[256];
	uint8 c;
	char buffer[256];

	sprintf(filename, "%s/tmp.ini", LaunchDir);
	memset(buffer, 0, 256);
	save_buffer_settings(buffer);
	f = fopen(filename, "wb");
	if (f) {
		fwrite(buffer, 1, 256, f);
		fclose(f);
	}

	if (psp_net_send_file(filename)) {
		msgBoxLines(s9xTYL_msg[ADHOC_NETWORKERR_1], 60);
		os9x_netplay = 0;
		adhocTerm();
		os9x_adhoc_active = 0;
	} else {
		os9x_updatepadFrame = 0;
		os9x_oldframe = 0;
		os9x_snespad = 0;
		memset(os9x_netsnespad, 0, sizeof(os9x_netsnespad));
		memset(os9x_netcrc32, 0, sizeof(os9x_netcrc32));
		os9x_netsynclost = 0;
		os9x_oldsnespad = 0;
		os9x_updatepadcpt = 0;
		os9x_padfirstcall = 1;
		length = 1;
		adhocRecvSendAck(&c, &length);
	}
	remove(filename);
}

extern "C" void net_receive_settings(void) {
	unsigned int file_size, length;
	unsigned int crc32, rlen;
	int ret;
	char filename[256];
	uint8 c;
	char buffer[256];
	FILE *f;

	(void)file_size;
	(void)crc32;
	(void)rlen;

	sprintf(filename, "%s/tmp.ini", LaunchDir);
	msgBoxLines(s9xTYL_msg[ADHOC_WAITING_OTHER], 10);

	if ((ret = psp_net_recv_file(filename)) < 0) {
		msgBoxLines(s9xTYL_msg[ADHOC_NETWORKERR_1], 60);
		os9x_netplay = 0;
		adhocTerm();
		os9x_adhoc_active = 0;
	} else {
		os9x_updatepadFrame = 0;
		os9x_oldframe = 0;
		os9x_snespad = 0;
		memset(os9x_netsnespad, 0, sizeof(os9x_netsnespad));
		memset(os9x_netcrc32, 0, sizeof(os9x_netcrc32));
		os9x_netsynclost = 0;
		os9x_oldsnespad = 0;
		os9x_updatepadcpt = 0;
		os9x_padfirstcall = 1;

		memset(buffer, 0, 256);
		f = fopen(filename, "rb");
		if (f) {
			fread(buffer, 1, 256, f);
			fclose(f);
		}
		load_buffer_settings(buffer);
		c = 0;
		adhocSendRecvAck(&c, 1);
	}
	remove(filename);
}
#else /* !USE_ADHOC */
extern "C" void net_send_state(void) {}
extern "C" void net_flush_net(int to_send) { (void)to_send; }
extern "C" int net_waitpause_state(int show_menu) { (void)show_menu; return 0; }
extern "C" void net_send_settings(void) {}
extern "C" void net_receive_settings(void) {}
#endif /* USE_ADHOC */

#ifdef __cplusplus
}
#endif
