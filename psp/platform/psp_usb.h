#ifndef PSP_USB_H_
#define PSP_USB_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifndef FW3X
void loadUSBdrivers(void);
int  initUSBdrivers(void);
int  endUSBdrivers(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* PSP_USB_H_ */
