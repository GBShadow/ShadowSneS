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
	int i,lines,newlines,line_cap;
	char **msg_lines;
	char *pszExt;

	if (mode) {mode[0]=0;return 0;}

	strncpy(lastpath_save,LastPath,255);
	lastpath_save[255] = '\0';
	strncpy(LastPath,os9x_viewfile_path,255);
	LastPath[255] = '\0';
	if (getNoExtFilePath(filename,1)==1) {

		if((pszExt = strrchr(filename, '.'))) {
			pszExt++;
			if (!strcasecmp("txt",pszExt)) {
				//read file

				f=fopen(filename,"rb");
				if (!f) {
					strncpy(LastPath,lastpath_save,255);
					LastPath[255] = '\0';
					return 0;
				}
				fseek(f,0,SEEK_END);
				fsize=ftell(f);
				if (fsize < 0) {
					fclose(f);
					strncpy(LastPath,lastpath_save,255);
					LastPath[255] = '\0';
					return 0;
				}
				fseek(f,0,SEEK_SET);
				txtdata=(char*)malloc((size_t)fsize+1);
				if (!txtdata) {
					fclose(f);
					msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
					strncpy(LastPath,lastpath_save,255);
					LastPath[255] = '\0';
					return 0;
				}
				fsize = (int)fread(txtdata,1,(size_t)fsize,f);
				fclose(f);
				if (fsize < 0) {
					free(txtdata);
					strncpy(LastPath,lastpath_save,255);
					LastPath[255] = '\0';
					return 0;
				}
				txtdata[fsize]='\0';

				/* Normalize CRLF and CR to LF in place and count raw lines. */
				int out_len = 0;
				lines = 0;
				for (i = 0; i < fsize; i++) {
					char c = txtdata[i];
					if (c == '\r') {
						if (i + 1 < fsize && txtdata[i + 1] == '\n') i++;
						txtdata[out_len++] = '\0';
						lines++;
					} else if (c == '\n') {
						txtdata[out_len++] = '\0';
						lines++;
					} else {
						txtdata[out_len++] = c;
					}
				}
				if (out_len > 0 && txtdata[out_len - 1] != '\0') {
					lines++;
				}
				txtdata[out_len] = '\0';

				/* First pass: count wrapped sub-lines. */
				newlines = 0;
				p = txtdata;
				for (i = 0; i < lines && p < txtdata + out_len; i++) {
					size_t seg_len = strlen(p);
					if (seg_len > 0) {
						char *q = p;
						while (mh_length(q) > 480) {
							int pos = mh_trimlength(q);
							if (pos <= 0) break;
							q += pos;
							newlines++;
						}
					}
					p += seg_len + 1;
				}

				if (newlines > 0) {
					char *newtxtdata = (char*)malloc((size_t)out_len + 1 + (size_t)newlines);
					if (!newtxtdata) {
						free(txtdata);
						msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
						strncpy(LastPath,lastpath_save,255);
						LastPath[255] = '\0';
						return 0;
					}
					memcpy(newtxtdata, txtdata, (size_t)out_len + 1);
					free(txtdata);
					txtdata = newtxtdata;
				}

				line_cap = lines + 2 + newlines;
				msg_lines = (char**)calloc((size_t)line_cap, sizeof(char*));
				if (!msg_lines) {
					free(txtdata);
					msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
					strncpy(LastPath,lastpath_save,255);
					LastPath[255] = '\0';
					return 0;
				}

				int cur_len = out_len;
				int out_idx = 2;
				p = txtdata;
				for (i = 0; i < lines && p < txtdata + cur_len && out_idx < line_cap; i++) {
					size_t seg_len = strlen(p);
					if (seg_len == 0) {
						msg_lines[out_idx++] = NULL;
						p += 1;
						continue;
					}
					char *q = p;
					while (mh_length(q) > 480 && out_idx + 1 < line_cap) {
						int pos = mh_trimlength(q);
						if (pos <= 0) break;
						msg_lines[out_idx++] = q;
						q += pos;
						size_t tail = (size_t)((txtdata + cur_len + 1) - q);
						memmove(q + 1, q, tail);
						*q = '\0';
						q++;
						cur_len++;
					}
					if (out_idx < line_cap) {
						msg_lines[out_idx++] = q[0] ? q : NULL;
					}
					p = q + strlen(q) + 1;
				}
				lines = out_idx;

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

