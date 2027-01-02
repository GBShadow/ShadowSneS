/*
 * menu_fileviewer.c - File viewer menu slice (Phase 4A, T18).
 */
#include "menu_fileviewer.h"
#include "menu_internal.h"

#ifndef HOST_TEST_BUILD
#include "psp.h"
#include "theme.h"
#include "filer.h"
#include "homehook.h"
#include "menu_fx.h"
#include "blitter.h"
#include "img_jpeg.h"
#include "unzip.h"
#include "snes9x.h"
#include "cheats.h"
#include "os9xZ_openspc.h"
#include <math.h>
#endif

int viewfile_pos=0;
char viewfile_oldfilename[256];
char lastpath_save[256];
char filename[256];
int menu_viewfile(char *mode) {
	FILE *f;
	char *txtdata,*p;
	int fsize;
	int i,lines,newlines,dosmode;
	char **msg_lines;
	char *pszExt;

	if (mode) {mode[0]=0;return 0;}

	strncpy(lastpath_save,LastPath,255);
	strncpy(LastPath,os9x_viewfile_path,255);
	if (getNoExtFilePath(filename,1)==1) {

		if((pszExt = strrchr(filename, '.'))) {
			pszExt++;
			if (!strcasecmp("txt",pszExt)) {
				//read file

				f=fopen(filename,"rb");
				if (!f) return 0;
				fseek(f,0,SEEK_END);
				fsize=ftell(f);
				if (fsize < 0) {
					fclose(f);
					return 0;
				}
				fseek(f,0,SEEK_SET);
				txtdata=(char*)malloc((size_t)fsize+2);
				if (!txtdata) {
					fclose(f);
					msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
					return 0;
				}
				fsize = (int)fread(txtdata,1,(size_t)fsize,f);
				fclose(f);
				if (fsize < 0) {
					free(txtdata);
					return 0;
				}
				txtdata[fsize]=0;
				txtdata[fsize+1]=1;

				p=txtdata;
				// 'lineify' it
				lines=0;
				dosmode=0;
				while (p < txtdata + fsize && *p) {
					i=0;
					//get new line
					while (p + i < txtdata + fsize && (p[i]!=0x0D)&&(p[i]!=0x0A)&&(p[i])) i++;
					//if line carriage return, skip it & put a '0' / end of string
					if (p + i < txtdata + fsize && p[i]==0x0D) {//DOS or MAC
						p[i]=0;i++;
						if (p + i < txtdata + fsize && p[i]==0x0A) {//DOS
							p[i]=0; //0x0D 0x0A
							i++;
							dosmode=1;
						}
					} else if (p + i < txtdata + fsize && p[i]==0x0A) {//UNIX
						p[i]=0;i++;
					}
					lines++;
					p=p+i;
				}

				p=txtdata;
				//1st pass, check lines for too long ones
				newlines=0;
				for (i=0;i<lines;i++){
					if (strlen(p)) {
						int pos;
						char *q=p;
						//while lines too long, newline
						while (mh_length(q)>480) {
							pos=mh_trimlength(q);
							q=q+pos;
							newlines++;
						}
					}
					p=p+strlen(p)+(dosmode?2:1);
				}
				if (newlines) {
					char *newtxtdata;
					newtxtdata=(char*)malloc(fsize+2+newlines);
					if (!newtxtdata) {
						msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
						return 0;
					}
					memcpy(newtxtdata,txtdata,fsize+2);
					free(txtdata);
					txtdata=newtxtdata;
				}

				lines+=2+newlines;
				msg_lines=(char**)malloc(lines*sizeof(char*));
				if (!msg_lines) {
					free(txtdata);
					msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
					return 0;
				}
				msg_lines[0]=msg_lines[1]=NULL;
				p=txtdata;
				for (i=2;i<lines;i++){
					if (strlen(p)) {
						if (mh_length(p)<=480) {
							msg_lines[i]=p;
							p=p+strlen(p)+(dosmode?2:1);
						} else {
							int pos;
							char *r,*q=p;
							//while lines too long, newline
							while (mh_length(q)>480) {
								pos=mh_trimlength(q);
								msg_lines[i++]=q;
								q=q+pos;
								r=q;
								//1st, go to the end
								for (;;) {
									if ((*r==0)&&(*(r+1)==1)) break;
									r++;
								}
								r+=2;
								//now move
								for (;;) {
									*r=*(r-1);
									r--;
									if (r==q) break;
								}
								*q=0;
								q++;
							}
							if (strlen(q)) {
								msg_lines[i]=q;
								p=q+strlen(q)+(dosmode?2:1);
							} else {
								msg_lines[i]=NULL;
								p=p+(dosmode?2:1);
							}
						}
					}	else {
						msg_lines[i]=NULL;
						p=p+(dosmode?2:1);
					}
				}

				if (viewfile_pos) {//help to init oldfilename first time
					if (strcmp(viewfile_oldfilename,filename)) viewfile_pos=0; //new file, reset pos
				}
				strcpy(viewfile_oldfilename,filename);
				strncpy(os9x_viewfile_path,LastPath,255);

				p=strrchr(filename,'/');
				if (!p) p=filename;
				else p=p+1;


				viewfile_pos=scroll_message(msg_lines,lines,viewfile_pos,0,p);


				//free 'linified' message
				free(txtdata);
				free(msg_lines);
				fx_init();
			}
		}
	}
	strncpy(LastPath,lastpath_save,255);
	return 0;
}

