#ifndef __SW_CAN_PROTOCOL_H__
#define __SW_CAN_PROTOCOL_H__


//#include "McuHal_N32L40X.h"
#include "SystemDefs.h"

#define SW_CAN_DEV				CAN

MainDef volatile u8 TimerSwCanFlag;
MainDef volatile u8 GwCanLifeTime;
extern CanRxMessage SwCanRxMsgNow;

extern void SwCanInit(void);
extern void SwCanCtrl(void);
extern void SwCanTimeBaseCallBack(void);
extern uint16_t CheckSum_CheckMemory(uint32_t checkAddr, uint32_t length);
extern void SwCanTransmitProcess(void);
extern void SwCanReceiveProcess(void);
#ifdef EX_FLASH_OTA_FUNC
extern u16 CheckSum_CheckMemory_Y(u32 length);
#endif
#endif
