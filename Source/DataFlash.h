/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : DataFlash.h
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/23
  Last Modified :
  Description   : DataFlash.c header file
  Function List :
  History       :
  1.Date        : 2022/9/23
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#ifndef __DATAFLASH_H__
#define __DATAFLASH_H__

#include "SystemDefs.h"
#include "DataLog.h"


#ifdef __MAIN_DEF__
	#define MainDef
#else
	#define MainDef extern
#endif

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


/*******************************************************************************/

#if defined ( __CC_ARM )
#pragma pack(4)
#endif

typedef struct
{
    volatile uint32_t id;
	volatile uint8_t QR_Code[32];
    volatile uint16_t RSV;
    volatile uint16_t checksum;
} _QR_DATA_T;  // 内部 120K

typedef struct
{
    volatile uint32_t id;
    uint32_t eFlashLogNum;                  // 外挂flash存储异常问题数量
    _RTC_TIME_T timeInfo;                   // RTC时间    
	_LOCK_STATE_INFO_T lockStateInfo;       // 存储关机时的异常状态

    volatile uint16_t ShortCircuitTime;     // 短路次数
    volatile uint16_t OverTemperatureTime;  // 过温次数
    volatile uint16_t OverCurrentTime;      // 过流次数
    volatile uint16_t OverDischargeTime;    // 放电低压次数
    volatile uint16_t OverChargeTime;       // 充电过压次数
    volatile uint16_t f_can_use;              
    volatile uint16_t RestartCnt;
	volatile uint16_t RSV;
    volatile uint16_t writeCount;           // 擦写次数
    volatile uint16_t checksum;
} _STORE_DATA_T;    // 内部126K
#if 0
/* 系统配置信息 */
typedef struct
{
/*****************************************************************************/	
// 过压检测
    volatile uint16_t chgOverVolAlarm;
    volatile uint16_t chgOverVol;
    volatile uint16_t chgOverVolTime;
    
    volatile uint16_t chgOverVolRe;
    volatile uint16_t chgOverVolTimeRe;
    volatile uint16_t chgOverVolAlarmRe;
/*****************************************************************************/	
// 低压检测
    volatile uint16_t disUnderVolAlarm;
    volatile uint16_t disUnderVol;
    volatile uint16_t disUnderVolTime;
    
    volatile uint16_t disUnderVolRe;
    volatile uint16_t disUnderVolTimeRe;
    volatile uint16_t disUnderVolAlarmRe;
/*****************************************************************************/	
// 整包过压
    volatile uint32_t chgPackOverVolAlarm;
    volatile uint32_t chgPackOverVol;
    volatile uint32_t chgPackOverVolAlarmRe;
    
    volatile uint32_t chgPackOverVolRe;
    volatile uint16_t chgPackOverVolTime;
    volatile uint16_t chgPackOverVolTimeRe;

/*****************************************************************************/	
// 整包低压
    volatile uint32_t disPackUnderVolAlarm;
    volatile uint32_t disPackUnderVol;
    volatile uint32_t disPackUnderVolAlarmRe;
    
    volatile uint32_t disPackUnderVolRe;
    volatile uint16_t disPackUnderVolTime;
    volatile uint16_t disPackUnderVolTimeRe;
/*****************************************************************************/
// 充电过流
    volatile uint32_t chgOverCurAlarm;
    volatile uint32_t chgOverCur;
    volatile uint32_t chgOverCurAlarmRe;

// 充电过流自动解除    
    volatile uint32_t chgOCAtouReTime;
    volatile uint16_t chgOverCurTime;
    volatile uint16_t chgOCLockCnt;
    volatile uint16_t prechgOCLockCnt;
/*****************************************************************************/	
// 放电过流
    volatile uint32_t disOverCurrent1Alarm;
    volatile uint32_t disOverCurrent1;
    volatile uint32_t disOverCurrent1AlarmRe;
    volatile uint32_t disOverCurrent2;
    
    volatile uint16_t disOverCurrent2Time;
    volatile uint16_t disOverCurrent1Time;

/*****************************************************************************/	
// 预放过流和短路检查
    volatile uint16_t preDisShortVol;
    volatile uint16_t preDisShortVolTime;
// 放电过流自动解除  
    volatile uint32_t disOCAtouReTime;
    volatile uint16_t disOCLockCnt;
    volatile uint16_t disSCLockCnt;
	volatile uint16_t PredisSCLockCnt;
    
// 充电电流解除放电过流 /放电电流解除充电过流 
    volatile uint16_t chgCurReleaseDOC;
    volatile uint16_t DisCurReleaseCOC;
/*****************************************************************************/	
// MOS过温检测
    volatile uint16_t disMosOverTempAlarm;
    volatile uint16_t disMosOverTemp;
    volatile uint16_t disMosOverTempTime;
    
    volatile uint16_t disMosOverTempAlarmRe;
    volatile uint16_t disMosOverTempRe;
    volatile uint16_t disMosOverTempTimeRe;

/*****************************************************************************/	
// 充电pack过温保护
    volatile uint16_t chgPackOverTempAlarm;
    volatile uint16_t chgPackOverTemp;
    volatile uint16_t chgPackOverTempTime;
    
    volatile uint16_t chgPackOverTempAlarmRe;
    volatile uint16_t chgPackOverTempRe;
    volatile uint16_t chgPackOverTempTimeRe;
/*****************************************************************************/
// 充电pack低温保护
    volatile uint16_t chgPackUnderTempAlarm;
    volatile uint16_t chgPackUnderTemp;
    volatile uint16_t chgPackUnderTempTime;
    
    volatile uint16_t chgPackUnderTempAlarmRe;
    volatile uint16_t chgPackUnderTempRe;
    volatile uint16_t chgPackUnderTempTimeRe;
/*****************************************************************************/
// 放电pack过温保护
    volatile uint16_t disPackOverTempAlarm;
    volatile uint16_t disPackOverTemp;
    volatile uint16_t disPackOverTempTime;
    
    volatile uint16_t disPackOverTempAlarmRe;
    volatile uint16_t disPackOverTempRe;
    volatile uint16_t disPackOverTempTimeRe;
/*****************************************************************************/
// 放电pack低温保护
    volatile uint16_t disPackUnderTempAlarm;
    volatile uint16_t disPackUnderTemp;
    volatile uint16_t disPackUnderTempTime;
    
    volatile uint16_t disPackUnderTempAlarmRe;
    volatile uint16_t disPackUnderTempRe;
    volatile uint16_t disPackUnderTempTimeRe;

/*****************************************************************************/	
// 过放检测
	volatile uint16_t disDeepUnderVol ;
	volatile uint16_t disDeepUnderVolTime;
	volatile uint16_t disDeepUnderVolRe;
	volatile uint16_t disDeepUnderVolTimeRE ;
/*****************************************************************************/
// 电芯失效
    volatile uint16_t batValidVolMin;
    volatile uint16_t batValidVolMax;
    volatile uint16_t batValidVolTime;
// 压差失效
    volatile uint16_t batValidStartVol;
    volatile uint16_t batValidDevVol;
    volatile uint16_t batValidDevVolTime;
    
/*****************************************************************************/	
// mos 温度传感器失效
    volatile uint16_t disMosFailTempHigh;
    volatile uint16_t disMosFailTempLow;
    volatile uint16_t disMosFailTempTime;
// pack 温度传感器失效
    volatile uint16_t disPackFailTempHigh;
    volatile uint16_t disPackFailTempLow;
    volatile uint16_t disPackFailTempTime;
/*****************************************************************************/	
// 放电mos失效
    volatile uint16_t disMosFailCur;
    volatile uint16_t disMosFailCurTime;
// 充电mos失效
    volatile uint16_t chgMosFailCur;
    volatile uint16_t chgMosFailCurTime;
/*****************************************************************************/	
// 满充检测
    volatile uint16_t chgFullVol;
    volatile uint16_t chgFullCur;
    volatile uint16_t chgFullTime;

    volatile uint16_t chgFullVolRe;
    volatile uint16_t chgFullVolTimeRe;
// SOC解除过压/满充    
    volatile uint16_t chgOverVolSocRe;
	
/*****************************************************************************/	
// 均衡配置
    volatile uint16_t ChgBalanceStartVol;
    volatile uint16_t ChgBalanceEndVol;
    volatile uint16_t ChgBalanceVol;
    volatile uint16_t ChgBalanceVolRe;
    volatile uint16_t ChgBalanceTime;
    volatile uint16_t reseave;
} _PROTECT_DATA_T;

typedef union
{
    volatile uint8_t uc;
	struct 
	{
		volatile uint8_t BUZZER		: 1;	// 使能蜂鸣器
		volatile uint8_t LED_R	    : 1;	// 使能运行灯
		volatile uint8_t LED_A	    : 1;	// 使能警告灯
        volatile uint8_t reserve    : 5;
	};
} _EN_HARDWARE_T;
#endif


typedef struct
{
	volatile uint32_t bootMark;
	volatile uint32_t UpgradeLen;
	volatile uint32_t UpgradeCrc;	  
	volatile uint32_t	SoftVer;
	volatile uint32_t	HardVer;	
	volatile uint32_t UartNum;    //顺序不能变
	volatile uint32_t BakSoftVer;
	volatile uint32_t BakUpgradeLen;	
	volatile uint32_t id;
	volatile _CALIB_INFO_T calibInfo;       // 校准系数
	//volatile uint8_t productCode[32];       // 二维码
//    volatile _PROTECT_DATA_T ProtectData;   // 配置保护数据
    
//	volatile _EN_HARDWARE_T enHardware;     // 配置外部硬件使能
	volatile uint8_t OTA_MOS_HoldStatus;
	volatile uint8_t reseave2;
	
	volatile uint16_t checksum;
} _SYSTEM_DATA_T;  // 内部 124K

#if defined ( __CC_ARM )
#pragma pack()
#endif

MainDef volatile _QR_DATA_T QRData;				// 二维码信息
MainDef volatile _STORE_DATA_T StoreData;        // log存储信息
MainDef volatile _SYSTEM_DATA_T SystemData;      // 生产信息

#if(MUL_BAG_ENABLE == 1)
#define MAX_WARN_LOG_NUM		50							// 故障历史,最大50条记录
#pragma pack(1)						// 按1字节对齐

typedef struct{
	u8 Mark;						// 有效值=0xE1
	u8  Soc;						// 电量：1%
	u16 WarnType;					// 参见BMS故障定义
	u8  SW[2];						// 软件版本，按字符解析

    u16	CellNtcMax;					// 电芯NTC-最高温度，单位：0.1k
    u16	CellNtcMin;					// 电芯NTC-最低温度，单位：0.1k
    
	u16	MosNtc[2];					// 充电Mos温度/放电Mos温度，单位：0.1k
	
	u16 VCellMax;					// 最大单节电芯电压，单位：1mV
	u16 VCellMin;					// 最小单节电芯电压，单位：1mV

	u16 ChgCur;						// 实时充电电流，单位：10mA
	u16 DisCur;						// 实时放电电流，单位：10mA

	u16  Rcv[3];					// 保留项[状态字]
	u16  Crc;						// CRC16_XMODEM

}BMS_DATA_LOG;

typedef struct
{
    BMS_DATA_LOG Data[MAX_WARN_LOG_NUM];	/* 历史警报数据记录 */

    u32 Crc;								/* 必须保留,用于数据对齐 */

} BmsLog_Typedef;
MainDef BmsLog_Typedef WarnLog;  // 未使用；

#pragma pack()	
#endif

#if (MUL_BAG_ENABLE == 1)
typedef struct
{
    u8 Ocv;         /* OpenCircuitVoltage           基于开路电压进行SOC检测标识 */
    u8 Soc;         /* StateOfCharge */
    u8 SocS;        /* State of charge use for display, after smooth regulatar */
    u8 Soh;         /* StateOfHealth */
    u16 DisCap;     /* mA*H, DischargeCapacity:     电芯放出容量统计，用于SOH计算 */
    u16 Fcc;        /* mA*H, FullChargeCapacity:    电芯满充容量 */
    u16 Rmc;        /* mA*H，RemainingCapacity:     电芯剩余容量 */
    u16 Froc;       /* mA*H, FrozenCapacity:        电芯冻结容量 */
    u16 Cycle;      /* 电芯循环次数                              */
    u32 SocImAms;               /* mA*ms, mAH积分余数，换算参见MAMS_TO_MAH定义 */
    u32 SocImAmsDisp;
    u16 RmcDisp;
} LogSocStrc;       /* total bytes = 14 */  // 没有用到

typedef struct
{
    uint16_t year	: 8;    				// 2000年基数，eg.2024年=24
    uint8_t month	: 4;
    uint8_t week 	: 4;
    uint8_t day		: 8;   
    uint8_t hour		: 6;				
    uint8_t ampm		: 1;				// 12h制:am=0,pm=1, 24h制:=0		
    uint8_t hour_12_24	: 1;				// 仅支持默认24h制=0 !!!
    uint8_t minute	: 8;
    uint8_t second	: 8;    
}RTC_TIME_S;

typedef enum
{
	K_CHG_CUR = 0,
	K_DSGM_CUR,
	K_CUR_NUM
}Cur_Calib_K;
//立即保存的数据结构，全局变量，外部引用修改
typedef struct
{
    u16 VChargeKi;
#ifndef AFE_MODEULE
    u16 BAT_K[CELL_NUM];	// 电压校准系数
#endif
	u16 Current_K[K_CUR_NUM];		// 充电电流校准系数
#ifdef AFE_MODEULE
    s32 AfeMCBias;
    s32 AfeSCBias;
#endif
    u8  QRCode[32];			// PCM二维码
    u8  SNCode[32];			// PACK二维码
    u16 VddData;
    u16 VddVerify;
    u16 OpaBias;   /*运放偏置*/
    u16 nc[3];
    u32 Crc;
} StrDataFlashAtOnceSave;  // 没有用到；

//掉电保存的数据结构，全局变量，外部引用修改
typedef struct
{
	u32 BootMark;				// bootloader标识，需要放置在首位
	u32 UpgradeLen;
	u32 UpgradeCrc;

	u32 DFWriteCnt;	
    u8 PowerMark;               // 关机历史记录

    u32 SysTimeS;
    LogSocStrc Soc;
    
    u8 ProductActive;
    u8 DisUVLock;
    u8 ChgOVLock;
    u8 ChgFLLock;
    u8 DisOTLock;
    u8 ChgOTLock;
    u8 CmosOTLock;
    u8 DmosOTLock;
    
    u16 RtcCalDate;
    u16 BmsActiveDate;
    u16 NoChgMaxTimeH;
    u16 NoChgNowTimeH;
    RTC_TIME_S CERtcTime;		// time of charge end
    u8 DC2ChgValid;

    u8  DeepUVMark;
    u16 DeepUVCnt;
    u16 ChgOTCnt;
    u16 DsgSCCnt;
    u32 PowerOnCnt;
    u32 WakeUpCnt;
    u16 CycleCntBK; 
    u8  BATIR[CELL_NUM];

	u32 Crc;
} StrDataFlashPowerDownSave;  // 没用到

extern  StrDataFlashAtOnceSave  DataFlashAtOnceSave;         //立即调用保存的数据
extern  StrDataFlashPowerDownSave DataFlashPowerDownSave;    //掉电时保存的数据
extern void BmsLogReset(void); 
#endif

extern ErrorStatus DataFlashBootWrite(void);
extern ErrorStatus DataFlashStoreErase(void);
extern void DataFlashStoreInit(void);
extern void DataFlashStoreRead(void);
extern ErrorStatus DataFlashStoreWrite(void);
extern void DataFlashSystemInit(void);
extern void DataFlashSystemRead(void);
extern ErrorStatus DataFlashSystemWrite(void);
extern void DataFlashConfigInit(void);
extern void DataFlashRead(uint32_t ReadAddr, uint8_t *pBuffer, uint16_t NumByteToRead);
extern ErrorStatus DFReadQR(void);
extern ErrorStatus DFWriteQR(void);
#if (MUL_BAG_ENABLE == 1)
extern u8 BmsLogRead(u8 Index, u8*log);
#endif

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __DATAFLASH_H__ */

