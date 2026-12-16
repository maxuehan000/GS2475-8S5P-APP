/******************************************************************************

                  版权所有 (C), 2001-2016, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : key.h
  版 本 号   : 初稿
  作    者   : HuangBingQuan
  生成日期   : 2017年1月6日 星期五
  最近修改   :
  功能描述   : 按键识别H头文件
  函数列表   :
  修改历史   :
  1.日    期   : 2017年1月6日 星期五
    作    者   : HuangBingQuan
    修改内容   : 创建文件

******************************************************************************/
#ifndef __KEY__H__
#define __KEY__H__

#include "SystemDefs.h"

typedef enum
{
	KEY_NONE,		// 0	no
	KEY_MILD,		// 1	轻触 < 3S
	KEY_SHORT,		// 2	短按 3~6S
	KEY_LONG,		// 3	长按 >6S
	KEY_NUM
} _KEY_PADS_T;

#if(MUL_BAG_ENABLE == 1)
#define DET_IN_VOL_MAX						3475		// 在位信号2.8V
#define DET_IN_VOL_MID						1613		// 在位信号1.3V
#define DET_IN_VOL_MIN						496			// 在位信号0.4V

#define DET_IN_TEST_VOL_MIN				2730			// 在位信号2.2V
#define DET_ON_DELAY			(80/TIMEBASE_LOOP)		/* 按键按下检测时长: 80ms */
#define DET_OFF_DELAY			(800/TIMEBASE_LOOP)	/* 按键按下检测时长: 800ms */ 
#endif

extern void KeyInit(void);

extern uint8_t McuIDScan(void);
extern  uint8_t KeyScan(void);
extern uint8_t ChgrInCheckSwitch(void);
extern uint8_t RxInCheckSwitch(void);

extern uint8_t GetMcuID(void);
#if(MUL_BAG_ENABLE == 1)
extern u8 Bat_DetId_ByCAN;
extern void DetCheck(void);
extern uint8_t  GetDetId(void);
#endif
void Update_4LEDs(uint8_t soc); 

#endif
