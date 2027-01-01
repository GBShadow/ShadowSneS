
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <pspctrl.h>
#include <string.h>

#include <string>
#include <algorithm>
#include <vector>

extern "C" {
#include "pg.h"
#define __pspadhoc_lock_only__
#include "pspadhoc.h"
#undef __pspadhoc_lock_only__
}

using namespace std;

extern "C" void sceNetEtherNtostr(const char *, const char *);

#define NUM_ENTRIES 32

static inline int psp_mac_equal(const char *a, const unsigned char *b)
{
	return a && b && memcmp(a, b, 6) == 0;
}

struct PspEntry
{
	char m_Name[256];
	char m_Mac[6];

	PspEntry(const unsigned char *mac, const char *name, int nameLen)
	{
		if (mac)
			memcpy(m_Mac, mac, 6);
		else
			memset(m_Mac, 0, 6);
		if (name && nameLen > 0)
		{
			size_t n = (size_t)nameLen;
			if (n >= sizeof(m_Name))
				n = sizeof(m_Name) - 1;
			memcpy(m_Name, name, n);
			m_Name[n] = '\0';
		}
		else
			m_Name[0] = '\0';
	}
};

typedef	vector<PspEntry> PspList;

class PspSelector
{
private:
	PspList m_PspList;
//	int GetPspList();

	int m_Pos;
	int m_Max;

public:
	void DisplayPspList();
	void ClearPspList();

	int AddPsp(const unsigned char *mac, const char *name, int length);
	int RemPsp(const unsigned char *mac);
	void DownList(void)
	{
		adhocListLock();
		if(m_Pos < m_Max-1)
			m_Pos++;
		adhocListUnlock();
	};
	void UpList(void)
	{
		adhocListLock();
		if(m_Pos > 0)
			m_Pos--;
		adhocListUnlock();
	};

	int GetPsp(unsigned char *mac, char *name);
	PspSelector();
	int m_Quit;
};

PspSelector::PspSelector(void)
{
	m_Pos = 0;	
	m_Max = 0;
	m_Quit = 0;
}

void PspSelector::ClearPspList(void)
{
	adhocListLock();
	m_Pos = 0;
	m_Max = 0;
	m_PspList.clear();
	adhocListUnlock();
}

int PspSelector::AddPsp(const unsigned char *mac, const char *name, int length)
{
	int i;

	// Only want to show up servers
	if(!mac || length == 1)
		return 0;

	adhocListLock();
	for(i=0; i<m_Max; i++)
	{
		// Don't add multiple entries
		if(psp_mac_equal(m_PspList[i].m_Mac, mac))
		{
			adhocListUnlock();
			return 0;
		}
	}

	m_PspList.push_back(PspEntry(mac, name, length));
	m_Max++;
	adhocListUnlock();

	return 1;
}

int PspSelector::RemPsp(const unsigned char *mac)
{
	PspList::iterator iter;

	if (!mac)
		return -1;

	adhocListLock();
	for(iter=m_PspList.begin(); iter != m_PspList.end(); iter++)
	{
		if(psp_mac_equal((*iter).m_Mac, mac))
		{
			m_PspList.erase(iter);

			if(m_Pos > 0)
				m_Pos--;

			m_Max--;
			adhocListUnlock();

			return 0;
		}
	}
	adhocListUnlock();

	return -1;
}

void PspSelector::DisplayPspList()
{
	int i=0;

	char tempStr[20];
	char str[256];
	int col;

	adhocListLock();
	if(m_Max == 0)
	{
		//pspDebugScreenPrintf("Waiting for another PSP to join\n");
		mh_print(0,8,(char*)"Waiting for another PSP to join",0xFFFF);
	}

	for(i=0; i<m_Max; i++)
	{
		if(i == m_Pos)
		{
			//pspDebugScreenSetTextColor(0xFF00);
			col=31<<5;
		}
		else
		{
			//pspDebugScreenSetTextColor(0xFFFF);
			col=0xFFFF;
		}

		// sceNetEtherNtostr writes a NUL-terminated MAC string into tempStr (external PSPSDK symbol).
		// cppcheck-suppress uninitvar
		sceNetEtherNtostr(m_PspList[i].m_Mac, tempStr);

		//pspDebugScreenPrintf("  %s: %s\n", tempStr, m_PspList[i].m_Name);
		snprintf(str, sizeof(str), "  %s: %s\n", tempStr, m_PspList[i].m_Name);
		mh_print(0,8+i*8,(char*)str,col);
	}
	adhocListUnlock();
}

int PspSelector::GetPsp(unsigned char *mac, char *name)
{
	if (!mac || !name)
		return -1;

	adhocListLock();
	if(m_Max == 0 || m_Pos < 0 || m_Pos >= m_Max)
	{
		adhocListUnlock();
		return -1;
	}

	memcpy(mac, m_PspList[m_Pos].m_Mac, 6);
	memcpy(name, m_PspList[m_Pos].m_Name, sizeof(m_PspList[m_Pos].m_Name));
	name[sizeof(m_PspList[m_Pos].m_Name) - 1] = '\0';
	adhocListUnlock();

	return 1;
}

PspSelector pspSel;

extern "C" int AddPsp(const unsigned char *mac, const char *name, int length)
{
	return pspSel.AddPsp(mac, name, length);
}

extern "C" int DelPsp(const unsigned char *mac)
{
	return pspSel.RemPsp(mac);
}

extern "C" void DownList(void)
{
	pspSel.DownList();
}

extern "C" void UpList(void)
{
	pspSel.UpList();
}

extern "C" void DisplayPspList(void)
{
	pspSel.DisplayPspList();
}

extern "C" int GetPspEntry(unsigned char *mac, char *name)
{
	return pspSel.GetPsp(mac, name);
}

extern "C" void ClearPspList(void)
{
	pspSel.ClearPspList();
}
