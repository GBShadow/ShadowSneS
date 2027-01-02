#include "unzip.h"
#include "core/hacks_db.h"
#include "core/savedata_layout.h"

int snd_beep1_handle[6];
int snd_beep1_current;
//int snd_beep2_handle[6];
//int snd_beep2_current;
#include "snd_beep1.c"
#include "snd_beep2.c"


#include "data/icon_cheats.c"
#include "data/icon_game.c"
#include "data/icon_misc.c"
#include "data/icon_pad.c"
#include "data/icon_save.c"
#include "data/icon_sound.c"
#include "data/icon_video.c"
#include "data/icon_about.c"



static void check_settings(){
	if (os9x_apu_ratio<16) os9x_apu_ratio=192; //default value
	if (os9x_apu_ratio>512) os9x_apu_ratio=192; //default value
	os9x_hack=os9x_hack&(PPU_IGNORE_FIXEDCOLCHANGES|PPU_IGNORE_WINDOW|PPU_IGNORE_ADDSUB|PPU_IGNORE_PALWRITE|GFX_FASTMODE7|HIRES_FIX);
	if ((os9x_sndfreq!=11025)&&(os9x_sndfreq!=22050)&&(os9x_sndfreq!=33075)&&(os9x_sndfreq!=44100)) os9x_sndfreq=44100;
	if (os9x_padindex>5) os9x_padindex=0;
	//for an access to menu
#ifndef HOME_HOOK
	int i;
	for (i=0;i<PSP_BUTTONS_TOTAL;i++) if (os9x_inputs[i]==OS9X_MENUACCESS) break;
	if (i==PSP_BUTTONS_TOTAL) os9x_inputs[PSP_TL_TR]=OS9X_MENUACCESS;

	if ((i>=PSP_AUP)&&(i<=PSP_ARIGHT)) {
		if (!os9x_inputs_analog) os9x_inputs[PSP_TL_TR]=OS9X_MENUACCESS;
	}
#endif
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
unsigned long get_background_num(){
	unzFile zip_file;
	char str[256];
	sprintf(str,"%s/DATA/logo.zip",LaunchDir);


	zip_file = unzOpen(str);
	if (!zip_file) return 0;

	unz_global_info pglobal_info;

	unzGetGlobalInfo(zip_file,&pglobal_info);
	unzClose (zip_file);
	return pglobal_info.number_entry;
}

void load_background(){	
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

		unzGetGlobalInfo(zip_file,&pglobal_info);

		if ((bg_img_num<0)||(bg_img_num>=(int)pglobal_info.number_entry)) {
			do {
				num=rand()%pglobal_info.number_entry;
			} while (num==bg_img_num);
			bg_img_num=num;
		} else  num=bg_img_num;

		unzGoToFirstFile(zip_file);
		while (num--) {
			unzGoToNextFile(zip_file);
		}
		if (unzGetCurrentFileInfo(zip_file, &unzinfo, str, sizeof(str), NULL, 0, NULL, 0) != UNZ_OK) {
			return;
		}
		unzOpenCurrentFile (zip_file);

		sprintf(str,"%s/DATA/logo.jpg",LaunchDir);
		jpegFile=fopen(str,"wb");
		if (!jpegFile) {
			unzCloseCurrentFile (zip_file);
    	unzClose (zip_file);
    	return;
    }
		buffer=(char*)malloc(4096);
		l = unzinfo.uncompressed_size;
		for (;;) {
			if (l>4096) {
				unzReadCurrentFile(zip_file,(void*)(buffer), 4096, NULL);
				fwrite(buffer,1,4096,jpegFile);
				l-=4096;
			} else {
				unzReadCurrentFile(zip_file,(void*)(buffer), l, NULL);
				fwrite(buffer,1,l,jpegFile);
				break;
			}
		}
		fclose(jpegFile);
		unzCloseCurrentFile (zip_file);
    unzClose (zip_file);

		free(buffer);

		bg_img=(IMAGE*)malloc(sizeof(IMAGE));
		bg_img->width = 480;
		bg_img->height = 272;
		bg_img->bit = 15;
		bg_img->pixels = malloc(480*272*2);
		bg_img->n_palette = 0;
		bg_img->palette = NULL;
		memset(bg_img->pixels,0,480*272*2);
		if (!read_JPEG_file (str,(u16*)bg_img->pixels,480,272,480,&height)) {
			free(bg_img->pixels);
			free(bg_img);
			bg_img=NULL;			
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
static void load_icons(){	
	int i;
	for (i=0;i<8;i++) icons[i]=NULL;
	
	icons[0] = load_bmp_buffer(icon_game);	
	icons_col[0]=0xFF00;
	icons[1] = load_bmp_buffer(icon_save);	
	icons_col[1]=0xFF00;		
	icons[2] = load_bmp_buffer(icon_pad);	
	icons_col[2]=0xFF;
	icons[3] = load_bmp_buffer(icon_video);	
	icons_col[3]=0xFF00;	
	icons[4] = load_bmp_buffer(icon_sound);	
	icons_col[4]=0xFF00;
	icons[5] = load_bmp_buffer(icon_misc);	
	icons_col[5]=0xFF00;
	icons[6] = load_bmp_buffer(icon_cheats);	
	icons_col[6]=0xFF00;	
	icons[7] = load_bmp_buffer(icon_about);
	icons_col[7]=0xFF00;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void show_background(int mul,int add){	
		if (bg_img) image_put_mul((SCREEN_WIDTH-bg_img->width)/2,(SCREEN_HEIGHT-bg_img->height)/2,bg_img,mul,add);	
		else pgFillvram(add);	
	}


////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
//crc = 0 for default
int save_rom_settings(int game_crc32,const char *name){
	FILE *f;
	char tmp_str[256];
	int l;	
	if (game_crc32)	sprintf(tmp_str,"%s/PROFILES/s9xTYL_%08X.ini",LaunchDir,game_crc32);
	else sprintf(tmp_str,"%s/PROFILES/s9xTYL_default.ini",LaunchDir);
	f = fopen(tmp_str,"wb");			
	if (!f){
		ErrorMsg("cannot save settings");
		return -1;
	}
	l=(VERSION_MAJOR<<16)|VERSION_MINOR;
	fwrite(&l,1,4,f);	
	fwrite(&os9x_apuenabled,1,4,f);
	fwrite(&os9x_sndfreq,1,4,f);
	fwrite(&os9x_softrendering,1,4,f);
	fwrite(&os9x_fskipvalue,1,4,f);
	fwrite(&os9x_speedlimit,1,4,f);
	fwrite(&os9x_vsync,1,4,f);
	fwrite(&os9x_showfps,1,4,f);
	fwrite(&os9x_cpuclock,1,4,f);
	fwrite(&os9x_render,1,4,f);
	fwrite(&os9x_smoothing,1,4,f);	
	fwrite(&os9x_OBJ,1,4,f);
	fwrite(&os9x_BG0,1,4,f);
	fwrite(&os9x_BG1,1,4,f);
	fwrite(&os9x_BG2,1,4,f);
	fwrite(&os9x_BG3,1,4,f);
	fwrite(&os9x_easy,1,4,f);
	fwrite(&os9x_fastsprite,1,4,f);
	fwrite(&os9x_gammavalue,1,4,f);
	fwrite(&os9x_hack,1,4,f);
	fwrite(&os9x_forcepal_ntsc,1,4,f);
	fwrite(&os9x_autosavetimer,1,4,f);
	fwrite(&os9x_inputs[0],1,32*4,f);
	strncpy(tmp_str,name,63);
	tmp_str[63]=0;
	fwrite(tmp_str,1,64,f);
	fwrite(&os9x_autosavesram,1,4,f);
	fwrite(&os9x_screenTop,1,4,f);
	fwrite(&os9x_screenLeft,1,4,f);
	fwrite(&os9x_screenWidth,1,4,f);
	fwrite(&os9x_screenHeight,1,4,f);
	fwrite(&os9x_apu_ratio,1,4,f);
	fwrite(&os9x_padindex,1,4,f);
	fwrite(&os9x_inputs_analog,1,4,f);
	fwrite(&os9x_fpslimit,1,4,f);
	fwrite(&os9x_SA1_exec,1,4,f);
	fwrite(&os9x_autofskip_MaxSkipFrames,1,4,f);

	fclose(f);
	return 0;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
//crc = 0 for default
static int load_rom_settings(int game_crc32){
	FILE *f;
	char tmp_str[256],rom_name[64];	
	int l;
	if (game_crc32)	sprintf(tmp_str,"%s/PROFILES/s9xTYL_%08X.ini",LaunchDir,game_crc32);
	else sprintf(tmp_str,"%s/PROFILES/s9xTYL_default.ini",LaunchDir);
	f = fopen(tmp_str,"rb");
	if (!f){
		//debug_log("cannot load settings");
		return -1;
	}
	fread(&l,1,4,f);
	if (l<((VERSION_MAJOR_COMP<<16)|VERSION_MINOR_COMP)){
		msgBoxLines(s9xTYL_msg[SETTINGS_IGNORED], 20);
		fclose(f);
		return -2;
	}

#ifdef READ_SETTING
#undef READ_SETTING
#endif

#define READ_SETTING(a) \
if (fread(&l,1,4,f)==4) a=l; \
else {fclose(f);check_settings();return -3;}
	//{char st[16];sprintf(st,"%s : %d",#a,a);msgBoxLines(st,60);}

//not bigger than tmp_str size, 256

#ifdef READ_SETTING_SIZE
#undef READ_SETTING_SIZE
#endif

#define READ_SETTING_SIZE(buff,sz) \
if (fread(tmp_str,1,sz,f)==sz) memcpy(buff,tmp_str,sz); \
else {fclose(f);check_settings();return -3;}
	
	READ_SETTING(os9x_apuenabled)
	READ_SETTING(os9x_sndfreq)
	READ_SETTING(os9x_softrendering)
	READ_SETTING(os9x_fskipvalue)
	READ_SETTING(os9x_speedlimit)
	READ_SETTING(os9x_vsync)
	READ_SETTING(os9x_showfps)
	READ_SETTING(os9x_cpuclock)
	READ_SETTING(os9x_render)
	READ_SETTING(os9x_smoothing)	
	READ_SETTING(os9x_OBJ)
	READ_SETTING(os9x_BG0)
	READ_SETTING(os9x_BG1)
	READ_SETTING(os9x_BG2)
	READ_SETTING(os9x_BG3)
	READ_SETTING(os9x_easy)
	READ_SETTING(os9x_fastsprite)
	READ_SETTING(os9x_gammavalue)		
	READ_SETTING(os9x_hack)
	READ_SETTING(os9x_forcepal_ntsc)
	READ_SETTING(os9x_autosavetimer)
	READ_SETTING_SIZE(&os9x_inputs[0],32*4)
	READ_SETTING_SIZE(rom_name,64)
	rom_name[63] = 0;
	READ_SETTING(os9x_autosavesram)
	READ_SETTING(os9x_screenTop)
	READ_SETTING(os9x_screenLeft)
	READ_SETTING(os9x_screenWidth)
	READ_SETTING(os9x_screenHeight)
	READ_SETTING(os9x_apu_ratio)
	READ_SETTING(os9x_padindex)
	READ_SETTING(os9x_inputs_analog)
	READ_SETTING(os9x_fpslimit)
	if (fread(&l,1,4,f)==4) os9x_SA1_exec=l; 
	if (fread(&l,1,4,f)==4) os9x_autofskip_MaxSkipFrames=l;
	fclose(f);
	
	check_settings();
	
	rom_name[63]=0;	
	sprintf(tmp_str, s9xTYL_msg[SETTINGS_FOUND], rom_name);
	msgBoxLines(tmp_str,30);
	
	
		
	return 0;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
//crc = 0 for default
#ifdef USE_ADHOC
static int save_buffer_settings(char *buffer){
	int buffer_ofs=0;
	int l;	
	
	l=(VERSION_MAJOR<<16)|VERSION_MINOR;
	memcpy(&(buffer[buffer_ofs]),&l,4);	buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_apuenabled,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_sndfreq,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_softrendering,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_fskipvalue,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_speedlimit,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_vsync,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_showfps,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_cpuclock,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_render,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_smoothing,4);	buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_OBJ,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_BG0,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_BG1,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_BG2,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_BG3,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_easy,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_fastsprite,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_gammavalue,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_hack,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_forcepal_ntsc,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_autosavetimer,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_inputs[0],32*4);buffer_ofs+=32*4;
	//strncpy(tmp_str,name,63);
	//tmp_str[63]=0;
	//memcpy(&(buffer[buffer_ofs]),tmp_str,64);buffer_ofs+=64;
	memcpy(&(buffer[buffer_ofs]),&os9x_autosavesram,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_screenTop,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_screenLeft,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_screenWidth,4);buffer_ofs+=4;
	//memcpy(&(buffer[buffer_ofs]),&os9x_screenHeight,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_apu_ratio,4);buffer_ofs+=4;
	memcpy(&(buffer[buffer_ofs]),&os9x_fpslimit,4);buffer_ofs+=4;
	
		
	return 0;
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
//crc = 0 for default
int load_buffer_settings(char *buffer){
	//char rom_name[64];
	int buffer_ofs=0;
	int l;
	
	memcpy(&l,buffer,4);
	buffer_ofs+=4;
	if (l!=((VERSION_MAJOR<<16)|VERSION_MINOR)){
		msgBoxLines(s9xTYL_msg[SETTINGS_DIFF], 20);
		return -2;
	}
		
#ifdef READ_SETTING
#undef READ_SETTING
#endif

#define READ_SETTING(a) \
	memcpy(&a,&(buffer[buffer_ofs]),4); \
	buffer_ofs+=4;
	

#ifdef READ_SETTING_SIZE
#undef READ_SETTING_SIZE
#endif

//not bigger than tmp_str size, 256
#define READ_SETTING_SIZE(buff,sz) \
	memcpy(buff,&(buffer[buffer_ofs]),sz); \
	buffer_ofs+=sz;
	
	READ_SETTING(os9x_apuenabled)
	READ_SETTING(os9x_sndfreq)
	READ_SETTING(os9x_softrendering)
	READ_SETTING(os9x_fskipvalue)
	READ_SETTING(os9x_speedlimit)
	READ_SETTING(os9x_vsync)
	//READ_SETTING(os9x_showfps)
	READ_SETTING(os9x_cpuclock)
	READ_SETTING(os9x_render)
	//READ_SETTING(os9x_smoothing)	
	//READ_SETTING(os9x_OBJ)
	//READ_SETTING(os9x_BG0)
	//READ_SETTING(os9x_BG1)
	//READ_SETTING(os9x_BG2)
	//READ_SETTING(os9x_BG3)
	//READ_SETTING(os9x_easy)
	//READ_SETTING(os9x_fastsprite)
	//READ_SETTING(os9x_gammavalue)		
	READ_SETTING(os9x_hack)
	READ_SETTING(os9x_forcepal_ntsc)
	READ_SETTING(os9x_autosavetimer)
	//READ_SETTING_SIZE(&os9x_inputs[0],32*4)
	//READ_SETTING_SIZE(rom_name,64)
	READ_SETTING(os9x_autosavesram)
	//READ_SETTING(os9x_screenTop)
	//READ_SETTING(os9x_screenLeft)
	//READ_SETTING(os9x_screenWidth)
	//READ_SETTING(os9x_screenHeight)
	READ_SETTING(os9x_apu_ratio)
	READ_SETTING(os9x_fpslimit)

	check_settings();

	//rom_name[63]=0;

	//sprintf(tmp_str,"Settings received!\n\n""%s""",rom_name);
	//msgBoxLines(tmp_str,30);


	return 0;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
static int save_settings(void){
	FILE *f;
	char tmp_str[256];
	int l;
	sprintf(tmp_str,"%s/s9xTYL.ini",LaunchDir);
	f = fopen(tmp_str,"wb");
	if (!f){
		ErrorMsg("cannot save settings");
		return -1;
	}
	l=(VERSION_MAJOR<<16)|VERSION_MINOR;
	fwrite(&l,1,4,f);
	fwrite(romPath,1,256,f);
	fwrite(lastRom,1,256,f);
	fwrite(&os9x_menumusic,1,4,f);
	fwrite(&os9x_menufx,1,4,f);
	fwrite(&os9x_usballowed,1,4,f);
	fwrite(&bg_img_num,1,4,f);
	fwrite(&os9x_menupadbeep,1,4,f);
	fwrite(&os9x_autostart,1,4,f);
	fwrite(&os9x_osk,1,4,f);
	fclose(f);
	return 0;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
static int load_settings(void){
	FILE *f;
	char tmp_str[256];
	int l;
	sprintf(tmp_str,"%s/s9xTYL.ini",LaunchDir);
	f = fopen(tmp_str,"rb");
	if (!f){
		//debug_log("cannot load settings");
		return -1;
	}
	fread(&l,1,4,f);
	if (l<((VERSION_MAJOR_COMP<<16)|VERSION_MINOR_COMP)){
		msgBoxLines(s9xTYL_msg[SETTINGS_IGNORED], 20);
		fclose(f);
		return -2;
	}

#ifdef READ_SETTING
#undef READ_SETTING
#endif

#define READ_SETTING(a) \
if (fread(&l,1,4,f)==4) a=l; \
else {fclose(f);return -3;}

//not bigger than tmp_str size, 256

#ifdef READ_SETTING_SIZE
#undef READ_SETTING_SIZE
#endif

#define READ_SETTING_SIZE(buff,sz) \
if (fread(tmp_str,1,sz,f)==sz) memcpy(buff,tmp_str,sz); \
else {fclose(f);return -3;}

	READ_SETTING_SIZE(romPath,256)
	romPath[255] = 0;
	READ_SETTING_SIZE(lastRom,256)
	lastRom[255] = 0;
	READ_SETTING(os9x_menumusic)
	READ_SETTING(os9x_menufx)
	READ_SETTING(os9x_usballowed)
	READ_SETTING(bg_img_num)
	READ_SETTING(os9x_menupadbeep)
	if (fread(&l, 1, 4, f) == 4) os9x_autostart = l;
	if (fread(&l, 1, 4, f) == 4) os9x_osk = l;

	fclose(f);
	return 0;
}




////////////////////////////////////////////////////////////////////////////////////////
//check for needed dirs & create them if needed
////////////////////////////////////////////////////////////////////////////////////////
#include "savedata_res.h"

static void checkdirs() { 
	int i;
	const char *src;
	char *dst;
	char profiles_path[256];

	savedata_layout_join(profiles_path, sizeof(profiles_path), LaunchDir, "/PROFILES");
	i = sceIoDopen(profiles_path);
	if (i < 0) {
		sceIoMkdir(profiles_path, 0777);
	} else {
		sceIoDclose(i);
	}

	if (savedata_layout_resolve_saves(SaveDir, sizeof(SaveDir), LaunchDir) == 1) {
		return;
	}

	msgBoxLines(s9xTYL_msg[ASK_SAVEDIR], 0);
	while (1) {
		i = get_pad();
		if (i) while (get_pad()) pgWaitV();
		if (i & PSP_CTRL_CIRCLE) {
			src = LaunchDir;
			dst = SaveDir;
			while (*src) *dst++ = *src++;
			strcpy(dst, "/SAVES");
			sceIoMkdir(SaveDir, 0777);
			return;
		}
		if (i & PSP_CTRL_CROSS)
			break;
	}



	SceUtilitySavedataParam savedata;
	memset(&savedata, 0, sizeof(SceUtilitySavedataParam));

	savedata.base.size = sizeof(SceUtilitySavedataParam);
	savedata.base.language = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
	savedata.base.buttonSwap = PSP_UTILITY_ACCEPT_CROSS;
	savedata.base.graphicsThread = 0x11;
	savedata.base.accessThread = 0x13;
	savedata.base.fontThread = 0x12;
	savedata.base.soundThread = 0x10;

	savedata.mode = PSP_UTILITY_SAVEDATA_AUTOSAVE;
	savedata.overwrite = 1;

	strcpy(savedata.gameName, "S9XTYL");
	strcpy(savedata.saveName, "SAVES");

	strcpy(savedata.sfoParam.title, "ShadowSneS");
	strcpy(savedata.sfoParam.savedataTitle, "Dados Salvos");
	strcpy(savedata.sfoParam.detail, "Saves SRAM (ShadowSneS)");
	savedata.sfoParam.parentalLevel = 1;

	savedata.pic1FileData.buf = pic1;
	savedata.pic1FileData.bufSize = size_pic1;
	savedata.pic1FileData.size = size_pic1;

	savedata.icon0FileData.buf = icon0;
	savedata.icon0FileData.bufSize = size_icon0;
	savedata.icon0FileData.size = size_icon0;

	savedata.icon1FileData.buf = NULL;
	savedata.icon1FileData.bufSize = 0;
	savedata.icon1FileData.size = 0;

	savedata.snd0FileData.buf = NULL;
	savedata.snd0FileData.bufSize = 0;
	savedata.snd0FileData.size = 0;

	savedata.focus = PSP_UTILITY_SAVEDATA_FOCUS_FIRSTEMPTY;

	sceUtilitySavedataInitStart(&savedata);

	while (1) {

		sceKernelDelayThread(4096);

		switch (sceUtilitySavedataGetStatus()) {

			case PSP_UTILITY_DIALOG_VISIBLE :
				sceUtilitySavedataUpdate(1);
				break;

			case PSP_UTILITY_DIALOG_QUIT :
				sceUtilitySavedataShutdownStart();

				i = sceIoDopen(SaveDir);
				if (i >= 0) {
					sceIoDclose(i);
					return;
				}

				*SaveDir = 'm';
				*(SaveDir + 1) = 's';

				return;
		}
	}
}


////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
#include "utf8_sjis.c"
static void getsysparam(){
	char sVal[256];
	int iVal;

	os9x_timezone=0;
	os9x_daylsavings=0;
	os9x_nickname[0]='\0';

	if (sceUtilityGetSystemParamString(PSP_SYSTEMPARAM_ID_STRING_NICKNAME,sVal,256)!=(int)PSP_SYSTEMPARAM_RETVAL_FAIL){
		//get nick name
		//now convert to sjis
		sVal[sizeof(sVal)-1]='\0';
		int i=0,j=0;
		unsigned int utf8;
		while (i + 2 < (int)sizeof(sVal) && sVal[i] && sVal[i+1] && sVal[i+2] && j + 2 < (int)sizeof(os9x_nickname)) {
			utf8=((unsigned int)(unsigned char)sVal[i]<<16) |
			     ((unsigned int)(unsigned char)sVal[i+1]<<8) |
			     (unsigned int)(unsigned char)sVal[i+2];
			i+=3;

			for (int k=0;k<sjis_xlate_entries;k++) {
				if ((int)utf8==sjis_xlate[k].utf8) {
					os9x_nickname[j++]=sjis_xlate[k].sjis>>8;
					os9x_nickname[j++]=sjis_xlate[k].sjis&0xFF;
					break;
				}
			}
		}
		os9x_nickname[j]=0;
	}
	if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_TIMEZONE,&iVal)!=(int)PSP_SYSTEMPARAM_RETVAL_FAIL){
		//get timezone
		os9x_timezone=iVal;
	}
	if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_DAYLIGHTSAVINGS,&iVal)!=(int)PSP_SYSTEMPARAM_RETVAL_FAIL){
		//get timezone
		os9x_daylsavings=iVal;
	}

	if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE,&os9x_language)==(int)PSP_SYSTEMPARAM_RETVAL_FAIL)
		//get language
			os9x_language=PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
	sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_UNKNOWN, &iVal);
		//get button swap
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

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
int os9x_savesnap() {
	u16 *snes_image;
	if (os9x_softrendering<2)	snes_image=(u16*)(0x44000000+512*272*2*2);
	else snes_image=(u16*)(0x44000000+2*512*272*2+256*240*2+2*256*256*2);

	write_JPEG_file ((char*)S9xGetSaveFilename(".jpg"),75,snes_image,256,os9x_snesheight,256); 
	return 0;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
int os9x_loadsnap(char *fname,u16 *snes_image,int *height) {	
	if (read_JPEG_file (fname,snes_image,256,240,256,height)) return 1;	
	return 0;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
int os9x_remove(const char *ext) {
	FILE *savefile;
	const char *save_filename;
	os9x_externstate_mode=0;

	save_filename=S9xGetSaveFilename (ext);	
	savefile=fopen(save_filename,"rb");
	if (savefile) {
  	fclose(savefile);
		remove(save_filename);
		return 1;
	}
	return 0;
}


////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
static char *os9x_shortfilename(char *filename){
	static char fname [256];
	char drive [_MAX_DRIVE + 1];
	char dir [_MAX_DIR + 1];
	char ext [_MAX_EXT + 1];
	_splitpath (filename, drive, dir, fname, ext);
	strcat(fname,".");
	strcat(fname,ext);
	return fname;
}

static char *os9x_filename_ext(char *filename){
	char fname [256];
	char drive [_MAX_DRIVE + 1];
	char dir [_MAX_DIR + 1];
	static char ext [_MAX_EXT + 1];
	_splitpath (filename, drive, dir, fname, ext);
	return ext;
}



////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
//#include "snesadvance.c"

static int os9x_findhacks(int game_crc32){
	char str[256];
	FILE *f;
	int rc;

	sprintf(str,"%s/DATA/snesadvance.dat",LaunchDir);
	f=fopen(str,"rb");
	if (!f) return 0;
	rc = hacks_db_apply(f, (unsigned char*)Memory.ROM, (uint32_t)Memory.MAX_ROM_SIZE, (uint32_t)game_crc32);
	fclose(f);
	return (rc > 0) ? 1 : 0;
}

void os9x_beep1() {
	if (!os9x_menupadbeep) return;
	if (!sceAudioGetChannelRestLen(snd_beep1_handle[snd_beep1_current])) {
		sceAudioOutput(snd_beep1_handle[snd_beep1_current], MAXVOLUME/12, (char*)(&(snd_beep1[44])));	
		snd_beep1_current++;
		if (snd_beep1_current==6) snd_beep1_current=0;
	}
}

void os9x_beep2() {
	if (!os9x_menupadbeep) return;
	/*if (!sceAudioGetChannelRestLen(snd_beep2_handle[snd_beep2_current])) {
		sceAudioOutput(snd_beep2_handle[snd_beep2_current], MAXVOLUME/12, (char*)(&(snd_beep2[44])));	
		snd_beep2_current++;
		if (snd_beep2_current==3) snd_beep2_current=0;
	}*/
	if (!sceAudioGetChannelRestLen(snd_beep1_handle[snd_beep1_current])) {
		sceAudioOutput(snd_beep1_handle[snd_beep1_current], MAXVOLUME/12, (char*)(&(snd_beep2[44])));	
		snd_beep1_current++;
		if (snd_beep1_current==6) snd_beep1_current=0;
	}
}

#include "core/crc32.h"

static void net_send_state() {
#ifdef USE_ADHOC
	char *filename;
	uint8 c;
	unsigned int length;

	os9x_save(".znt");
	filename=(char*)S9xGetSaveFilename (".znt");
	//send file
	if (psp_net_send_file(filename)) {
		msgBoxLines(s9xTYL_msg[ADHOC_NETWORKERR_1], 60);
		os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
	}
	//reset netplay related
	os9x_updatepadFrame = 0;os9x_oldframe=0;
	os9x_snespad=0;memset(os9x_netsnespad,0,sizeof(os9x_netsnespad));memset(os9x_netcrc32,0,sizeof(os9x_netcrc32));
	os9x_netsynclost=0;
	os9x_oldsnespad=0;
	os9x_updatepadcpt=0;os9x_padfirstcall=1;
	//load received state
	if (!os9x_load(".znt")) {
		msgBoxLines(s9xTYL_msg[ADHOC_CANNOTFIND], 60);
	}
	remove(filename);
	//send a sync packet
	length=1;
	adhocRecvSendAck(&c,&length);
#endif
}

static void net_flush_net(int to_send) {
#ifdef USE_ADHOC
	unsigned int length;
	pkt_send[0]=to_send;
	adhocSend(pkt_send, NET_PKT_LEN);
	msgBoxLines(s9xTYL_msg[ADHOC_FLUSHING], 10);
	do {
		length=NET_PKT_LEN;
	} while (adhocRecvBlocked(pkt_recv, &length,RECV_MAX_RETRY)>0);
#endif
}

#ifdef USE_ADHOC
static int net_waitpause_state(int show_menu){
	before_pause();
	if (show_menu) {
		if (!os9x_lowbat) {
			if (CPUPack.CPU.SRAMModified) {
				Memory.SaveSRAM( (char*)S9xGetSaveFilename(".SRM") );
				CPUPack.CPU.SRAMModified=0;
			}
		}
		//initUSBdrivers();
		root_menu();
#ifndef FW3X
		endUSBdrivers();
#endif
		os9x_specialaction=0;
		if (!os9x_lowbat) {
			if (menu_modified) {
				save_rom_settings(Memory.ROMCRC32,Memory.ROMName);
				save_settings();
			}
		}
		if ((in_emu==1)&&os9x_netplay&&os9x_getnewfile) {
			msgBoxLines(s9xTYL_msg[ADHOC_CLOSING], 60);
#ifdef USE_ADHOC
			os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
#else
			os9x_netplay=0;os9x_adhoc_active=0;
#endif
		}
	}

#ifdef USE_ADHOC
	if (os9x_netplay) {
		msgBoxLines(s9xTYL_msg[ADHOC_WAITING_OTHER], 10);

		//filename																																			
		filename=(char*)S9xGetSaveFilename (".znt");
		if ((ret=psp_net_recv_file(filename))<0) {
			msgBoxLines(s9xTYL_msg[ADHOC_NETWORKERR_1], 60);
			os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
			after_pause();
			return ret;
		}

		//reset netplay related
		os9x_updatepadFrame = 0;os9x_oldframe=0;
		os9x_snespad=0;memset(os9x_netsnespad,0,sizeof(os9x_netsnespad));memset(os9x_netcrc32,0,sizeof(os9x_netcrc32));
		os9x_netsynclost=0;
		os9x_oldsnespad=0;
		os9x_updatepadcpt=0;os9x_padfirstcall=1;

		//load received state
		if (!os9x_load(".znt")) {
			msgBoxLines(s9xTYL_msg[ADHOC_CANNOTFIND], 60);
		}
		remove(filename);

		//sync stuff
		c=0;
		adhocSendRecvAck(&c,1);
	}
#endif
	after_pause();
	return 0;
}
#endif

static void net_send_settings() {
#ifdef USE_ADHOC
	unsigned int length;
	FILE *f;
	char filename[256];
	uint8 c;
	char buffer[256];



	sprintf(filename,"%s/tmp.ini",LaunchDir);
	memset(buffer,0,256);
	save_buffer_settings(buffer);
	f = fopen(filename,"wb");
	fwrite(buffer,1,256,f);
	fclose(f);

	if (psp_net_send_file(filename)) {
		msgBoxLines(s9xTYL_msg[ADHOC_NETWORKERR_1], 60);
		os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
	} else {
		//reset netplay related
		os9x_updatepadFrame = 0;os9x_oldframe=0;
		os9x_snespad=0;memset(os9x_netsnespad,0,sizeof(os9x_netsnespad));memset(os9x_netcrc32,0,sizeof(os9x_netcrc32));
		os9x_netsynclost=0;
		os9x_oldsnespad=0;
		os9x_updatepadcpt=0;os9x_padfirstcall=1;
		//send a sync packet
		length=1;
		adhocRecvSendAck(&c,&length);
	}
	remove(filename);
#endif
}
#ifdef USE_ADHOC
static void net_receive_settings() {
	unsigned int file_size,length;
	unsigned int crc32,rlen;
	int ret;
	char filename[256];
	uint8 c;
	char buffer[256];
	FILE *f;

	sprintf(filename,"%s/tmp.ini",LaunchDir);

	msgBoxLines(s9xTYL_msg[ADHOC_WAITING_OTHER], 10);

	//filename																																									
	if ((ret=psp_net_recv_file(filename))<0) {
		msgBoxLines(s9xTYL_msg[ADHOC_NETWORKERR_1], 60);
		os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
	} else {
		//reset netplay related
		os9x_updatepadFrame = 0;os9x_oldframe=0;
		os9x_snespad=0;memset(os9x_netsnespad,0,sizeof(os9x_netsnespad));memset(os9x_netcrc32,0,sizeof(os9x_netcrc32));
		os9x_netsynclost=0;
		os9x_oldsnespad=0;
		os9x_updatepadcpt=0;os9x_padfirstcall=1;

		//load received state
		memset(buffer,0,256);
		f=fopen(filename,"rb");
		fread(buffer,1,256,f);
		fclose(f);
		load_buffer_settings(buffer);													
		//sync stuff
		c=0;
		adhocSendRecvAck(&c,1);
	}
	remove(filename);
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
static void check_battery() {
	if (scePowerIsBatteryExist()) {
		int oldvalue=os9x_lowbat;
		os9x_lowbat=scePowerIsLowBattery();
		if ((os9x_lowbat)&&(!oldvalue)) {
			msgBoxLines(s9xTYL_msg[BAT_ISLOW], 60 * 3);
			pgFillAllvram(0);
			//reset timer for synchro stuff
		} else if ((!os9x_lowbat)&&(oldvalue)) {
			pgPrintAllBG(0,33,0xffff,"                               ");
		}
	}
}

void os9x_savecheats() {
	S9xSaveCheatFile( (char*)S9xGetSaveFilename( ".cht" ) );
}

#ifndef FW3X
//helper function to make things easier
static int LoadStartModule(char *path) {
	u32 loadResult;
	u32 startResult;
	int status;
	loadResult = sceKernelLoadModule(path, 0, NULL);
	if (loadResult & 0x80000000) return -1;
	else startResult = sceKernelStartModule(loadResult, 0, NULL, &status, NULL);
	if (loadResult != startResult) return -2;
	return 0;
}

static void loadUSBdrivers(void) {
	//start necessary drivers
	LoadStartModule("flash0:/kd/semawm.prx");
	LoadStartModule("flash0:/kd/usbstor.prx");
	LoadStartModule("flash0:/kd/usbstormgr.prx");
	LoadStartModule("flash0:/kd/usbstorms.prx");
	LoadStartModule("flash0:/kd/usbstorboot.prx");
}

int initUSBdrivers(void) {
	//connect USB
	uint32 state = sceUsbGetState();
	if (state & PSP_USB_ACTIVATED) return 0;
	int retVal = sceUsbStart(PSP_USBBUS_DRIVERNAME, 0, 0);
	if (retVal != 0) {
		sprintf(str_tmp, s9xTYL_msg[ERR_USB_STARTING_USBBUS], retVal);
			msgBoxLines(str_tmp,60);
			return -1;
	}
	retVal = sceUsbStart(PSP_USBSTOR_DRIVERNAME, 0, 0);
	if (retVal != 0) {
		sprintf(str_tmp, s9xTYL_msg[ERR_USB_STARTING_USBMASS], retVal);
		msgBoxLines(str_tmp,60);
		return -2;
	}
	retVal = sceUsbstorBootSetCapacity(0x800000);
	if (retVal != 0) {
		sprintf(str_tmp, s9xTYL_msg[ERR_USB_SETTING_CAPACITY], retVal);
		msgBoxLines(str_tmp,60);
		return -3;
	}
	retVal = sceUsbActivate(0x1C8);
	if (retVal) return -4;

  return 0;
}

int endUSBdrivers(void) {
	uint32 state = sceUsbGetState();
	if (state & PSP_USB_ACTIVATED) {
		sceUsbDeactivate(0x1C8);
		sceUsbStop(PSP_USBSTOR_DRIVERNAME,0,NULL);
		sceUsbStop(PSP_USBBUS_DRIVERNAME,0,NULL);
	}
	return 0;
}
#endif //FW3X
