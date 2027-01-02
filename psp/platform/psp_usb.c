#include "psp_usb.h"

#ifndef FW3X

#include <pspkernel.h>
#include <pspusb.h>
#include <pspusbstor.h>
#include <string.h>
#include <stdio.h>

#include "psp.h"

extern char str_tmp[];
extern const char **s9xTYL_msg;

/* Helper function to make things easier. */
static int LoadStartModule(char *path) {
	u32 loadResult;
	u32 startResult;
	int status;

	loadResult = sceKernelLoadModule(path, 0, NULL);
	if (loadResult & 0x80000000)
		return -1;
	startResult = sceKernelStartModule(loadResult, 0, NULL, &status, NULL);
	if (loadResult != startResult)
		return -2;
	return 0;
}

void loadUSBdrivers(void) {
	/* Start necessary drivers. */
	LoadStartModule("flash0:/kd/semawm.prx");
	LoadStartModule("flash0:/kd/usbstor.prx");
	LoadStartModule("flash0:/kd/usbstormgr.prx");
	LoadStartModule("flash0:/kd/usbstorms.prx");
	LoadStartModule("flash0:/kd/usbstorboot.prx");
}

int initUSBdrivers(void) {
	/* Connect USB. */
	uint32 state = sceUsbGetState();
	int retVal;

	if (state & PSP_USB_ACTIVATED)
		return 0;

	retVal = sceUsbStart(PSP_USBBUS_DRIVERNAME, 0, 0);
	if (retVal != 0) {
		sprintf(str_tmp, s9xTYL_msg[ERR_USB_STARTING_USBBUS], retVal);
		msgBoxLines(str_tmp, 60);
		return -1;
	}

	retVal = sceUsbStart(PSP_USBSTOR_DRIVERNAME, 0, 0);
	if (retVal != 0) {
		sprintf(str_tmp, s9xTYL_msg[ERR_USB_STARTING_USBMASS], retVal);
		msgBoxLines(str_tmp, 60);
		return -2;
	}

	retVal = sceUsbstorBootSetCapacity(0x800000);
	if (retVal != 0) {
		sprintf(str_tmp, s9xTYL_msg[ERR_USB_SETTING_CAPACITY], retVal);
		msgBoxLines(str_tmp, 60);
		return -3;
	}

	retVal = sceUsbActivate(0x1C8);
	if (retVal)
		return -4;

	return 0;
}

int endUSBdrivers(void) {
	uint32 state = sceUsbGetState();
	if (state & PSP_USB_ACTIVATED) {
		sceUsbDeactivate(0x1C8);
		sceUsbStop(PSP_USBSTOR_DRIVERNAME, 0, NULL);
		sceUsbStop(PSP_USBBUS_DRIVERNAME, 0, NULL);
	}
	return 0;
}

#endif /* FW3X */
