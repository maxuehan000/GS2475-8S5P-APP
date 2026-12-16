/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : BmsCtrl.h
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/14
  Last Modified :
  Description   : BmsCtrl header file
  Function List :
  History       :
  1.Date        : 2022/9/14
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#ifndef __BMS_CTRL_H__
#define __BMS_CTRL_H__

#include "SystemDefs.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

typedef enum
{
	BMS_MODE_IDLE,      // 空闲模式
	BMS_MODE_DSG,       // 放电模式
	BMS_MODE_CHG,       // 充电模式
	BMS_MODE_SLEEP,     // 休眠模式
	BMS_MODE_SHUTDOWN,  // 掉电模式
	BMS_MODE_NUM
}_BMS_MODE_T;

extern volatile _BMS_MODE_T BmsMode;

typedef enum
{
	EVENT_MODE_NONE,      // 无状态
	EVENT_MODE_INIT,      // 配对状态
	EVENT_MODE_NORMAL,    // 运行模式
	EVENT_MODE_SLEEP,     // 休眠模式
	EVENT_MODE_SHUTDOWN,  // 掉电模式
	EVENT_MODE_NUM
}_EVENT_MODE_T;

 #if(MUL_BAG_ENABLE == 1)
typedef enum
{
	SYSTEM_INVALID = 0,      					// 禁用模式
	SYSTEM_WORK = 1,             				// 工作模式
	SYSTEM_UPDATING = 2,             			// 升级模式
	SYSTEM_FAULT = 3,           				// 故障模式
	SYSTEM_CHARGING = 4,        				// 充电中
	SYSTEM_DISCHARGING = 5,						// 放电中
	SYSTEM_CHARGE_FAIL = 6,						// 充电故障
	SYSTEM_DISCHARGE_FAIL = 7,					// 放电故障
	SYSTEM_FULL_CHARGE = 8,						// 满充
	SYSTEM_CHARGE_IN = 9,						// 充电器接入
	
}_SYS_STATE_T;

typedef enum{
	LOG_NONE = 0,
    LOG_CELL_OV = 0x01,       		// +1  单体过压 0x01
    LOG_CELL_UV,              		// +2  单体欠压 0x02
    LOG_CELL_ERR,         			// +3  电芯采样断线 0x03
    LOG_DISG_OC,      				// +4  放电过流 0x04
    LOG_CHG_OC,      				// +5  充电过流 0x05
    LOG_DISG_SC,             		// +6  短路 0x06
    LOG_DISG_OT, 					// +7  放电过温 0x07
    LOG_CHG_OT,         			// +8  充电过温 0x08
    LOG_CHG_MOT,          			// +9  MOS过温 0x09 -->Mos充电过温
    LOG_DISG_MOT,       			// +10 MOS过温 0x0A -->Mos放电过温
    LOG_Afe_ERR,					// +11 AFE通讯故障 0x0B
	LOG_CAN_ERR,             		// +12 CAN通讯故障 0x0C
	LOG_RTC_ERR,          			// +13 RTC通讯故障 0x0D
 	LOG_EXFLASH_ERR,         		// +14 外部flash故障 0x0E
	LOG_CELL_NTC_ERR,           	// +15 电芯采样NTC开路 0x0F
	LOG_MOS_NTC_ERR,           		// +16 MOS采样NTC开路 0x10
	LOG_FUSE_BURN,          		// +17 FUSE熔断 0x11
    LOG_CHG_ERR,         			// +18 充电器不匹配 0x12
    LOG_MUTI_ERR,          			// +19 并包故障 0x13

}BMS_LOG_EVENT;
#endif

typedef union
{
	volatile uint8_t uc;
	struct 
    {
		volatile uint8_t normal		: 1;	// bit 0
		volatile uint8_t Sleep		: 1;	// bit 1
		volatile uint8_t shutdown	: 1;	// bit 2
		volatile uint8_t factory	: 1;	// bit 3
		
		volatile uint8_t reserved	: 3;	// bit 5~7
	};
} _WORK_STATE_T;
/**
 * @}
 */
extern volatile _WORK_STATE_T WorkState;
extern volatile uint16_t CurrentDuty;
extern volatile uint32_t CurrentRate;      // 当前充电倍率
extern volatile uint8_t EnChgRate;         // 倍率充电使能
extern volatile uint8_t parashutdown;

extern void BmsSetFactoryTest(uint8_t status);
extern uint8_t BmsIsFactoryTest(void);
extern void BmsSetSleep(uint8_t status);
extern uint8_t BmsIsSleep(void);
extern uint8_t BmsIsShutdown(void)
;
extern void BmsSetShutdown(uint8_t status)
;
extern void BmsSetNormal(uint8_t status)
;
extern uint8_t BmsIsNormal(void)
;
extern void BmsSchedule(void);
extern void BmsInit(void);
extern uint8_t BmsGetMode(void);
extern void BmsSetMode(_BMS_MODE_T value);
 #if(MUL_BAG_ENABLE == 1)
extern BMS_LOG_EVENT BmsGetWarnState(void);
extern _SYS_STATE_T BmsGetSystemState(void);
#endif
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __EVENT_STATE_H__ */

