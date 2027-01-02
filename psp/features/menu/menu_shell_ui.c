/*
 * menu_shell_ui.c - Menu frame/basic rendering helpers (Phase 4B, T23).
 */
#include "menu_shell.h"
#include "menu_internal.h"
#ifndef HOST_TEST_BUILD
#include "psp.h"
#include "theme.h"
#include "menu_fx.h"
#include "blitter.h"
#include "imageio.h"
#include "psp_msg.h"
#include "menu_music.h"
#include "os9xZ_openspc.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#endif

START_EXTERN_C
void menu_drawFrame(int selected);
extern void show_background(int mul,int add);
extern volatile int g_bSleep;
extern IMAGE *icons[8];
extern int icons_col[8];
END_EXTERN_C

/* Globals owned by the menu shell (defined here). */
u16 *menu_bg;
int exit_menu,menu_modified,cheats_modified;
int cheats_first = 0;
int cheats_nextpage_available = 0;
int menu_cnt,menu_cnt2,menu_cnt3,pad_cnt,pad_cnt_acc,menu_panel_pos,menu_scrolling;
int menu_current_smoothing=0;
int menu_current_smoothing_icon=0;
int snap=0;
uint32 g_ROMCRC32;

void menu_alertmsg(const char *msg) {
	int w, pulse;
	unsigned short bar_col;
	if (!msg) return;
	w = mh_length(msg);
	pgFillBox(13, 13, 13 + 5 + w + 5, 13 + 5 + 16 + 5, COLOR_PIXEL_GROUND2);
	pgDrawFrame(13, 13, 13 + 5 + w + 5, 13 + 5 + 16 + 5, COLOR_PIXEL_BORDER);
	/* Calm Indigo Pixel left accent bar with subtle pulse */
	pulse = (menu_cnt >> 4) & 1;
	bar_col = pulse ? COLOR_PIXEL_ACCENT : COLOR_PIXEL_ACCENT_2;
	pgFillBox(13, 13, 15, 13 + 5 + 16 + 5, bar_col);
	mh_print(13 + 6, 13 + 6, msg, COLOR_PIXEL_INK);
}

int menu_buildbg(void) {
	u16 *src,*dst;
	int i;

	dst=menu_bg;
	show_background(bg_img_mul,(os9x_lowbat ? COLOR_PIXEL_DANGER : COLOR_PIXEL_GROUND));
	/* Indigo Pixel topbar & footer chrome */
	pgFillBox(0, 0, 479, 12, COLOR_PIXEL_GROUND2);
	pgDrawFrame(0, 13, 479, 13, COLOR_PIXEL_BORDER);
	pgDrawFrame(0, 14, 479, 14, COLOR_PIXEL_ACCENT_2);
	pgFillBox(0, 272 - 13, 479, 271, COLOR_PIXEL_GROUND2);
	pgDrawFrame(0, 272 - 15, 479, 272 - 15, COLOR_PIXEL_ACCENT_2);
	pgDrawFrame(0, 272 - 14, 479, 272 - 14, COLOR_PIXEL_BORDER);
	mh_print(4, 1, EMUNAME_VERSION, COLOR_PIXEL_ACCENT);

	for (i=0;i<272;i++) {
		src = (u16*)pgGetVramAddr(0,i);
		memcpy(dst,src,480*2);
		dst+=480;
	}
	return 0;
}

////////////////////////////////////////
// menu_basic : handle frame drawing,
//  input reading & counters update

void show_bg(u16 *src){
	u16 *dst;
	int i;
	if (!src) return;
	for (i=0;i<272;i++) {
		dst = (u16*)pgGetVramAddr(0,i);
		memcpy(dst,src,480*2);
		src+=480;
	}
}

void menu_basic(int selected) {
	static int cpt_lowbat=0;
	if (!((cpt_lowbat++)&63)) {
		int oldvalue=os9x_lowbat;
		os9x_lowbat=scePowerIsLowBattery();
		if (oldvalue!=os9x_lowbat) {
			menu_buildbg();
		}
	}

	menu_current_smoothing = 3 + roundf(sinf(menu_cnt * 3.14159 / 30) * 3);
	menu_current_smoothing_icon = 4 + roundf(sinf(menu_cnt * 3.14159 / 30) * 4);

	if (menu_scrolling<0) {
		menu_scrolling=roundf(-64 * cosf(menu_cnt2 * 3.14159 / 16));
		if (menu_scrolling>0) menu_scrolling=0;
	}
	if (menu_scrolling>0) {
		menu_scrolling = roundf(64 * cosf(menu_cnt2 * 3.14159 / 16));
		if (menu_scrolling<0) menu_scrolling=0;
	}

	menu_cnt++;
	menu_cnt2++;
	menu_cnt3++;
	//draw menu
	menu_drawFrame(selected);

  //input scan
	new_pad=0;
  if (!pad_cnt) {
   	new_pad=get_pad();

		if (old_pad==new_pad) {
			if (pad_cnt_acc<6) {pad_cnt=1;pad_cnt_acc++;}
			else pad_cnt=0;
		}
		else {pad_cnt_acc=0;pad_cnt=5;}
		old_pad=new_pad;
  }
  else pad_cnt--;

	//add the 'X to return' message at bottom
	if (selected > -2) {
		sprintf(str_tmp, s9xTYL_msg[MENU_STATUS_GENERIC_MSG1], os9x_btn_negative_str);
		mh_printCenter(260, str_tmp, INFOBAR_COL);

		if (menu_music) {
			sprintf(str_tmp, s9xTYL_msg[MENU_STATUS_GENERIC_CHANGEMUSIC]);
			mh_print(13,260,str_tmp,INFOBAR_COL);
		}
	}

  //right panel
  if (selected==2) { //in
		if (menu_panel_pos>280) {
			menu_panel_pos = 479 - roundf((479 - 280 + 10) * powf(sinf(3.14159 * menu_cnt2 / 12), 3));
			if (menu_panel_pos<280) menu_panel_pos=280;
		}
    pgFillBox(menu_panel_pos, 15, 479, 272 - 16, COLOR_PIXEL_GROUND2);
    pgDrawFrame(menu_panel_pos - 1, 15, menu_panel_pos - 1, 272 - 16, COLOR_PIXEL_BORDER);
    pgDrawFrame(menu_panel_pos - 2, 15, menu_panel_pos - 2, 272 - 16, COLOR_PIXEL_ACCENT);
  }
  if (selected==3) { //out
  	//add the 'X to return' message at bottom

		if (menu_panel_pos<479) {
			menu_panel_pos = 479 - roundf((479 - 280) * powf(cosf(3.14159 * menu_cnt2 / 12), 3));
			if (menu_panel_pos>479) menu_panel_pos=479;
		}
    pgFillBox(menu_panel_pos, 15, 479, 272 - 16, COLOR_PIXEL_GROUND2);
    pgDrawFrame(menu_panel_pos - 1, 15, menu_panel_pos - 1, 272 - 16, COLOR_PIXEL_BORDER);
    pgDrawFrame(menu_panel_pos - 2, 15, menu_panel_pos - 2, 272 - 16, COLOR_PIXEL_ACCENT);
  }


  if (menu_music) {
  	if (menu_music_panel_mode) {
  		//same for music playback
	  	if (menu_music_panel_mode==1) { //panel in
	  		if (menu_music_panel_pos < menu_music_panel_size)
				menu_music_panel_pos = roundf((menu_music_panel_size + 10) * powf(sinf(3.14159*menu_cnt3/40), 3));
	  		if (menu_music_panel_pos>=menu_music_panel_size) {menu_music_panel_mode=2;menu_music_panel_pos=menu_music_panel_size;}
	  	} else if (menu_music_panel_mode<2+60*2) { //panel shown, small delay to read
	  		menu_music_panel_mode++;
	  		if (menu_music_panel_mode>=2+60*2) menu_cnt3=0;
	  	} else { //panel out
	  		if (menu_music_panel_pos > 0)
				menu_music_panel_pos = roundf(menu_music_panel_size * powf(cosf(3.14159 * menu_cnt3 / 40), 3));
	  		if (menu_music_panel_pos<=0) {menu_music_panel_pos=0;menu_music_panel_mode=0;}
	  	}
	    pgFillBox(0, 271 - 37, menu_music_panel_pos, 271, COLOR_PIXEL_GROUND2);

	    pgDrawFrame(0, 271 - 39, menu_music_panel_pos + 2, 271 - 39, COLOR_PIXEL_ACCENT);
	    pgDrawFrame(0, 271 - 38, menu_music_panel_pos + 1, 271 - 38, COLOR_PIXEL_BORDER);
	    pgDrawFrame(menu_music_panel_pos + 1, 271 - 38, menu_music_panel_pos + 1, 271, COLOR_PIXEL_BORDER);
	    pgDrawFrame(menu_music_panel_pos + 2, 271 - 39, menu_music_panel_pos + 2, 271, COLOR_PIXEL_ACCENT);

	    mh_print(menu_music_panel_pos-menu_music_panel_size+5, 271 - 36, s9xTYL_msg[MENU_MISC_BGMUSIC_GAMETITLE], PANEL_TEXTCMD_COL);
	    mh_print(menu_music_panel_pos-menu_music_panel_size+5 + mh_length(s9xTYL_msg[MENU_MISC_BGMUSIC_GAMETITLE]), 271-36, menu_music_gametitle, PANEL_BUTTONCMD_COL);
	    mh_print(menu_music_panel_pos-menu_music_panel_size+5, 271 - 24, s9xTYL_msg[MENU_MISC_BGMUSIC_TITLE], PANEL_TEXTCMD_COL);
	    mh_print(menu_music_panel_pos-menu_music_panel_size+5 + mh_length(s9xTYL_msg[MENU_MISC_BGMUSIC_TITLE]), 271 - 24, menu_music_songname, PANEL_BUTTONCMD_COL);
	    mh_print(menu_music_panel_pos-menu_music_panel_size+5, 271 - 12, s9xTYL_msg[MENU_MISC_BGMUSIC_AUTHOR], PANEL_TEXTCMD_COL);
	    mh_print(menu_music_panel_pos-menu_music_panel_size+5 + mh_length(s9xTYL_msg[MENU_MISC_BGMUSIC_AUTHOR]), 271 - 12, menu_music_author, PANEL_BUTTONCMD_COL);
	  }
	  //check music
	  if (OSPC_IsFinished()) {
	  	menu_stopmusic();
	  	menu_startmusic();
	  }
  }
}

void menu_drawFrame(int selected) {
	int i,sel,x,y,/*j,*/col;

	if (g_bSleep) {
#ifdef ME_SOUND
		if (os9x_menumusic) menu_stopmusic();
		sceGuDisplay(0);
//20080420
//		scePowerSetClockFrequency(111,111,55); //set to 66MHz
#endif
		while(g_bSleep) pgWaitVn(10);			//wait 16*10 ms
#ifdef ME_SOUND
//20080420
//		scePowerSetClockFrequency(222,222,111);
		sceGuDisplay(1);
		if (os9x_menumusic) menu_startmusic();
#endif
	}


	show_bg(menu_bg);

	if (os9x_menufx) fx_main(pgGetVramAddr(0,0));

  show_batteryinfo();
  show_usbinfo();

  if (selected<0) return;

  //draw icons
  for (i=-1;i<7;i++) {
	//for (i=-1;i<=MENU_XMB_ICONS_NB;i++) {
		sel=(i+menu_current_xmb_index+MENU_XMB_ICONS_NB)%MENU_XMB_ICONS_NB;
		if ((sel>=0)&&(sel<MENU_XMB_ICONS_NB)) {
			x = (i + 1) * 64 + menu_scrolling;
			if (x < 480-64) {
				if (i==0) {
					if (selected) x-= 32;

					//mh_print_light(x+5,50,menu_xmb_icons[sel].label,31|(31<<5)|(31<<10),menu_current_smoothing);
					if (icons[sel]) {
						if (menu_scrolling) {
							int zoom_val=(menu_scrolling>0?menu_scrolling:-menu_scrolling);
							col=zoom_val*1;
							col=(col<<16)|(col<<8)|col;
							zoom_val=256-zoom_val*2;
							image_put(x+8+(48-48*zoom_val/256)/2,14+8+(48-48*zoom_val/256)/2,icons[sel],col,0,icons_col[sel],zoom_val);
						} else image_put_light(x,14,icons[sel],0,0,icons_col[sel],menu_current_smoothing_icon);
					}

					mh_print(x + 5, 74, s9xTYL_msg[menu_xmb_icons[sel].label_id], COLOR_PIXEL_INK);

					pgDrawFrame(x, 70, x + 60, 70, COLOR_PIXEL_ACCENT);
					pgDrawFrame(x, 71, x + 60, 71, COLOR_PIXEL_ACCENT_2);

				}
				else {
					if (selected&&(i==-1)) continue;

					if (icons[sel]) {
						if (  ((menu_scrolling<0)&&(i==1)) || ((menu_scrolling>0)&&(i==-1)) ) {
							int zoom_val=(menu_scrolling>0?menu_scrolling:-menu_scrolling);
							col=0x40-zoom_val*1;
							col=(col<<16)|(col<<8)|col;
							zoom_val=128+zoom_val*2;
							image_put(x+8+(48-48*zoom_val/256)/2,14+8+(48-48*zoom_val/256)/2,icons[sel],col,0,icons_col[sel],zoom_val);
						}
						else image_put(x+8+12,14+8+12,icons[sel],0x404040,0,icons_col[sel],128);
					}

					//mh_print(x+5,74,menu_xmb_icons[sel].label,16|(16<<5)|(16<<10));
				}
			}
		}
	}

	//dont draw menu netries if scrolling
	if (menu_scrolling) return;

	//draw menu entries
//	y=-12;
	y=0;
	x = (selected ? 30 : 50) + menu_scrolling;
/*	j=menu_current_xmb_index_entry[menu_current_xmb_index];

	col=abs(round(27*cos(menu_cnt2*3.14159/64)));
	if (j>=2) {//top is hidden
		col=((col+4)<<5)+((col)<<10)|((col)<<0);
		mh_print(x-15,88,SJIS_UP " ",col);
	}
	j=0; //used to detect bottom clipping*/
	for (i=0;i<MENU_XMB_ENTRIES_NB;i++) {
		if (menu_xmb_entries[i].menu_family_id==menu_current_xmb_index) {
			//if (menu_xmb_entries[i].menu_id<menu_current_xmb_index_entry[menu_current_xmb_index]-1) continue;
			if (menu_xmb_entries[i].menu_id==menu_current_xmb_index_entry[menu_current_xmb_index]) {
				//if (y>=130) {j=1;break;}
				//if (y<0) y+=12;

				// Draw help box before focus bar so long values remain completely covered and legible
				if (menu_xmb_entries[i].help_id) { //help label available
					msgBoxLinesRawPosLimit(279, 188, 199, 67, s9xTYL_msg[menu_xmb_entries[i].help_id]);
				}
				if (menu_xmb_entries[i].menu_func) { //menu func available ?
					//check func type : submenu or value
					menu_xmb_entries[i].menu_func(str_tmp);
					if (str_tmp[0]) {//a value has to be shown
						int row_end = x + 180 + mh_length(str_tmp) + 6;
						if (row_end > 475) row_end = 475;
						pgFillBox(x - 3, 100 + y + 2, row_end, 100 + y + 16, COLOR_PIXEL_ACCENT);
						mh_print(x, 100 + y + 4, s9xTYL_msg[menu_xmb_entries[i].label_id], COLOR_PIXEL_FOCUS_FG);
						mh_print(x + 180, 100 + y + 4, str_tmp, COLOR_PIXEL_FOCUS_FG);
					} else {
						int row_end = x + mh_length(s9xTYL_msg[menu_xmb_entries[i].label_id]) + 6;
						if (row_end > 475) row_end = 475;
						pgFillBox(x - 3, 100 + y + 2, row_end, 100 + y + 16, COLOR_PIXEL_ACCENT);
						mh_print(x, 100 + y + 4, s9xTYL_msg[menu_xmb_entries[i].label_id], COLOR_PIXEL_FOCUS_FG);
					}
				}

				y+=20;
			}else{
				//if (y>=130) {j=1;break;}

				if (menu_xmb_entries[i].menu_func) { //menu func available ?
					//check func type : submenu or value
					menu_xmb_entries[i].menu_func(str_tmp);
					if (str_tmp[0]) {//a value has to be shown
						mh_print(x, 100 + y, s9xTYL_msg[menu_xmb_entries[i].label_id], COLOR_PIXEL_INK);
						mh_print(x + 180, 100 + y, str_tmp, COLOR_PIXEL_MUTED);
					} else {
						mh_print(x, 100 + y, s9xTYL_msg[menu_xmb_entries[i].label_id], COLOR_PIXEL_INK);
					}
				}

				y+=12;
			}
		}
	}
}

