#include "platform/app_module_common.h"
void os9x_osk_decode_to_sjis(const unsigned short *outtext, char *name, int limit) {
	int i, j = 0, k;
	if (!name || limit <= 0) return;
	if (!outtext) {
		name[0] = 0;
		return;
	}
	for (i = 0; outtext[i] && j < limit - 1; i++) {
		for (k = 0; k < TOTAL_TBL; k++) {
			if (outtext[i] == map[k][1]) {
				int code = map[k][0];
				if (code > 0xFF) {
					if (j + 2 >= limit) {
						name[j] = 0;
						return;
					}
					name[j++] = (char)(code >> 8);
					name[j++] = (char)(code & 0xFF);
				} else {
					name[j++] = (char)(code & 0xFF);
				}
				break;
			}
		}
		if (k == TOTAL_TBL) {
			name[j++] = '?';
		}
	}
	name[j] = 0;
}

int scroll_message_input(char *name,int limit) {
	struct Vertex *vertices,*vertices_ptr;
	u16 *scr_bg=(u16*)(0x44000000+(512*272*2)*2);

	SceCtrlData paddata;
	//int oldmenufx;
	int exit_osk;
	unsigned char key,name_pos;
	//oldmenufx=os9x_menufx;
	//os9x_menufx=1;

//	danzeff_load16(LaunchDir);
	if (os9x_osk) {
		if (!danzeff_isinitialized()) {
			msgBoxLines(s9xTYL_msg[ERR_INIT_OSK], 20);
			return 0;
		} else {
			danzeff_moveTo(20,20);
			exit_osk=0;
			name_pos=0;
			while (name[name_pos]) name_pos++;
			while (!exit_osk) {

				sceGuStart(GU_DIRECT,list);
				sceGuEnable(GU_TEXTURE_2D);
				sceGuTexFilter(GU_NEAREST,GU_NEAREST);
				sceGuDisable(GU_DEPTH_TEST);
  				sceGuDisable(GU_ALPHA_TEST);
  				//sceGuDepthMask(GU_TRUE);
				sceGuTexMode(GU_PSM_5551,0,0,0); //16bit texture
				sceGuScissor(0,0,480,272);
				sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);
				sceGuTexImage(0,512,512,512,(u8*)scr_bg);
  				vertices = (struct Vertex*)sceGuGetMemory(2 * sizeof(struct Vertex));
  				vertices_ptr=vertices;
				vertices_ptr[0].u = 0; vertices_ptr[0].v = 0;
				vertices_ptr[0].x = 0; vertices_ptr[0].y = 0; vertices_ptr[0].z = 0;
				vertices_ptr[1].u = 480; vertices_ptr[1].v = 272;
				vertices_ptr[1].x = 480; vertices_ptr[1].y = 272; vertices_ptr[1].z = 0;
				sceGuDrawArray(GU_SPRITES,GU_TEXTURE_16BIT|GU_VERTEX_16BIT|GU_TRANSFORM_2D,2,0,vertices);
				sceGuFinish();
  				sceGuSync(0,0);

				sceCtrlPeekBufferPositive(&paddata, 1);
				switch (key=danzeff_readInput(paddata)) {
					case DANZEFF_START:exit_osk=1;break;
					case DANZEFF_SELECT:exit_osk=2;break;
					case 8://backspace
						if (name_pos>0) {
							name_pos--;
						}
						name[name_pos]=0;
						break;
					default:
						if (key>=32 && limit > 0 && name_pos < limit - 1) {
							name[name_pos++]=key;
							name[name_pos]=0;
						}
						break;
				}
				mh_printSel(200,20,name,0xFFFF);
				danzeff_render();

				sceDisplayWaitVblankStart();
  				sceGuSwapBuffers();
				pg_drawframe++;
				pg_drawframe&=1;
			}

			while (get_pad()) pgWaitV();

			return (exit_osk==1);
		}
	} else {
		int done = 0,i,j,k;
		// INIT OSK
		unsigned short intext[128]  = { 0 }; // text already in the edit box on start
		unsigned short outtext[128] = { 0 }; // text after input
		unsigned short desc[128]; // description
		SceUtilityOskData data[1];
		SceUtilityOskParams osk;
		struct Vertex *vertices,*vertices_ptr;
		u16 *scr_bg=(u16*)(0x44000000+(512*272*2)*2);

		unsigned const char *src = (unsigned const char *)s9xTYL_msg[SCROLL_OSK_DESC];
		for (i = 0; *src; i++) {
			if ((0x80 < *src && *src < 0xA0) || (0xDF < *src && *src < 0xF0)) {
				k = *src++;
				k += *src++ << 8;
			}
			else k = *src++;
			for (j = 0; j < TOTAL_TBL; j++)
				if (map[j][0] == k)
					break;
			if (j == TOTAL_TBL) {
				desc[i] = '?';
				continue;
			}
			desc[i] = map[j][1];
		}
		desc[i] = 0;

		memset(&data, 0, sizeof(data));
		data[0].language = os9x_language; // english
		data[0].lines = 1; // just online
		data[0].unk_24 = 1; // set to 1
		data[0].desc = desc;
		data[0].intext = intext;
		data[0].outtextlength = 128; // sizeof(outtext) / sizeof(unsigned short)
		data[0].outtextlimit = limit; // just allow n chars
		data[0].outtext = outtext;

		memset(intext,0,128*2);
		for(i = 0; name[i]; i++) {
			intext[i]=name[i];
		}

		memset(&osk, 0, sizeof(osk));
		osk.base.size = sizeof(osk);
		sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &osk.base.language);
		sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_UNKNOWN, &osk.base.buttonSwap);
		osk.base.graphicsThread = 17;
		osk.base.accessThread = 19;
		osk.base.fontThread = 18;
		osk.base.soundThread = 16;
		osk.datacount = 1;
		osk.data = data;

	// Only ascii code is handled so only the input of the small letters is printed

		int rc = sceUtilityOskInitStart(&osk);
		if(rc) {
			return 0;
		}
		while(!done) {

			sceGuStart(GU_DIRECT,list);
			sceGuEnable(GU_SCISSOR_TEST);
			sceGuEnable(GU_TEXTURE_2D);
			sceGuTexFilter(GU_NEAREST,GU_NEAREST);
			sceGuDisable(GU_DEPTH_TEST);
  			sceGuDisable(GU_ALPHA_TEST);
  			//sceGuDepthMask(GU_TRUE);
			sceGuTexScale(1.0f/512.0f,1.0f/512.0f);
			sceGuTexOffset(0,0);
			sceGuTexMode(GU_PSM_5551,0,0,0); //16bit texture
			sceGuScissor(0,0,480,272);
			sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);
			sceGuTexImage(0,512,512,512,(u8*)scr_bg);
  			vertices = (struct Vertex*)sceGuGetMemory(2 * sizeof(struct Vertex));
  			vertices_ptr=vertices;
			vertices_ptr[0].u = 0; vertices_ptr[0].v = 0;
			vertices_ptr[0].x = 0; vertices_ptr[0].y = 0; vertices_ptr[0].z = 0;
			vertices_ptr[1].u = 480; vertices_ptr[1].v = 272;
			vertices_ptr[1].x = 480; vertices_ptr[1].y = 272; vertices_ptr[1].z = 0;
			sceGuDrawArray(GU_SPRITES,GU_TEXTURE_16BIT|GU_VERTEX_16BIT|GU_TRANSFORM_2D,2,0,vertices);
			sceGuFinish();
  			sceGuSync(0,0);

			switch(sceUtilityOskGetStatus()) {
			case PSP_UTILITY_DIALOG_INIT :
				j=mh_length(s9xTYL_msg[INIT_OSK]);
				i=(480-j)/2;
				pgDrawFrame(i-5-1,125-1,i+j+5+1,145+1,12|(2<<5)|(2<<10));
  				pgDrawFrame(i-5-2,125-2,i+j+5+2,145+2,28|(10<<5)|(10<<10));
				pgFillBox(i-5,125,i+j+5,145,(20)|(4<<5)|(4<<10));
				mh_print(i, 130, s9xTYL_msg[INIT_OSK], 31 | (28 << 5) | (24 << 10));
				break;
			case PSP_UTILITY_DIALOG_VISIBLE :
				sceUtilityOskUpdate(2); // 2 is taken from ps2dev.org recommendation
				break;
			case PSP_UTILITY_DIALOG_QUIT :
				sceUtilityOskShutdownStart();
				break;
			case PSP_UTILITY_DIALOG_FINISHED :
				done = 1;
				break;
			case PSP_UTILITY_DIALOG_NONE :
			default :
				break;
			}

			sceDisplayWaitVblankStart();
			sceGuSwapBuffers();
			pg_drawframe++;
			pg_drawframe&=1;
		}

		if (data[0].result!=PSP_UTILITY_OSK_RESULT_CHANGED) return 0;

		os9x_osk_decode_to_sjis(data[0].outtext, name, limit);

		return 1;
	}

	//os9x_menufx=oldmenufx;

//	danzeff_free();
}


static void show_message() {
#define BLANK_LINES 18
		char *decrypted_message,*p;
		int message_size;
		char password[32];
		char **msg_lines;
		int i,lines;


		strcpy(password,PASSWORD_XORED);
		message_size=sizeof(message);
		decrypted_message=(char*)malloc(message_size+1);
		decrypt((char*)message,decrypted_message,message_size,password);

		//pgFillBox(240-150+1,136-60+1,240+150-1,136+50-1,(16<<10)|(10<<5)|7);
		//pgDrawFrame(240-150,136-60,240+150,136+50,(12<<10)|(8<<5)|5);

		//prepare message to be diplayed

		//decrypt
		p=decrypted_message;
		p[message_size]=0;
		// 'lineify' it
		lines=0;
		while (*p) {
			i=0;
			//get new line
			while ((p[i]!=0x0D)&&(p[i])) i++;
			//if line carriage return, skip it & put a '0' / end of string
			if (p[i]==0x0D) {
				p[i]=0;p[i+1]=0; //0x0D 0x0A
				i+=2;
			}
			lines++;
			p=p+i;
		}

		lines+=BLANK_LINES;
		msg_lines=(char**)malloc(sizeof(char*)*lines);
		for (i=0;i<BLANK_LINES ;i++) {
			msg_lines[i]=NULL;
		}
		p=decrypted_message;
		for (i=BLANK_LINES ;i<lines;i++){
			msg_lines[i]=(char*)malloc(strlen(p)+1);
			strcpy(msg_lines[i],p);
			p=p+strlen(p)+2;
		}
		//free decrypted raw message
		free(decrypted_message);

		scroll_message(msg_lines, lines, 0, 1, s9xTYL_msg[SCROLL_DISCLAIMER]);

		//free 'linified' message
		for (i=0;i<lines;i++) if (msg_lines[i]) free(msg_lines[i]);
		free(msg_lines);

		//free(scr_bg);
}


////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
void welcome_message(){
	char str[256];
	int res,show_msg=1;
	SceIoStat stat;

	sprintf(str,"%s/%s",LaunchDir,"s9xTYL.ini");
	res=sceIoGetstat("s9xTYL.ini",&stat);
	if (res<0) res=sceIoGetstat(str,&stat);
	if (res>=0) {
		SceKernelTimeval tv = {0, 0};
		time_t cur_time;
		sceKernelLibcGettimeofday(&tv, NULL);
		cur_time = (time_t)tv.tv_sec;
		cur_time+=os9x_timezone*60+os9x_daylsavings*3600;
		show_msg=0;
	}
	if (show_msg) show_message();

#ifdef ME_SOUND
	//if (show_msg) msgBoxLines("WARNING EXPERIMENTAL BETA VERSION\n\nSound is emulated by MEDIA ENGINE\n\nSLEEP MODE IS NOT SUPPORTED",2*60);
#endif

}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
int os9x_getfile() {
#ifdef __DEBUG_SNES_
	sprintf(rom_filename,__DEBUG__ROM__);
	strcpy(LastPath,"ms0:/PSP/GAME/snes9xTYL/");
#else
	strcpy(rom_filename,lastRom);

	bypass_rom_settings=getFilePath(rom_filename,os9x_notfirstlaunch)-1;
	if (bypass_rom_settings<0) return 0;

	strcpy(lastRom,os9x_shortfilename(rom_filename));
	strcpy(romPath,LastPath);
#endif
	char *file_ext=strrchr((const char *)rom_filename,'/');
	if (!file_ext) file_ext=rom_filename;
	else file_ext++;
  snprintf(shortrom_filename,sizeof(shortrom_filename),"%s",file_ext);

	if (strcasecmp(os9x_filename_ext(rom_filename),"spc")==0) {
		return 2;
	}
	return 1;
}

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
