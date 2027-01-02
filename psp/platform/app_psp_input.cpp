#include "platform/app_module_common.h"
#include "core/input_autofire.h"
extern int os9x_autofire_preset;
void update_pad(){
	SceCtrlData	ctl;
	int i,j;
	//sceCtrlReadBufferPositive( &ctl, 1 );
	sceCtrlPeekBufferPositive( &ctl, 1 );

	if (!os9x_inputs_analog) {
		if (ctl.Ly >= 0xD0) ctl.Buttons|=PSP_CTRL_DOWN;  // DOWN
  	if (ctl.Ly <= 0x30) ctl.Buttons|=PSP_CTRL_UP;    // UP
  	if (ctl.Lx <= 0x30) ctl.Buttons|=PSP_CTRL_LEFT;  // LEFT
  	if (ctl.Lx >= 0xD0) ctl.Buttons|=PSP_CTRL_RIGHT; // RIGHT
	}

	os9x_padvalue=ctl.Buttons;
	os9x_padvalue_ax=ctl.Lx;
	os9x_padvalue_ay=ctl.Ly;



	os9x_oldsnespad=os9x_snespad;
	if (os9x_netplay) {
		for (i=0;i<5;i++) {
			for (j=0;j<NET_DELAY-1;j++) {
				os9x_netsnespad[j][i]=os9x_netsnespad[j+1][i];
				os9x_netcrc32[j][i]=os9x_netcrc32[j+1][i];
			}
		}
	}

	os9x_snespad=0;
	os9x_specialaction=0;

#ifndef HOME_HOOK
	if ((os9x_inputs[PSP_TL_TR])&&(os9x_padvalue & PSP_CTRL_LTRIGGER)&&(os9x_padvalue & PSP_CTRL_RTRIGGER)) {
		os9x_snespad|=os9x_inputs[PSP_TL_TR];
		os9x_padvalue&=~(PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER);
	}
#endif
	if ((os9x_inputs[PSP_TL_START])&&(os9x_padvalue & PSP_CTRL_LTRIGGER)&&(os9x_padvalue & PSP_CTRL_START)) {
		os9x_snespad|=os9x_inputs[PSP_TL_START];
		os9x_padvalue&=~(PSP_CTRL_LTRIGGER|PSP_CTRL_START);
	}
	if ((os9x_inputs[PSP_TR_START])&&(os9x_padvalue & PSP_CTRL_RTRIGGER)&&(os9x_padvalue & PSP_CTRL_START)) {
		os9x_snespad|=os9x_inputs[PSP_TR_START];
		os9x_padvalue&=~(PSP_CTRL_RTRIGGER|PSP_CTRL_START);
	}
	if ((os9x_inputs[PSP_TL_SELECT])&&(os9x_padvalue & PSP_CTRL_LTRIGGER)&&(os9x_padvalue & PSP_CTRL_SELECT)) {
		os9x_snespad|=os9x_inputs[PSP_TL_SELECT];
		os9x_padvalue&=~(PSP_CTRL_LTRIGGER|PSP_CTRL_SELECT);
	}
	if ((os9x_inputs[PSP_TR_SELECT])&&(os9x_padvalue & PSP_CTRL_RTRIGGER)&&(os9x_padvalue & PSP_CTRL_SELECT)) {
		os9x_snespad|=os9x_inputs[PSP_TR_SELECT];
		os9x_padvalue&=~(PSP_CTRL_RTRIGGER|PSP_CTRL_SELECT);
	}
	if ((os9x_inputs[PSP_SELECT_START])&&(os9x_padvalue & PSP_CTRL_SELECT)&&(os9x_padvalue & PSP_CTRL_START)) {
		os9x_snespad|=os9x_inputs[PSP_SELECT_START];
		os9x_padvalue&=~(PSP_CTRL_SELECT|PSP_CTRL_START);
	}

	if (os9x_padvalue & PSP_CTRL_UP) os9x_snespad|=os9x_inputs[PSP_UP];
	if (os9x_padvalue & PSP_CTRL_DOWN) os9x_snespad|=os9x_inputs[PSP_DOWN];
	if (os9x_padvalue & PSP_CTRL_LEFT) os9x_snespad|=os9x_inputs[PSP_LEFT];
	if (os9x_padvalue & PSP_CTRL_RIGHT) os9x_snespad|=os9x_inputs[PSP_RIGHT];

	if (os9x_inputs_analog) {
		if (os9x_padvalue_ay<0x30) os9x_snespad|=os9x_inputs[PSP_AUP];
		if (os9x_padvalue_ay>0xA0) os9x_snespad|=os9x_inputs[PSP_ADOWN];
		if (os9x_padvalue_ax<0x30) os9x_snespad|=os9x_inputs[PSP_ALEFT];
		if (os9x_padvalue_ax>0xA0) os9x_snespad|=os9x_inputs[PSP_ARIGHT];
	}

	if (os9x_padvalue & PSP_CTRL_CIRCLE) os9x_snespad|=os9x_inputs[PSP_CIRCLE];
	if (os9x_padvalue & PSP_CTRL_CROSS) os9x_snespad|=os9x_inputs[PSP_CROSS];
	if (os9x_padvalue & PSP_CTRL_SQUARE) os9x_snespad|=os9x_inputs[PSP_SQUARE];
	if (os9x_padvalue & PSP_CTRL_TRIANGLE) os9x_snespad|=os9x_inputs[PSP_TRIANGLE];

	if (os9x_padvalue & PSP_CTRL_START) os9x_snespad|=os9x_inputs[PSP_START];
	if (os9x_padvalue & PSP_CTRL_SELECT) os9x_snespad|=os9x_inputs[PSP_SELECT];
	if (os9x_padvalue & PSP_CTRL_LTRIGGER) os9x_snespad|=os9x_inputs[PSP_TL];
	if (os9x_padvalue & PSP_CTRL_RTRIGGER) os9x_snespad|=os9x_inputs[PSP_TR];
	//if (os9x_padvalue & PSP_CTRL_NOTE) os9x_snespad|=os9x_inputs[PSP_NOTE];


	os9x_specialaction=os9x_snespad&0xFFFF0000;
	os9x_snespad&=0xFFFF;
	if (os9x_autofire_preset > 0) {
		static unsigned int autofire_tick = 0;
		unsigned int mask = input_autofire_mask_from_preset(os9x_autofire_preset);
		os9x_snespad = (int)input_autofire_apply((unsigned int)os9x_snespad, mask, autofire_tick++, 6u);
	}

	// NET STUFF HERE
	//  Standard PACKET is 8 bytes.
	//  Offset   What
	//  0        1 byte : command
	//  cmd = 0
	//  1				 frame number & 255.
	//	2        2*3 bytes : snes pad frame-3,snes pad frame-2,snes pad frame-1
	//
	//  cmd = 1  resync. If sent by client, ask server to do a resync
	//						  		 If sent by server, the savestate follows.
	//
	//  cmd = 2 => going to menu => pause
	//  cmd = 3 => unpause => load state
	//

	if (os9x_netplay) {
#ifdef USE_ADHOC
		char str[16];

		os9x_netcrc32[NET_DELAY-1][os9x_netpadindex]=caCRC32((const uint8_t*)&Registers,(uint32_t)sizeof(SRegisters),0xFFFFFFFFu)&0xFFFF;
		os9x_netsnespad[NET_DELAY-1][os9x_netpadindex]=os9x_snespad;

		if(os9x_conId==1) { //server
			unsigned int length;
			int ret;

			if (os9x_padfirstcall) { //first call, initiate with ingame packet

				//frame counter ok, send pad data
				pkt_send[0]=0;
				pkt_send[1]=os9x_updatepadFrame&0xFF;
				for (j=0;j<NET_DELAY-1;j++) {
					pkt_send[2+j*4]=(os9x_netsnespad[j+1][os9x_netpadindex]>>8)&0xFF;
					pkt_send[3+j*4]=os9x_netsnespad[j+1][os9x_netpadindex]&0xFF;
					pkt_send[4+j*4]=(os9x_netcrc32[j+1][os9x_netpadindex]>>8)&0xFF;
					pkt_send[5+j*4]=os9x_netcrc32[j+1][os9x_netpadindex]&0xFF;
				}

				adhocSend(pkt_send, NET_PKT_LEN);
				os9x_padfirstcall=0;
			} else { //not first call

				//1st - receive a packet
				length=NET_PKT_LEN;
				if ((ret=adhocRecvBlocked(pkt_recv, &length,RECV_MAX_RETRY))<=0) {
					//pb while receiving data
					//sprintf(str,"Lost connection! %d",ret);
					//msgBoxLines(str,60);
					//os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
					os9x_netsynclost+=NET_SYNCLOST_TS;
				} else if (length==NET_PKT_LEN) {
					//2nd - received a packet, now act accordingly
					switch (pkt_recv[0]) {
						case 0: //ingame, check frame counter
							if (pkt_recv[1]!=(os9x_oldframe&0xFF))								{
								//lost sync, ask for a reset
								//char st[64];sprintf(st,"s lost sync : %d / %d",pkt_recv[1],os9x_oldframe&0xFF);
								//msgBoxLines(st,10);
								os9x_netsynclost++;
							} else {
								//frame counter ok, get pad data
									//os9x_netsnespad[1][1]=(((int)pkt_recv[2])<<8)|pkt_recv[3];
									//os9x_netsnespad[0][1]=(((int)pkt_recv[4])<<8)|pkt_recv[5];
								for (j=0;j<NET_DELAY-1;j++) {
									os9x_netsnespad[j][1]=(((int)pkt_recv[2+j*4])<<8)|pkt_recv[3+j*4];
									os9x_netcrc32[j][1]=(((int)pkt_recv[4+j*4])<<8)|pkt_recv[5+j*4];
								}

								//compare crc32
								//only 2 players right now
								if (os9x_netcrc32[0][0]!=os9x_netcrc32[0][1]) {os9x_netsynclost++;}
								else os9x_netsynclost=0;

								pkt_send[0]=0;
								pkt_send[1]=os9x_updatepadFrame&0xFF;

								//pkt_send[2]=(os9x_netsnespad[2][os9x_netpadindex]>>8)&0xFF;pkt_send[3]=os9x_netsnespad[2][os9x_netpadindex]&0xFF;
								//pkt_send[4]=(os9x_netsnespad[1][os9x_netpadindex]>>8)&0xFF;pkt_send[5]=os9x_netsnespad[1][os9x_netpadindex]&0xFF;
								for (j=0;j<NET_DELAY-1;j++) {
									pkt_send[2+j*4]=(os9x_netsnespad[j+1][os9x_netpadindex]>>8)&0xFF;
									pkt_send[3+j*4]=os9x_netsnespad[j+1][os9x_netpadindex]&0xFF;
									pkt_send[4+j*4]=(os9x_netcrc32[j+1][os9x_netpadindex]>>8)&0xFF;
									pkt_send[5+j*4]=os9x_netcrc32[j+1][os9x_netpadindex]&0xFF;
								}

								adhocSend(pkt_send, NET_PKT_LEN);
							}
							break;
						case 1: //ask for a resync
							net_waitpause_state(0);
							break;
						case 2: { //ask for a pause
							net_waitpause_state(1);
							net_receive_settings();
							break;
						}
						case 3:
							os9x_netsynclost=NET_SYNCLOST_TS; //ask for a reset
							break;
						default: //unknown command, probably something went wrong in network link
							{
								char str[64];
								sprintf(str, s9xTYL_msg[ADHOC_UNKNOWNCOMMAND], pkt_recv[0]);
								msgBoxLines(str, 60);
								//os9x_netplay=0;
								//os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
							}
					}
				}
				//handle here special stuff : reset, resync, ....
				if (os9x_netplay) {//if connection still available
					if (os9x_netsynclost>=NET_SYNCLOST_TS) {
						msgBoxLines(s9xTYL_msg[ADHOC_SYNCLOST_SERVER], 20);
						net_flush_net(1);
						before_pause();
						set_cpu_clock();
						net_send_state();
						after_pause();
					}
				}
			}
		}	else { //client
			unsigned int length;
			int ret;

			if (os9x_padfirstcall) { //first call, initiate with ingame packet

				//frame counter ok, send pad data
				pkt_send[0]=0;
				pkt_send[1]=os9x_updatepadFrame&0xFF;
				//pkt_send[2]=(os9x_netsnespad[2][os9x_netpadindex]>>8)&0xFF;pkt_send[3]=os9x_netsnespad[2][os9x_netpadindex]&0xFF;
				//pkt_send[4]=(os9x_netsnespad[1][os9x_netpadindex]>>8)&0xFF;pkt_send[5]=os9x_netsnespad[1][os9x_netpadindex]&0xFF;
				for (j=0;j<NET_DELAY-1;j++) {
					pkt_send[2+j*4]=(os9x_netsnespad[j+1][os9x_netpadindex]>>8)&0xFF;
					pkt_send[3+j*4]=os9x_netsnespad[j+1][os9x_netpadindex]&0xFF;
					pkt_send[4+j*4]=(os9x_netcrc32[j+1][os9x_netpadindex]>>8)&0xFF;
					pkt_send[5+j*4]=os9x_netcrc32[j+1][os9x_netpadindex]&0xFF;
				}

				adhocSend(pkt_send, NET_PKT_LEN);
				os9x_padfirstcall=0;
			} else {//not first call
				//1st - receive a packet

				length=NET_PKT_LEN;
				if ((ret=adhocRecvBlocked(pkt_recv, &length,RECV_MAX_RETRY))<=0) {
					//pb while receiving data
					//sprintf(str,"Lost connection! %d",ret);
					//msgBoxLines(str,60);
					//os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
					os9x_netsynclost+=NET_SYNCLOST_TS;
				} else if (length==NET_PKT_LEN) {
					//2nd - received a packet, now act accordingly

					switch (pkt_recv[0]) {
						case 0: //ingame, check frame counter
							if ((pkt_recv[1])!=(os9x_oldframe&0xFF)) {
								//lost sync, ask for a reset
								//char st[64];sprintf(st,"c lost sync : %d / %d",pkt_recv[1],os9x_oldframe&0xFF);
								//msgBoxLines(st,10);
								os9x_netsynclost++;
							} else {
								//frame counter ok, send pad data
								//frame counter ok, send pad data
								//os9x_netsnespad[1][0]=(((int)pkt_recv[2])<<8)|pkt_recv[3];
								//os9x_netsnespad[0][0]=(((int)pkt_recv[4])<<8)|pkt_recv[5];
								for (j=0;j<NET_DELAY-1;j++) {
									os9x_netsnespad[j][0]=(((int)pkt_recv[2+j*4])<<8)|pkt_recv[3+j*4];
									os9x_netcrc32[j][0]=(((int)pkt_recv[4+j*4])<<8)|pkt_recv[5+j*4];
								}

								//compare crc32
								//only 2 players right now
								if (os9x_netcrc32[0][0]!=os9x_netcrc32[0][1]) {os9x_netsynclost++;}
								else os9x_netsynclost=0;

								pkt_send[0]=0;
								pkt_send[1]=os9x_updatepadFrame&0xFF;
								//pkt_send[2]=(os9x_netsnespad[2][os9x_netpadindex]>>8)&0xFF;pkt_send[3]=os9x_netsnespad[2][os9x_netpadindex]&0xFF;
								//pkt_send[4]=(os9x_netsnespad[1][os9x_netpadindex]>>8)&0xFF;pkt_send[5]=os9x_netsnespad[1][os9x_netpadindex]&0xFF;
								for (j=0;j<NET_DELAY-1;j++) {
									pkt_send[2+j*4]=(os9x_netsnespad[j+1][os9x_netpadindex]>>8)&0xFF;
									pkt_send[3+j*4]=os9x_netsnespad[j+1][os9x_netpadindex]&0xFF;
									pkt_send[4+j*4]=(os9x_netcrc32[j+1][os9x_netpadindex]>>8)&0xFF;
									pkt_send[5+j*4]=os9x_netcrc32[j+1][os9x_netpadindex]&0xFF;
								}

								adhocSend(pkt_send,NET_PKT_LEN);
							}
							break;
						case 1: //received a resync
							net_waitpause_state(0);
							break;
						case 2: //ask for a pause
							net_waitpause_state(1);
							net_receive_settings();
							break;
						default: //unknown command, probably something went wrong in network link
							{
								char str[64];
								sprintf(str, s9xTYL_msg[ADHOC_UNKNOWNCOMMAND], pkt_recv[0]);
								msgBoxLines(str, 60);
								//os9x_netplay=0;
								//os9x_netplay=0;adhocTerm();os9x_adhoc_active=0;
							}
					}
				}
				//handle here special stuff : reset, resync, ....
				if (os9x_netplay) {//if connection still available
					if (os9x_netsynclost>=NET_SYNCLOST_TS) {
						msgBoxLines(s9xTYL_msg[ADHOC_SYNCLOST_CLIENT], 20);
						pkt_send[0]=3;
						adhocSend(pkt_send,NET_PKT_LEN);
					}
				}
			}
		}
#endif
	}

	os9x_oldframe=os9x_updatepadFrame;
}

////////////////////////////////////////////////////////////////////////////////////////
// set psp cpu clock
////////////////////////////////////////////////////////////////////////////////////////
extern "C" void set_cpu_clock(){
#ifndef ME_SOUND
		switch (os9x_cpuclock){
			case 266:scePowerSetClockFrequency(266,266,133);break;
			case 300:scePowerSetClockFrequency(300,300,150);break;
			case 333:scePowerSetClockFrequency(333,333,166);break;
			default :scePowerSetClockFrequency(222,222,111);
		}
#else
		//void PowerSetClockFrequency(int clock);
		//PowerSetClockFrequency(os9x_cpuclock);

#endif
}


extern "C" {

////////////////////////////////////////////////////////////////////////////////////////
// debug print
////////////////////////////////////////////////////////////////////////////////////////
void debug_log( const char* message ){
#ifndef RELEASE
	static int	sy = 1;

	pgPrintAllBG( SNES_WIDTH / 8, sy, 0xffff, message );
	sy++;

	if ( sy >= CMAX_Y ){
		int 	x, y;
		uint16*	dest;

		dest = (uint16*)pgGetVramAddr( SNES_WIDTH, 0 );

		for ( y = 0; y < SCREEN_HEIGHT; y++ ){
			for ( x = 0; x < (SCREEN_WIDTH - SNES_WIDTH); x++ ){
				*dest++ = 0;
			}
			dest += (512 - (SCREEN_WIDTH - SNES_WIDTH));
		}
		sy = 1;
	}
#endif // RELEASE
}

void debug_int( const char* message, int value ){
	strcpy( String, message );
	format_int( &String[strlen( String )], value );

	debug_log( String );
}
////////////////////////////////////////////////////////////////////////////////////////
// debug print hex value
////////////////////////////////////////////////////////////////////////////////////////

};

//
// C++ Language
//

const char *S9xGetDirectory()
{
	return ".";
}

////////////////////////////////////////////////////////////////////////////////////////
// SRAM autosaver
////////////////////////////////////////////////////////////////////////////////////////
void S9xAutoSaveSRAM() {
	if (os9x_autosavesram&& (!os9x_lowbat)) Memory.SaveSRAM ((char*)S9xGetSaveFilename(".SRM"));
}
