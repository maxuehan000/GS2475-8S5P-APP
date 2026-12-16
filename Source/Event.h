/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : Event.h
  Version       : Initial Draft
  Author        : 2615E
  Created       : 2023/3/18
  Last Modified :
  Description   : 
  Function List :
  History       :
  1.Date        : 2023/3/18
    Author      : 2615E
    Modification: Created file

*******************************************************************************/


#ifndef __EVENT__H__
#define __EVENT__H__
typedef union
{
	volatile uint8_t uc;
	struct 
    {
		volatile uint8_t master		: 1;	// bit 0     // 主包在线
		volatile uint8_t host		: 1;	// bit 1		// 主控在线
		volatile uint8_t reserved	: 6;	// bit 5~7
	};
} _ONLINE_STATE_T;
extern _ONLINE_STATE_T OnlineState;

extern void EventManage(void);
extern void HostOnlineSet(uint8_t val);
extern uint8_t HostIsOnline(void);
extern void MasterOnlineSet(uint8_t val);
extern uint8_t MasterIsOnline(void);
extern void KeyWakeFalg(void);
extern void EventNormal(void);

#endif


/************************ (C) Blueway Electronics Co. *****END OF FILE*********/


