/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : UartLcdCom.h
  Version       : Initial Draft
  Author        : 2615E
  Created       : 2023/2/18
  Last Modified :
  Description   : 电池包485通讯接口
  Function List :
  History       :
  1.Date        : 2023/2/18
    Author      : 2615E
    Modification: Created file

*******************************************************************************/

#ifndef __DATALOG_H__
#define __DATALOG_H__


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


#if defined ( __CC_ARM )
#pragma pack(4)
#endif
typedef struct
{
    volatile uint32_t id;
    volatile uint16_t eFlashLogNum;     // 外挂flash存储异常问题数量
    volatile uint16_t checksum;
}_EFLASH_INDEX_T;


/*******************************************************************************/
/* 外挂flash存储信息 132-byte < 256-byte */
typedef struct
{
    volatile uint32_t id;
	volatile uint16_t LogNum;
	//volatile uint16_t SW_VER;
	volatile uint16_t DataLog_Cause;
    volatile _RTC_TIME_T rtcTime;
    volatile _BMS_STATE_INFO_T batStatus;
	volatile uint16_t Vol[CELL_NUM];//[CELL_NUM-1]; 			/* 电芯电压 */	
	volatile uint16_t CellNtcK[PACK_NTC_NUM]; 		// CELL NTC检测值(单位:0.1K) 
	volatile uint16_t MosNtcK[3];//[MOS_NTC_NUM];			// MOS NTC检测值(单位:0.1K) 
	volatile uint16_t PcbNtcK[4];
	volatile uint16_t BalState;
	volatile uint32_t VolTotal;						/* 电芯总压 */
	volatile uint32_t VolPack;
	volatile uint32_t DisCurAvg;                      // 放电电流值
	volatile uint32_t ChgCurAvg;                      // 充电电流值
    volatile uint16_t MaxCellVolt;
	volatile uint16_t MinCellVolt;
	volatile uint16_t MaxCellNtcK;
	volatile uint16_t MinCellNtcK;
	volatile uint16_t SOCS;
	volatile uint16_t SOH;
	volatile uint32_t BatCycle;	
	//volatile uint16_t SOCA;
	//volatile uint16_t LmtChgCur;
	//volatile uint16_t LmtChgVolt;
	//volatile uint16_t LmtDisCur;
	volatile uint32_t BatActualCap;
	volatile uint32_t BatRemainCap;
	volatile uint16_t BmsMode;
	//volatile uint16_t BmsMode1;    
    volatile uint16_t reseave1;
    volatile uint16_t reseave2;
	//volatile uint16_t reseave3;
	//volatile uint16_t reseave4;
    volatile uint16_t checksum;						/*一定放在最后面,用于校验码 */
} _EFLASH_INFO_T;

#if defined ( __CC_ARM )
#pragma pack()
#endif

extern _EFLASH_INFO_T EflashInfo;
extern _EFLASH_INDEX_T EflashIndex;

extern _EFLASH_INFO_T EflashInfoT[3];

typedef enum
{
	BMS_UNDERVOL,      //0
	BMS_OVERVOL,       // 
	BMS_CHGOVERCUR,       // 
	BMS_DISOVERCUR,     // 
	BMS_DISSHORT,  //
	BMS_CHGOVERNTC,//5
	BMS_DISOVERNTC,
	BMS_CHGUNDERNTC,
	BMS_DISUNDERNTC,
	BMS_NTCFAIL,//9
	BMS_MOSNTCFAIL,
	BMS_MOSOVERNTC,
	BMS_PCHGOVERT,
	BMS_PRECHGOVERCUR,
	BMS_PREDISSHORT,
	BMS_CHGMOSERR,
	BMS_DISMOSERR,
	BMS_BATERROR,
	BMS_DIFFVOLT,
	BMS_RS485_POWER_OFF,
	BMS_POWER_OFF,//20
//	BMS_STATUS_IDLE,
//	BMS_DATALOG_NUM,
    BMS_DmosCutOFF,
    BMS_RESET,
	BMS_DATALOG_TEST,
}_DATALOG_CAUSE;

extern volatile _DATALOG_CAUSE DataLog_Cause;

/*******************************************************************************/
/*
*/
extern void DataLogSchedule(void);
extern ErrorStatus DatalogStoreWrite(uint32_t writePageNum);
extern ErrorStatus DataLogStoreRead(uint32_t readPageNum);
extern void DataLogInit(void);
extern void DataLogUpdata(_DATALOG_CAUSE DataLog_Cause);
extern void EraseAllDatalog(void);


extern void  EflashIndexInit(void);
extern ErrorStatus EflashIndexWrite(void);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif/* __DATALOG_H__ */

/************************ (C) Blueway Electronics Co. *****END OF FILE*********/

