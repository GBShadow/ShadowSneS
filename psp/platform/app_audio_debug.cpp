#include "platform/app_module_common.h"
char* hexFormat(char* buf,void* debug_dump,int size)
{
	int id=0;
	int is=0;
	int col=0;
	char text[]={'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};
	while ( size>0)
	{
		uint8 t=((uint8*)debug_dump)[is++];
		buf[id++]=text[t>>4];
		buf[id++]=text[t & 0xF];
		size--;
			if(col ==0xFF)
			{
				//buf[id++]='\r';
				buf[id++]='\n';
				col=0;
			}
			else
			{
				buf[id++]=' ';
				col++;
			}

	}
	buf[id++]=0;
	return buf;
}
ClipDataFix debug_ClipDataFix;
//int    debug_MainColorCount=0;
//uint8  debug_MainColorLines[256];
//uint16 debug_MainColorLog[256];
//int    debug_FixColorCount;
//uint8  debug_FixColorLines[256];
//uint16 debug_FixColorLog[256];
//int debug_start;
//int debug_end;
//int debug_Line[20]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
//int debug_Value[20]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

void debug_dump(const char* filename)
{
return;
#if 0
    char str [2000];
    FILE * f;
	static int idx=0;
	if(strlen(filename)==0)
		sprintf(str,"%s/APUDump%d.txt",LaunchDir,debug_count);
	else
		sprintf(str,"%s/%s%d.txt",LaunchDir,filename,idx++);

    f = fopen (str, "wb");
#endif

#if 0
	fprintf (f, "*************PPU 0x2100*************\n");
	for(int i=0;i<20;i++)
	{
		fprintf (f, "%d=%X\n",debug_Line[i],debug_Value[i]);
	}
#endif

#if 0
	fprintf (f, "*************FixColor*************\n");
	fprintf (f, "Count=%d\n",debug_FixColorCount);
	//fprintf (f, "Start=%d:End=%d\n",debug_counts[41],debug_counts[42]);

	for(int i=0;i<debug_FixColorCount;i++)
	{
		fprintf(f,"%3d:%3d:%4X\n",i,debug_FixColorLines[i],debug_FixColorLog[i]);
	}
#endif
#if 0
	fprintf (f, "*************Color*************\n");
	fprintf (f, "Count=%d\n",debug_MainColorCount);
	//fprintf (f, "Start=%d:End=%d\n",debug_counts[41],debug_counts[42]);

	for(int i=0;i<debug_MainColorCount;i++)
	{
		fprintf(f,"%3d:%3d:%4X\n",i,debug_MainColorLines[i],debug_MainColorLog[i]);
	}
#endif

#if 0
	extern ClipDataFix debug_ClipDataFix;
	ClipDataFix* pCurrentClipFix=&debug_ClipDataFix;
	fprintf (f, "Start=%d:End=%d\n",debug_start,debug_end);
	for (uint32 bg = 0; bg < 6 ; bg++) {
	for (uint32 g = 0; g < pCurrentClipFix->GroupCount [bg]; g++) {
  		for (uint32 c = 0; c < pCurrentClipFix->Count [bg][g]; c++) {
			fprintf (f, "[%d][%d][%d]=%d,%d,%d,%d\n",c,bg,g,pCurrentClipFix->Left [c][bg][g],pCurrentClipFix->Right [c][bg][g],pCurrentClipFix->Start [bg][g],pCurrentClipFix->End [bg][g]);
		}
	}
	}
#endif

#if 0
	fprintf (f, "*************APU*************\n");
	fprintf (f, "Cycles:%d\n",APUuncached.Cycles);
	fprintf (f, "ShowROM:%d\n",APUuncached.ShowROM);
	fprintf (f, "Flags:%d\n",APUuncached.Flags);
	fprintf (f, "KeyedChannels:%d\n",APUuncached.KeyedChannels);
	fprintf (f, "dummy_for_align:%d\n",APUuncached.dummy_for_align);
	fprintf (f, "OutPorts:%d\n",*(int*)APUuncached.OutPorts);
    fprintf (f, "DSP\n");
	fprintf (f, hexFormat(str,APUuncached.DSP,0x80));
    fprintf (f, "ExtraRAM\n");
	fprintf (f, hexFormat(str,APUuncached.ExtraRAM,60));
	fprintf (f, "Timer:%d,%d,%d\n",APUuncached.Timer[0],APUuncached.Timer[1],APUuncached.Timer[2]);
	fprintf (f, "TimerTarget:%d,%d,%d\n",APUuncached.TimerTarget[0],APUuncached.TimerTarget[1],APUuncached.TimerTarget[2]);
	fprintf (f, "TimerEnabled:%d,%d,%d\n",APUuncached.TimerEnabled[0],APUuncached.TimerEnabled[1],APUuncached.TimerEnabled[2]);
	fprintf (f, "TimerValueWritten:%d,%d,%d\n\n",APUuncached.TimerValueWritten[0],APUuncached.TimerValueWritten[1],APUuncached.TimerValueWritten[2]);

	fprintf (f, "*************SIAPU*************\n");
	fprintf (f, "PC:%d\n",IAPU.PC);
	fprintf (f, "DirectPage:%d\n",IAPU.DirectPage);
	fprintf (f, "APUExecuting:%d\n",IAPU.APUExecuting);
	fprintf (f, "Address:%d\n",IAPU.Address);
	fprintf (f, "WaitAddress1:%d\n",IAPU.WaitAddress1);
	fprintf (f, "WaitCounter:%d\n",IAPU.WaitCounter);
	fprintf (f, "WaitAddress2:%d\n",IAPU.WaitAddress2);
	fprintf (f, "Bit:%d\n",IAPU.Bit);
	fprintf (f, "_Carry:%d\n",IAPU._Carry);
	fprintf (f, "_Zero:%d\n",IAPU._Zero);
	fprintf (f, "_Overflow:%d\n",IAPU._Overflow);
	fprintf (f, "TimerErrorCounter:%d\n",IAPU.TimerErrorCounter);
	fprintf (f, "NextAPUTimerPos:%d\n",IAPU.NextAPUTimerPos);
	fprintf (f, "APUTimerCounter:%d\n",IAPU.APUTimerCounter);
	fprintf (f, "Scanline:%d\n",IAPU.Scanline);
	fprintf (f, "OneCycle:%d\n",IAPU.OneCycle);
	fprintf (f, "TwoCycles:%d\n\n",IAPU.TwoCycles);


	fprintf (f, "*************SAPURegisters*************\n");
	fprintf (f, "P:%d\n",APURegisters.P);
	fprintf (f, "Bit:%d\n",APURegisters.X);
	fprintf (f, "Address:%d\n",APURegisters.S);
	fprintf (f, "_Carry:%d\n",APURegisters.YA);
	fprintf (f, "_Zero:%d\n",APURegisters.PC);


	fprintf (f, "*************UNCashe*******************\n");
	fprintf (f, "apu_cycles_left:%d\n",apu_cycles_left);
	fprintf (f, "apu_glob_cycles:%d\n",*apu_glob_cycles_p);
	fprintf (f, "apu_glob_cycles_Main:%d\n",apu_glob_cycles_Main);
	fprintf (f, "apu_event1_cpt1:%d\n",apu_event1_cpt1);
	fprintf (f, "apu_event2_cpt1:%d\n",apu_event2_cpt1);
	fprintf (f, "apu_event1_cpt2:%d\n",apu_event1_cpt2);
	fprintf (f, "apu_event2_cpt2:%d\n",apu_event2_cpt2);
	fprintf (f, "apu_init_after_load:%d\n",apu_init_after_load);
	fprintf (f, "apu_can_execute:%d\n",apu_can_execute);
	fprintf (f, "apu_ram_write_cpt1:%d\n",apu_ram_write_cpt1);
	fprintf (f, "apu_ram_write_cpt2:%d\n",apu_ram_write_cpt2);
	fprintf (f, "Uncache_APU_Cycles:%d\n",Uncache_APU_Cycles);
	fprintf (f, "Uncache_APU_OutPorts:%d\n",*(int*)Uncache_APU_OutPorts);
	fprintf (f, "IAPU_APUExecuting:%d\n",IAPU_APUExecuting);


	fprintf (f, "*************SoundData*******************\n");
	fprintf (f, "master_volume_left:%d\n",SoundData.master_volume_left);
	fprintf (f, "master_volume_right:%d\n",SoundData.master_volume_right);
	fprintf (f, "echo_volume_left:%d\n",SoundData.echo_volume_left);
	fprintf (f, "echo_volume_right:%d\n",SoundData.echo_volume_right);
	fprintf (f, "echo_enable:%d\n",SoundData.echo_enable);
	fprintf (f, "echo_feedback:%d\n",SoundData.echo_feedback);
	fprintf (f, "echo_ptr:%d\n",SoundData.echo_ptr);
	fprintf (f, "echo_buffer_size:%d\n",SoundData.echo_buffer_size);
	fprintf (f, "echo_write_enabled:%d\n",SoundData.echo_write_enabled);
	fprintf (f, "echo_channel_enable:%d\n",SoundData.echo_channel_enable);
	fprintf (f, "pitch_mod:%d\n",SoundData.pitch_mod);
	fprintf (f, "dummy:%d,%d,%d\n",SoundData.dummy[0],SoundData.dummy[1],SoundData.dummy[2]);
	fprintf (f, "master_volume:%d,%d\n",SoundData.master_volume[0],SoundData.master_volume[1]);
	fprintf (f, "echo_volume:%d,%d\n",SoundData.echo_volume[0],SoundData.echo_volume[1]);
	fprintf (f, "noise_hertz:%d\n",SoundData.noise_hertz);
	fprintf (f, "no_filter:%d\n\n",SoundData.no_filter);
//NUM_CHANNELS
#define o(b)\
	fprintf (f, "state:%d\n",SoundData.channels[b].state);\
	fprintf (f, "type:%d\n",SoundData.channels[b].type);\
	fprintf (f, "volume_left:%d\n",SoundData.channels[b].volume_left);\
	fprintf (f, "volume_right:%d\n",SoundData.channels[b].volume_right);\
	fprintf (f, "hertz:%d\n",SoundData.channels[b].hertz);\
	fprintf (f, "frequency:%d\n",SoundData.channels[b].frequency);\
	fprintf (f, "count:%d\n",SoundData.channels[b].count);\
	fprintf (f, "envx:%d\n",SoundData.channels[b].envx);\
	fprintf (f, "left_vol_level:%d\n",SoundData.channels[b].left_vol_level);\
	fprintf (f, "right_vol_level:%d\n",SoundData.channels[b].right_vol_level);\
	fprintf (f, "envx_target:%d\n",SoundData.channels[b].envx_target);\
	fprintf (f, "sample:%d\n",SoundData.channels[b].sample);\
    fprintf (f, "decoded\n");\
	fprintf (f, hexFormat(str,SoundData.channels[b].decoded,32));\
	fprintf (f, "\nprevious16:%d,%d\n",SoundData.channels[b].previous16[0],SoundData.channels[b].previous16[1]);\
	fprintf (f, "block:%d\n",SoundData.channels[b].block);\
	fprintf (f, "env_error:%d\n",SoundData.channels[b].env_error);\
	fprintf (f, "erate:%d\n",SoundData.channels[b].erate);\
	fprintf (f, "direction:%d\n",SoundData.channels[b].direction);\
	fprintf (f, "attack_rate:%d\n",SoundData.channels[b].attack_rate);\
	fprintf (f, "decay_rate:%d\n",SoundData.channels[b].decay_rate);\
	fprintf (f, "sustain_rate:%d\n",SoundData.channels[b].sustain_rate);\
    fprintf (f, "release_rate:%d\n",SoundData.channels[b].release_rate);\
    fprintf (f, "sustain_level:%d\n",SoundData.channels[b].sustain_level);\
    fprintf (f, "sample_number:%d\n",SoundData.channels[b].sample_number);\
    fprintf (f, "last_block:%d\n",SoundData.channels[b].last_block);\
    fprintf (f, "needs_decode:%d\n",SoundData.channels[b].needs_decode);\
    fprintf (f, "block_pointer:%d\n",SoundData.channels[b].block_pointer);\
    fprintf (f, "sample_pointer:%d\n",SoundData.channels[b].sample_pointer);\
    fprintf (f, "echo_buf_ptr:%d\n",SoundData.channels[b].echo_buf_ptr);\
    fprintf (f, "mode:%d\n",SoundData.channels[b].mode);\
    fprintf (f, "envxx:%d\n",SoundData.channels[b].envxx);\
    fprintf (f, "next_sample:%d\n",SoundData.channels[b].next_sample);\
    fprintf (f, "interpolate:%d\n",SoundData.channels[b].interpolate);\
    fprintf (f, "previous:%d,%d\n",SoundData.channels[b].previous[0],SoundData.channels[b].previous[1]);\
    fprintf (f, "next_sample:%d\n",SoundData.channels[b].next_sample);\
    fprintf (f, "dummy:%d,%d,%d,%d,%d,%d,%d,%d\n",SoundData.channels[b].dummy[0],SoundData.channels[b].dummy[1],SoundData.channels[b].dummy[2],SoundData.channels[b].dummy[3],SoundData.channels[b].dummy[4],SoundData.channels[b].dummy[5],SoundData.channels[b].dummy[6],SoundData.channels[b].dummy[7]);\
    fprintf (f, "loop:%d\n\n",SoundData.channels[b].loop);

	o(0);o(1);o(2);o(3);o(4);o(5);o(6);o(7);
#undef o
#endif
#if 0
	fclose(f);
#endif
}
////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
