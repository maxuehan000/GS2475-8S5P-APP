/**
 * Copyright (C) 2024 HuiZhou Blueway Electronics CO.,LTD.
 * All rights reserved
 *
 * @file   AfeFunctional.h
 * @brief  AfeFunctional.c header file
 * @author Rock Shi
 * @date   2025/10/14
 * History       :
 * 1.Date        : 2025/10/14
 *   Author      : Rock Shi
 *   Modification: Created file
 */


#ifndef __AFEFUNCTIONAL_H__
#define __AFEFUNCTIONAL_H__


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */



#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"

#include "kc61304h.h"
#include "DataFlash.h"

typedef enum
{
    OFF_DSG_CHG = 0,
	ON_DSG,
	ON_CHG,
	ON_DSG_CHG,
    OFF_LOAD_CHECK,
    ON_LOAD_CHECK = 5,
    OFF_CHG,
    OFF_DSG
} E_MOS_Contrl_T;


typedef union
{
    uint16_t Byte1;
    struct
    {
        uint16_t OV_FLAG				:1;	/* 电芯过充被确认        		*/
        uint16_t UV_FLAG				:1; /* 真实的电芯过放被确认  		*/
        uint16_t OCD1_FLAG				:1; /* 放电过流1被确认   	 		*/
        uint16_t OCD2_FLAG				:1; /* 放电过流2被确认    	 		*/
        uint16_t SCD_FLAG				:1; /* 放电短路确认         		*/
        uint16_t OCC1_FLAG				:1; /* 充电过流1被确认      		*/
        uint16_t TS0_OTD_FLAG			:1; /* NTC TS0_OTD 		*/
        uint16_t TS0_OTC_FLAG			:1; /* NTC TS0_OTC 		*/
        	
        uint16_t TS0_UTC_FLAG			:1; /* NTC TS0_UTD 		*/
        uint16_t TS0_UTD_FLAG			:1; /* NTC TS0_OTC 		*/
        uint16_t OHT_FLAG				:1; /* 内部过热时(大约145度) 		*/
        uint16_t LDON_FLAG				:1; /* 负载插入被检出       		*/
        uint16_t LDOFF_FLAG				:1; /* 负载移除被检出          		*/
        uint16_t CHGRIN_FLAG			:1; /* 充电器插入被检出        		*/
        uint16_t CHGROFF_FLAG			:1; /* 充电器移除被检出      		*/
        uint16_t PORN_FLAG				:1; /* 上电复位时置1, Mcu写1会清0 	*/
    }Bit;
} AfeStatus_T;
MainDef AfeStatus_T AfeStatus;

MainDef volatile _SYSTEM_DATA_T SystemData;      // 生产信息
#define AfeFetForceClose()		while(KC_STATUS_OK != AfeSetMosfet(0));

extern t_KC61304H_CHIP qcgChip;

extern void AfeGetQuickScan(void);
extern void AfeInit(void);
extern void AfeSchedule(void);
extern uint8_t AfeSetMosfet(uint8_t status);
extern uint8_t AfeSetPowerMode(uint8_t mode);
extern uint8_t AfeSetPdsgTimeout(uint16_t ms);
extern uint8_t AfeChipStatusGet(void);
extern void AfeChipStatusReset(void);
extern uint8_t MosStatusFlush(void);

#if 0
extern uint8_t AfeGetLoadOffStatus(void);
extern uint8_t AfeGetLoadOnStatus(void);
extern uint8_t AfeGetOCC1Flag(void);
extern uint8_t AfeGetSCDFlag(void);
extern uint8_t AfeGetOCD2Flag(void);
extern uint8_t AfeGetOCD1Flag(void);
extern uint8_t AfeGetUTDFlag(void);
extern uint8_t AfeGetUTCFlag(void);
extern uint8_t AfeGetOTCFlag(void);
extern uint8_t AfeGetOTDFlag(void);
extern uint8_t AfeGetUVFlag(void);
extern uint8_t AfeGetOVFlag(void);
extern uint8_t AfeClearOCC1Flag(void);
extern uint8_t AfeClearSCDFlag(void);
extern uint8_t AfeClearOCD2Flag(void);
extern uint8_t AfeClearOCD1Flag(void);
extern uint8_t AfeClearUTDFlag(void);
extern uint8_t AfeClearUTCFlag(void);
extern uint8_t AfeClearOTCFlag(void);
extern uint8_t AfeClearOTDFlag(void);
extern uint8_t AfeClearUVFlag(void);
extern uint8_t AfeClearOVFlag(void);
#endif

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __AFEFUNCTIONAL_H__ */
