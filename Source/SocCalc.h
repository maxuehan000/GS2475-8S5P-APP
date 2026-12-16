

#ifndef _SOC_CALC_H_
#define _SOC_CALC_H_

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"

#include <string.h>
#include <stdint.h>

#define ABS(a)  ((a)>0 ? (a) : -(a))

#define BM_NOTCHG                       0U
#define BM_DCH_COMPLETE             	1U
#define BM_CHGING                       2U
#define BM_CHG_COMPLETE             	3U

#define INIT_CAP		73500	/*-8S5P-75AH*/
#define INIT_SOC		250//350

//#define 	BATT_TYPE_NCM
#define 	BATT_TYPE_LFP

typedef struct
{
	volatile signed long long Cur;
	volatile unsigned long DisCur;
	volatile unsigned long AbsCur;
	volatile unsigned long StdTime;
	volatile unsigned long SlpTime;
	volatile unsigned long ChgCapmAh;
	volatile unsigned long SelfLoss;
	volatile unsigned short MaxVolt;
	volatile unsigned short MinVolt;
	volatile unsigned short AvgVolt;
	volatile unsigned short SumVolt;
	volatile unsigned short MaxT;
	volatile unsigned short MinT;
	volatile unsigned char Mode;
	volatile unsigned char ValidFlag;
	volatile unsigned char OCVTempFlag;
	volatile unsigned char StudyFlag;

	volatile unsigned long NoUse;
} str_SocInputData;

extern str_SocInputData SocInputData;

typedef struct
{
    volatile unsigned char ActiveEn;
    volatile unsigned char Ver;
    volatile unsigned long Energy;
    volatile unsigned long ChgAhCnt;
    volatile unsigned long DchAhCnt;
    volatile unsigned long ChgAhAcc;
    volatile unsigned long chgAhAccBak;
    volatile unsigned long DchAhAcc;
    volatile unsigned long DchAhAccBak;
    volatile unsigned short Soc;
    volatile unsigned short SocBak;
    volatile unsigned short SocDis;
    volatile unsigned char Soh;
}str_SocAhCnt;

extern str_SocAhCnt	SocAhCnt;

/* SOC备份数据 */
typedef struct
{
    volatile unsigned short Head;			
    volatile unsigned short Crc;							/* 必须保留,用于CRC校验 */

	volatile unsigned long RemainCap;
	volatile unsigned long ActualCap;
	volatile unsigned long RatedCap;
	volatile unsigned long TotalChg_Ah;
	volatile unsigned long TotalDch_Ah;
	volatile unsigned long TotalChg_mAh;
	volatile unsigned long TotalDch_mAh;
	volatile unsigned long RealStudyCap;
	volatile unsigned short BattCycleCnt;
	volatile unsigned short BattCycleCap;
	volatile unsigned long CapStudyCnt;
	volatile unsigned short Soc0Flag;
	volatile unsigned short SumDchmAh;
	volatile unsigned short End;			
}str_SocDataStore;// 12*4 = 48 Byte

extern str_SocDataStore	SocDataStore;
extern str_SocDataStore	SocDataStoreFlash;
extern unsigned char 	StudyFlag;

/*
typedef struct
{
	volatile unsigned char FlagValid;       //	SOC需要平滑处理标志
	volatile unsigned char FlagDir;     	//	SOC需要平滑方向，等同于修正方向
	volatile unsigned long DeltaValue;   	// 	平滑处理差值;单位:mAh
	volatile unsigned long AhIntglBak;   	// 	用在充电时向下修正，放电时向上修正情况，备份真实安时变化量
	volatile unsigned char FlagAhIntglBak;	// 	修正方向与实际变化方向相反标志
	volatile unsigned short TimeInterval;  	// 	修正 0.1%SOC的时间间隔
	volatile unsigned char EstmatType;
	volatile unsigned char Cnt;
	volatile unsigned char OcvOnce;
	volatile unsigned char DisSmoothFlag;
	volatile unsigned long CurrFrostCap;
	volatile unsigned short TestValue[4];
}str_SOCSmooth;

extern str_SOCSmooth SOCSmooth;
*/
//extern void SOC_CalcLib(void);
//extern void SOC_SOHCalc(void);
extern void SOC_CalcFun(void);
extern void SOC_Init(void);
extern void SOC_CalcSlpTime(unsigned char time);
//extern void SOC_DataSave(unsigned char SaveOkFlag);
extern void SocDataTimingSave(void);
extern void SOC_DataReset(void);
extern void SOC_CalcActCap(void);
#endif

