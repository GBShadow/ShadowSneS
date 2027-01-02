#include "psp_sys.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include <pspkernel.h>
#include <psppower.h>
#include <psputility.h>
#include <psputility_sysparam.h>

#include "psp.h"
#include "snes9x.h"
#include "memmap.h"
#include "port.h"
#include "unzip.h"
#include "imageio.h"
#include "core/hacks_db.h"
#include "pg.h"

extern "C" {
extern char LaunchDir[];
extern char SaveDir[];
extern IMAGE *bg_img;
extern int bg_img_num;
extern int bg_img_mul;
extern IMAGE *icons[8];
extern int icons_col[8];
extern int os9x_snesheight;
extern int os9x_lowbat;
extern int os9x_timezone;
extern int os9x_daylsavings;
extern char os9x_nickname[];
extern int os9x_language;
extern unsigned int os9x_btn_positive_code;
extern unsigned int os9x_btn_negative_code;
extern const char *os9x_btn_positive_str;
extern const char *os9x_btn_negative_str;
extern const char **s9xTYL_msg;

extern "C" int read_JPEG_file(const char *filename, u16 *pixels, int width, int height, int pitch, int *out_height);
extern "C" void write_JPEG_file(char *filename, int quality, u16 *image_buffer, int image_width, int image_height, int pitch);
extern void image_put_mul(int x, int y, IMAGE *img, int mul, int add);
extern "C" const char *S9xGetSaveFilename(const char *ext);
}

#include "../assets/icon_cheats.inc"
#include "../assets/icon_game.inc"
#include "../assets/icon_misc.inc"
#include "../assets/icon_pad.inc"
#include "../assets/icon_save.inc"
#include "../assets/icon_sound.inc"
#include "../assets/icon_video.inc"
#include "../assets/icon_about.inc"
#include "../assets/utf8_sjis.inc"

extern "C" unsigned long get_background_num(void) {
	unzFile zip_file;
	char str[256];
	unz_global_info pglobal_info;

	sprintf(str, "%s/DATA/logo.zip", LaunchDir);
	zip_file = unzOpen(str);
	if (!zip_file)
		return 0;
	unzGetGlobalInfo(zip_file, &pglobal_info);
	unzClose(zip_file);
	return pglobal_info.number_entry;
}

extern "C" void load_background(void) {	
	/*FILE *fd;
	sprintf(str_tmp,"%s/DATA/logo.bmp",LaunchDir);
	fd = fopen(str_tmp,"rb");
	if (fd==NULL) {		
		msgBoxLines("can't load bg image\n",60);
		bg_img=NULL;
		return;
	}			
	bg_img = load_bmp(fd);	
	fclose(fd); */

	FILE *jpegFile;	
	unzFile zip_file;
	unz_file_info unzinfo;
	char str[256],*buffer;	
	int l,height;
	sprintf(str,"%s/DATA/logo.zip",LaunchDir);


	zip_file = 0;
	bg_img=NULL;

	zip_file = unzOpen(str);
	if (zip_file) {
		unz_global_info pglobal_info;
		SceKernelTimeval now;
		int num;
		sceKernelLibcGettimeofday( &now, 0 );
		srand((now.tv_usec+now.tv_sec*1000000));

		if (unzGetGlobalInfo(zip_file,&pglobal_info) != UNZ_OK || pglobal_info.number_entry == 0) {
			unzClose(zip_file);
			return;
		}

		if ((bg_img_num<0)||(bg_img_num>=(int)pglobal_info.number_entry)) {
			if (pglobal_info.number_entry == 1) {
				num = 0;
			} else {
				do {
					num=rand()%pglobal_info.number_entry;
				} while (num==bg_img_num);
			}
			bg_img_num=num;
		} else  num=bg_img_num;

		unzGoToFirstFile(zip_file);
		while (num--) {
			if (unzGoToNextFile(zip_file) != UNZ_OK) {
				unzClose(zip_file);
				return;
			}
		}
		if (unzGetCurrentFileInfo(zip_file, &unzinfo, str, sizeof(str), NULL, 0, NULL, 0) != UNZ_OK) {
			unzClose(zip_file);
			return;
		}
		if (unzOpenCurrentFile (zip_file) != UNZ_OK) {
			unzClose(zip_file);
			return;
		}

		snprintf(str, sizeof(str), "%s/DATA/logo.jpg", LaunchDir);
		jpegFile=fopen(str,"wb");
		if (!jpegFile) {
			unzCloseCurrentFile (zip_file);
    	unzClose (zip_file);
    	return;
    }
		buffer=(char*)malloc(4096);
		if (!buffer) {
			fclose(jpegFile);
			unzCloseCurrentFile(zip_file);
			unzClose(zip_file);
			return;
		}
		l = unzinfo.uncompressed_size;
		int read_ok = 1;
		while (l > 0) {
			int chunk = (l > 4096) ? 4096 : l;
			int nread = unzReadCurrentFile(zip_file, (void*)buffer, chunk, NULL);
			if (nread <= 0) {
				read_ok = 0;
				break;
			}
			fwrite(buffer, 1, (size_t)nread, jpegFile);
			l -= nread;
		}
		fclose(jpegFile);
		unzCloseCurrentFile (zip_file);
    unzClose (zip_file);

		free(buffer);
		if (!read_ok) return;

		bg_img = (IMAGE*)malloc(sizeof(IMAGE));
		if (bg_img) {
			bg_img->width = 480;
			bg_img->height = 272;
			bg_img->bit = 15;
			bg_img->pixels = malloc(480*272*2);
			bg_img->n_palette = 0;
			bg_img->palette = NULL;
			if (!bg_img->pixels) {
				free(bg_img);
				bg_img = NULL;
			} else {
				memset(bg_img->pixels, 0, 480*272*2);
				if (!read_JPEG_file(str, (u16*)bg_img->pixels, 480, 272, 480, &height)) {
					free(bg_img->pixels);
					free(bg_img);
					bg_img = NULL;
				}
			}
		}
		remove(str);
		
		if (bg_img) {
			u16 *src=(u16*)(bg_img->pixels);
			u16 col;
			float lum=0;
			for (l=480*272;l;l--) {
				col=*src++;
				lum+=(float)(((col>>10))*((col>>10)) + ((col>>5)&31)*((col>>5)&31) + ((col&31))*((col&31)))/(3.0f*31.0f*31.0f);
			}
			lum=lum/(480*272);
			if (lum<0.1f) bg_img_mul=0xE0E0E0;
			else if (lum<0.5f) bg_img_mul=0xC0C0C0;
			else bg_img_mul=0x7F7F7F;
			//sprintf(str,"lum : %f",lum);
			//msgBoxLines(str,60);
		}
	}
}
	
////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
extern "C" void load_icons(void) {
	int i;
	for (i = 0; i < 8; i++)
		icons[i] = NULL;

	icons[0] = load_bmp_buffer(icon_game);
	icons_col[0] = 0xFF00;
	icons[1] = load_bmp_buffer(icon_save);
	icons_col[1] = 0xFF00;
	icons[2] = load_bmp_buffer(icon_pad);
	icons_col[2] = 0xFF;
	icons[3] = load_bmp_buffer(icon_video);
	icons_col[3] = 0xFF00;
	icons[4] = load_bmp_buffer(icon_sound);
	icons_col[4] = 0xFF00;
	icons[5] = load_bmp_buffer(icon_misc);
	icons_col[5] = 0xFF00;
	icons[6] = load_bmp_buffer(icon_cheats);
	icons_col[6] = 0xFF00;
	icons[7] = load_bmp_buffer(icon_about);
	icons_col[7] = 0xFF00;
}

extern "C" void show_background(int mul, int add) {
	if (bg_img)
		image_put_mul((SCREEN_WIDTH - bg_img->width) / 2, (SCREEN_HEIGHT - bg_img->height) / 2, bg_img, mul, add);
	else
		pgFillvram(add);
}

extern "C" void getsysparam(void) {
	char sVal[256];
	int iVal;

	os9x_timezone = 0;
	os9x_daylsavings = 0;
	os9x_nickname[0] = '\0';

	if (sceUtilityGetSystemParamString(PSP_SYSTEMPARAM_ID_STRING_NICKNAME, sVal, 256) != (int)PSP_SYSTEMPARAM_RETVAL_FAIL) {
		int i = 0, j = 0;
		sVal[sizeof(sVal) - 1] = '\0';
		while (i < (int)sizeof(sVal) && sVal[i] != '\0' && j < 255) {
			unsigned char c0 = (unsigned char)sVal[i];
			if (c0 < 0x80) {
				os9x_nickname[j++] = (char)c0;
				i += 1;
			} else if ((c0 & 0xE0) == 0xC0) {
				if (i + 1 >= (int)sizeof(sVal) || sVal[i + 1] == '\0') break;
				i += 2;
			} else if ((c0 & 0xF0) == 0xE0) {
				if (i + 2 >= (int)sizeof(sVal) || sVal[i + 1] == '\0' || sVal[i + 2] == '\0') break;
				if (j + 2 >= 256) break;
				unsigned int utf8 = ((unsigned int)c0 << 16) |
				                    ((unsigned int)(unsigned char)sVal[i + 1] << 8) |
				                    (unsigned int)(unsigned char)sVal[i + 2];
				i += 3;
				for (int k = 0; k < sjis_xlate_entries; k++) {
					if ((int)utf8 == sjis_xlate[k].utf8) {
						os9x_nickname[j++] = (char)(sjis_xlate[k].sjis >> 8);
						os9x_nickname[j++] = (char)(sjis_xlate[k].sjis & 0xFF);
						break;
					}
				}
			} else if ((c0 & 0xF8) == 0xF0) {
				if (i + 3 >= (int)sizeof(sVal) || sVal[i + 1] == '\0' || sVal[i + 2] == '\0' || sVal[i + 3] == '\0') break;
				i += 4;
			} else {
				i += 1;
			}
		}
		os9x_nickname[j] = '\0';
	}
	if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_TIMEZONE, &iVal) != (int)PSP_SYSTEMPARAM_RETVAL_FAIL)
		os9x_timezone = iVal;
	if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_DAYLIGHTSAVINGS, &iVal) != (int)PSP_SYSTEMPARAM_RETVAL_FAIL)
		os9x_daylsavings = iVal;
	if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &os9x_language) == (int)PSP_SYSTEMPARAM_RETVAL_FAIL)
		os9x_language = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
	iVal = 0;
	sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_UNKNOWN, &iVal);
	if (iVal) {
		os9x_btn_positive_code = PSP_CTRL_CROSS;
		os9x_btn_negative_code = PSP_CTRL_CIRCLE;
		os9x_btn_positive_str = SJIS_CROSS;
		os9x_btn_negative_str = SJIS_CIRCLE;
	} else {
		os9x_btn_positive_code = PSP_CTRL_CIRCLE;
		os9x_btn_negative_code = PSP_CTRL_CROSS;
		os9x_btn_positive_str = SJIS_CIRCLE;
		os9x_btn_negative_str = SJIS_CROSS;
	}
}

extern "C" int os9x_savesnap(void) {
	u16 *snes_image;
	if (os9x_softrendering < 2)
		snes_image = (u16 *)(0x44000000 + 512 * 272 * 2 * 2);
	else
		snes_image = (u16 *)(0x44000000 + 2 * 512 * 272 * 2 + 256 * 240 * 2 + 2 * 256 * 256 * 2);

	write_JPEG_file((char *)S9xGetSaveFilename(".jpg"), 75, snes_image, 256, os9x_snesheight, 256);
	return 0;
}

extern "C" int os9x_loadsnap(char *fname, u16 *snes_image, int *height) {
	if (read_JPEG_file(fname, snes_image, 256, 240, 256, height))
		return 1;
	return 0;
}

extern "C" int os9x_remove(const char *ext) {
	FILE *savefile;
	const char *save_filename;
	extern int os9x_externstate_mode;
	os9x_externstate_mode = 0;
	save_filename = S9xGetSaveFilename(ext);
	savefile = fopen(save_filename, "rb");
	if (savefile) {
		fclose(savefile);
		remove(save_filename);
		return 1;
	}
	return 0;
}

extern "C" char *os9x_shortfilename(char *filename) {
	static char fname[256];
	char stem[256];
	char drive[_MAX_DRIVE + 1];
	char dir[_MAX_DIR + 1];
	char ext[_MAX_EXT + 1];
	_splitpath(filename, drive, dir, stem, ext);
	snprintf(fname, sizeof(fname), "%s.%s", stem, ext);
	return fname;
}

extern "C" char *os9x_filename_ext(char *filename) {
	char fname[256];
	char drive[_MAX_DRIVE + 1];
	char dir[_MAX_DIR + 1];
	static char ext[_MAX_EXT + 1];
	_splitpath(filename, drive, dir, fname, ext);
	return ext;
}

extern "C" int os9x_findhacks(int game_crc32) {
	char str[256];
	FILE *f;
	int rc;

	snprintf(str, sizeof(str), "%s/DATA/snesadvance.dat", LaunchDir);
	f = fopen(str, "rb");
	if (!f)
		return 0;
	rc = hacks_db_apply(f, (unsigned char *)Memory.ROM, (uint32_t)Memory.MAX_ROM_SIZE, (uint32_t)game_crc32);
	fclose(f);
	return (rc > 0) ? 1 : 0;
}

extern "C" void check_battery(void) {
	if (scePowerIsBatteryExist()) {
		int oldvalue = os9x_lowbat;
		os9x_lowbat = scePowerIsLowBattery();
		if ((os9x_lowbat) && (!oldvalue)) {
			msgBoxLines(s9xTYL_msg[BAT_ISLOW], 60 * 3);
			pgFillAllvram(0);
		} else if ((!os9x_lowbat) && (oldvalue)) {
			pgPrintAllBG(0, 33, 0xffff, "                               ");
		}
	}
}
