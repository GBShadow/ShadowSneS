#include "psp.h"
#include "theme.h"

#include <pspaudio.h>

#define BOX_COLOR       COLOR_PIXEL_GROUND2
#define FRAME_COLOR     COLOR_PIXEL_ACCENT

#define ZIPBOX_COLOR    COLOR_PIXEL_ACCENT
#define ZIPFRAME_COLOR  COLOR_PIXEL_BORDER

#define TEXT_COLOR        COLOR_PIXEL_INK
#define TEXT_COLOR_OK     COLOR_PIXEL_OK
#define TEXT_COLOR_CANCEL COLOR_PIXEL_DANGER

extern int os9x_btn_positive_code;
extern int os9x_btn_negative_code;
extern const char *os9x_btn_positive_str;
extern const char *os9x_btn_negative_str;

////////////////////////////////////////////////////////////////////////////////////////
// Message box
////////////////////////////////////////////////////////////////////////////////////////
void msgBox(const char *msg,int delay_vblank) {
	int len;
	char str[60];
	
	if (!msg) return;
	pgCopyScreen();
	
	len=strlen(msg);
	if (len >= 50) {
		memcpy(str, msg, 47);
		str[47] = str[48] = str[49] = '.';
		str[50] = 0;
		len = 49;
	} else {
		memcpy(str, msg, (size_t)len + 1);
	}
	len*=8;

	pgFillBox(240-len/2-20-1,136-12-1,240+len/2+20+1,136+18+1,BOX_COLOR);
	pgDrawFrame(240-len/2-20,136-12,240+len/2+20,136+18,FRAME_COLOR);

	pgPrintCenter(17,TEXT_COLOR,str);

	pgScreenFlipV();
	if (delay_vblank<=0) delay_vblank=1;
	pgWaitVn(delay_vblank);
}

////////////////////////////////////////////////////////////////////////////////////////
// Multiple lines message box
////////////////////////////////////////////////////////////////////////////////////////
int msgBoxLines(const char *msg,int delay_vblank) {
	int len,width;
	unsigned char c;
	char str[256];
	int i,j,x,y,lines,ret=0;
	
	if (!msg) return -1;
  if (!(msg[0])) return -1;
	
	pgCopyScreen();
	
	lines=1;	
	j=0;
	len=0;
	width=0;
	while ((c=msg[len])) {
		if (((c>=0x80) && (c<0xa0)) || (c>=0xe0)) {
			len++;
		} else {
			if (c=='\n') {
				lines++;			
				if (width<(len-j)) width=len-j;
				j=len+1;
			}
		}
		len++;
	}	
	if (width<(len-j)) width=len-j;
	if (!width) width=strlen(msg);
	
	y=(272-lines*12)/2;
	x=(480-width*6)/2;
	
	pgFillBox(x-12-1,y-6-1,x+width*6+12+1,y+lines*12+6,BOX_COLOR);
	pgDrawFrame(x-12,y-6,x+width*6+12,y+lines*12+6-1,FRAME_COLOR);
	
	len=0;
	for (i=0;i<lines;i++){
		j=0;
		while ((c=msg[len])) {
			if (((c>=0x80) && (c<0xa0)) || (c>=0xe0)) {
				str[j++]=msg[len++];
			} else {
				if (c=='\n') break;
			}
			str[j++]=msg[len++];
		}
		if (msg[len]=='\n') len++;
		str[j]=0;
		mh_printCenter(y,str,TEXT_COLOR);
		ret=y;
		y+=12;
	}


	pgScreenFlipV();
	if (delay_vblank>0) pgWaitVn(delay_vblank);
	return ret;
}

static int msgBoxLinesRaw(const char *msg,int rev_line) {
	unsigned int len,width;
	unsigned char c;
	char str[256];
	int i,j,x,y,lines,ret=0;

	if (!msg) return -1;
	if (!msg[0]) return -1;

	pgCopyScreen();

	lines=1;
	j=0;
	len=0;
	width=0;
	while ((c=msg[len])) {
		if (((c>=0x80) && (c<0xa0)) || (c>=0xe0)) {			
			len++;
		} else {
			if (c=='\n') {
				lines++;			
				if (width<(len-j)) width=len-j;
				j=len+1;
			}
		}
		len++;
	}
	if (width<(len-j)) width=len-j;
	if (!width) width=strlen(msg);

	y=(272-lines*12)/2;
	x=(480-width*6)/2;

	pgFillBox(x-12-1,y-6-1,x+width*6+12+1,y+lines*12+6,BOX_COLOR);
	pgDrawFrame(x-12,y-6,x+width*6+12,y+lines*12+6-1,FRAME_COLOR);

	len=0;
	for (i=0;i<lines;i++){
		j=0;
		while ((c=msg[len])) {
			if (((c>=0x80) && (c<0xa0)) || (c>=0xe0)) {
				str[j++]=msg[len++];
			} else {
				if (c=='\n') break;
			}
			str[j++]=msg[len++];
		}
		if (msg[len]=='\n') len++;
		str[j]=0;
		if (i==rev_line) {
			width=mh_length(str);
			x=(480-width)>>1;
			pgFillBox(x-1,y-1,x+width+1,y+12-1,COLOR_PIXEL_ACCENT);
			pgDrawFrame(x-1,y-1,x+width+1,y+12-1,COLOR_PIXEL_ACCENT_2);
			mh_printCenter(y,str,COLOR_PIXEL_FOCUS_FG);
		}
		else mh_printCenter(y,str,TEXT_COLOR);
		ret=y;
		y+=12;
	}
	return ret;
}

void msgBoxLinesRawPosLimit(int x,int y,int w,int h,const char *msg) {
	int len,width;
	unsigned char c;
	char str[256];
	int x0,y0,i,j,lines;
	
	x0=x;y0=y;
	
	if (!msg) return;
	if (!msg[0]) return;

	lines=1;
	j=0;
	len=0;
	width=0;
	while ((c=msg[len])) {
		if (((c>=0x80) && (c<0xa0)) || (c>=0xe0)) {			
			len++;
		} else {
			if (c=='\n') {
				lines++;			
				if (width<(len-j)) width=len-j;
				j=len+1;
			}
		}
		len++;
	}
	if (width<(len-j)) width=len-j;
	if (!width) width=strlen(msg);

	pgFillBox(x,y,x+w,y+h,COLOR_PIXEL_GROUND2);
	pgDrawFrame(x-1,y-1,x+w,y+h+1,COLOR_PIXEL_BORDER);
	pgDrawFrame(x-2,y-2,x+w,y+h+2,COLOR_PIXEL_ACCENT_2);

	len=0;
	for (i=0;i<lines;i++){
		j=0;
		while ((c=msg[len])) {
			if (((c>=0x80) && (c<0xa0)) || (c>=0xe0)) {
				str[j++]=msg[len++];
			} else {
				if (c=='\n') break;
			}
			str[j++]=msg[len++];
		}
		if (msg[len]=='\n') len++;
		str[j]=0;
		mh_printLimit(x+6,y+6,x0+w-12,y0+h-12,str,TEXT_COLOR);
		y+=12;
	}
}


static void changeCodeVal(u32 idx,int dir,const char *fmt,char *code) {
	if ((!fmt)||(!code)) return;
	if (strlen(fmt)!=strlen(code)) return;
	if (idx>=strlen(fmt)) return;
	code[idx]+=dir;
	if (dir<0) {
		switch (fmt[idx]) {
			case 'X': //hexa
				if (code[idx]<'0') code[idx]='F';
				if ((code[idx]<'A')&&(code[idx]>'9')) code[idx]='9';
				break;
			case '9': //digit
				if (code[idx]<'0') code[idx]='9';
				break;
			case 'a': //alpha lowercase
				if (code[idx]<'a') code[idx]='z';
				break;
			case 'A': //alpha uppercase
				if (code[idx]<'A') code[idx]='Z';
				break;
		}
	} else {
		switch (fmt[idx]) {
			case 'X': //hexa
				if (code[idx]>'F') code[idx]='0';
				if ((code[idx]>'9')&&(code[idx]<'A')) code[idx]='A';
				break;
			case '9': //digit
				if (code[idx]>'9') code[idx]='0';
				break;
			case 'a': //alpha lowercase
				if (code[idx]>'z') code[idx]='a';
				break;
			case 'A': //alpha uppercase
				if (code[idx]>'Z') code[idx]='A';
				break;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////
// Input box : in fact confirm box...
////////////////////////////////////////////////////////////////////////////////////////
int inputBox(const char *msg) {
	int pad,y;
	int l=strlen(msg);
	char str[l+32];
	sprintf(str,"%s\n\n                    ", msg);
	y=msgBoxLinesRaw(str,-1);
	sprintf(str,"%s OK             ", os9x_btn_positive_str);
	mh_printCenter(y,str,TEXT_COLOR_OK);
	sprintf(str,"         %s %s", os9x_btn_negative_str, s9xTYL_msg[CANCEL]);
	mh_printCenter(y,str,TEXT_COLOR_CANCEL);
	pgScreenFlipV();
	while (get_pad()) pgWaitV();
	while (1){
		pad=get_pad();
		if (pad) while (get_pad()) pgWaitV();
		if (pad&os9x_btn_positive_code) return 1;
		if (pad&os9x_btn_negative_code) return 0;
	}
}

////////////////////////////////////////////////////////////////////////////////////////
// input box OK : in fact confirm OK box...
////////////////////////////////////////////////////////////////////////////////////////
int inputBoxOK(const char *msg) {
	int pad;
	int l=strlen(msg);
	char str[l+32];
	int y;
	strcpy(str,msg);
	strcat(str,s9xTYL_msg[INPUTBOX_OK]);
	y=msgBoxLinesRaw(str,-1);
	sprintf(str,SJIS_CIRCLE "," SJIS_CROSS "      ");
	mh_printCenter(y,str,TEXT_COLOR_OK);
	pgScreenFlipV();
	while (get_pad()) pgWaitV();
	while (1){
		pad=get_pad();
		if (pad) while (get_pad()) pgWaitV();
		if (pad&os9x_btn_positive_code) return 1;
		if (pad&os9x_btn_negative_code) return 0;
	}
}

/////////////////////////////////////////////////
//  InputCodeBox : handle input of a formatted code
//
//   format is a printf like string
//      X => hexadecimal
//      9 => decimal
//      A => alpha uppercase
//      a => alpha lowcase
//
//  example : "%A%a%a%a : %X%X%X%X-%9%9"
/////////////////////////////////////////////////
static char msgCodeBox[2048];
static char newCode[256];
static char newFmt[256];
static char tmpstr[100];

static void ui_format_code_box(char *out, size_t out_size, char *cursor_buf, size_t cursor_size,
                               const char *msg, const char *fmt, const char *code,
                               int sel, int show_cursor, int *out_line) {
	size_t pos = 0, cpos = 0;
	int i = 0, c = 0, j = 0, line = 0;
	int written;

	if (!out || out_size == 0) return;
	if (cursor_buf && cursor_size > 0) cursor_buf[0] = '\0';

	written = snprintf(out, out_size, "%s\n\n", msg ? msg : "");
	if (written > 0) {
		pos = (size_t)written < out_size ? (size_t)written : out_size - 1;
	}
	for (i = 0; out[i]; i++) {
		if (out[i] == '\n') line++;
	}

	i = 0;
	while (fmt && fmt[i]) {
		char ch = fmt[i];
		int is_slot = 0;
		if (c == 0) {
			if (ch == '%') {
				c = 1;
				i++;
				continue;
			}
		} else {
			if (strchr("Aa9X", ch) && code && code[j]) {
				ch = code[j];
				is_slot = 1;
			}
			c = 0;
		}

		if (pos + 1 < out_size) {
			out[pos++] = ch;
		}
		if (cursor_buf && cpos + 1 < cursor_size) {
			cursor_buf[cpos++] = (is_slot && j == sel && show_cursor) ? '^' : ' ';
		}
		if (is_slot) j++;
		i++;
	}
	if (cursor_buf && cursor_size > 0) cursor_buf[cpos] = '\0';
	out[pos] = '\0';
	if (pos + 1 < out_size) {
		snprintf(out + pos, out_size - pos, "\n%s\n", (cursor_buf && cursor_size > 0) ? cursor_buf : "");
	}
	if (out_line) *out_line = line;
}

int InputCodeBox(const char *msg,const char *fmt,char *code) {
	int i,c,j,l;
	int cpt = 0;
	int pad_cnt,old_pad,new_pad;
	int selmax,sel=0;
	if ((!code)||(!msg)||(!fmt)) return -1;
			
	//compute the code length using fmt string
	i=0;j=0;c=0;selmax=0;
	while (fmt[i]) {
		if (c==0) {
			if (fmt[i]=='%') c=1;
		} else if (c==1) {
			if (strchr("Aa9X",fmt[i])) {
				selmax++;
				newFmt[j++]=fmt[i];
			}
			c=0;
		}
		i++;
	}
	//exit if code length is null or if code is shorter than needed

	if ((!selmax)||(strlen(code)!=selmax)) return -2;

	//init the local code value
	strcpy(newCode,code);

	pad_cnt=old_pad=new_pad=0;
	//main loop
	for (;;) {
		cpt++;
		//input scan
		new_pad=0;
	  if (!pad_cnt) {
	   	new_pad=get_pad();
	   	if (new_pad) {
				if (old_pad==new_pad) pad_cnt=2;
				else pad_cnt=4;
			} 
			old_pad=new_pad;
	  }
	  else pad_cnt--;
	  pgWaitV();

		//build the message to display
		ui_format_code_box(msgCodeBox, sizeof(msgCodeBox), tmpstr, sizeof(tmpstr),
		                   msg, fmt, newCode, sel, ((cpt >> 3) & 1), &l);

		//display it
		i = msgBoxLinesRaw(msgCodeBox,l);

		sprintf(msgCodeBox, "%s OK             ", os9x_btn_positive_str);
		mh_printCenter(i, msgCodeBox, TEXT_COLOR_OK);
		sprintf(msgCodeBox,"             %s %s", os9x_btn_negative_str, s9xTYL_msg[CANCEL]);
		mh_printCenter(i,msgCodeBox,TEXT_COLOR_CANCEL);

		pgScreenFlipV();

		//wait for user input & handle it

		if (new_pad&os9x_btn_positive_code) {
			strcpy(code,newCode);
			return 0;
		}
		//code cancelled
		if (new_pad&os9x_btn_negative_code) return 1;
		//move right
		if (new_pad&PSP_CTRL_RIGHT) {
			if (sel<selmax-1) {sel++;os9x_beep1();}
		}
		if (new_pad&PSP_CTRL_LEFT) {
			if (sel>0) {sel--;os9x_beep1();}
		}
		if (new_pad&PSP_CTRL_UP) {
			changeCodeVal(sel,1,newFmt,newCode);
			os9x_beep2();
		}
		if (new_pad&PSP_CTRL_DOWN) {
			changeCodeVal(sel,-1,newFmt,newCode);
			os9x_beep2();
		}
	}
}


void psp_showProgressBar(int pos,int len) {
	int i;
	if (len <= 0) return;
	i=240-100+(len-pos)*230/len;
	if (i>240+100) i=240+100;
	//pgCopyScreen();
	pgFillBox(240-100,186-7,i,186+7,ZIPBOX_COLOR);
	if (i<240+100) pgFillBox(i+1,186-7,240+100,186+7,COLOR_PIXEL_GROUND2);
	pgDrawFrame(240-100-1,186-7-1,240+100+1,186+7+1,ZIPFRAME_COLOR);
	pgScreenFlip();
}
