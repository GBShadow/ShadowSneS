#ifndef __pspadhoc_h__
#define __pspadhoc_h__

#ifdef __cplusplus
extern "C" {
#endif

void adhocListLock(void);
void adhocListUnlock(void);

#ifdef __cplusplus
}
#endif

#ifndef __pspadhoc_lock_only__
int adhocLoadDrivers(SceModuleInfo* modInfoPtr);
int adhocSelect(void);
int adhocTerm();
int adhocInit(char *MatchingData);
int adhocSendRecvAck(void *buffer, int length);
int adhocRecvSendAck(void *buffer, unsigned int *length);
int adhocSend(void *buffer, int length);
int adhocRecv(void *buffer, unsigned int *length);
int adhocRecvBlocked(void *buffer, unsigned int *length,int max_retry);
#endif

#endif
