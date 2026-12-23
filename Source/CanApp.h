/**********************************************************************
                                                 CAN MODULE
 ***********************************************************************
 File Name: CanIf.h

 Description: This module is used to control get tx and rx application message to software buffers.

 Author                Date                      Vertion
 xxl                    2017/12/09              V1.0
***********************************************************************

***********************************************************************/
#ifndef CANAPP_H
#define CANAPP_H
#include "SystemDefs.h"
#include "n32l40x.h"
#include "queue.h"
#include "BmsCtrl.h"

#ifdef	_CANAPP_C_
#define			GLOBAL
#else
#define			GLOBAL	extern
#endif	/* _CAN */

//INDEX
#define CANAPP_INDEX_BAT_NUM (0x4010U)//电芯数量
#define CANAPP_INDEX_TEMP_NUM (0x4011U)//测温点数量
#define CANAPP_INDEX_BOOT_VERSION (0x4012U)//BOOT软件版本号
#define CANAPP_INDEX_APP_VERSION (0x4013U)//应用软件版本号
#define CANAPP_INDEX_HARD_VERSION (0x4014U)//硬件版本号
#define CANAPP_INDEX_RUN_TIME (0x4015U)//运行总时间

#define CANAPP_INDEX_VBAT (0x4016U)
#define CANAPP_INDEX_CURRENT (0x4017U)

#define CANAPP_INDEX_FULL_DIS (0x4018U)
#define CANAPP_INDEX_FCC (0x4019U)
#define CANAPP_INDEX_RC (0x4020U)
#define CANAPP_INDEX_RSOC (0x4021U)
#define CANAPP_INDEX_SOH (0x4022U)//SOH

#define CANAPP_INDEX_CYCLE (0x4023U)
#define CANAPP_INDEX_PROTECT_STATUS (0x4024U)
#define CANAPP_INDEX_ALARM_STATUS (0x4025U)
#define CANAPP_INDEX_BMS_STATUS (0x4026U)
#define CANAPP_INDEX_BALANCE_STATUS (0x4027U)

#define CANAPP_INDEX_CELL_TEMP (0x4028U)
#define CANAPP_INDEX_CELL_VOLT (0x4029U)

#define CANAPP_INDEX_RESTART_CNT (0x4052U)//重启次数
#define CANAPP_INDEX_REMAIN_CHG_TIME (0x4053U)//剩余充电时间
#define CANAPP_INDEX_REMAIN_DIS_TIME (0x4054U)//剩余放电时间
#define CANAPP_INDEX_DIS_POWER (0x4055U)//瞬时放电功率
#define CANAPP_INDEX_LEARN_CAP_STATUS (0x4056U)//容量学习状态
#define CANAPP_INDEX_LEARN_CAP (0x4057U)//最后一次学习的实际容量
#define CANAPP_INDEX_LEARN_CAP_CNT (0x4058U)//成功触发学习的次数
#define CANAPP_INDEX_SHUTDON (0x4059U)//关机指令
#define CANAPP_INDEX_MCURESET (0x4060U)//复位指令
#define CANAPP_INDEX_CHGMOS_CTRL (0x4061U)//充电MOS控制指令 1 充电MOS断开 0 充电MOS由电池状态判断控制
#define CANAPP_INDEX_CURRENT_ID_CTRL (0x4062U)    //电流原始数据上报控制 ，为1时开启此功能，为0时关闭次功能，默认关闭
#define CANAPP_INDEX_SET_DAY (0x4063U)           //年2字节，月1字节，日1字节
#define CANAPP_INDEX_SET_TIME (0x4064U)           //时1字节，分1字节，秒1字节
#define CANAPP_INDEX_MAX_CHGDIS_CURRENT (0x4065U)    //最大充电/放电电流
#define CANAPP_INDEX_MAX_CHG_VOL (0x4066U)    //最大充电电压
#define CANAPP_INDEX_PARA_STATUS (0x4067U)    //并包告警/故障状态
#define CANAPP_INDEX_HISTORY (0x4068U)    // 历史故障

#if (INSERT_ENABLE == 1)
#define CANAPP_INDEX_INSERT (0x4099U)    // 注入数据
#define CANAPP_INDEX_INSERT_FAULT (0x409AU)    // 注入故障
#define CANAPP_INDEX_INSERT_MY_VTI01 (0x409BU)    // 注入V-T-I
#define CANAPP_INDEX_INSERT_MY_VTI02 (0x409CU)    // 注入V-T-I
#define CANAPP_INDEX_INSERT_OTHER_VTI01 (0x409DU)    // 注入
#define CANAPP_INDEX_INSERT_OTHER_VTI02 (0x409EU)    // 注入
#define CANAPP_INDEX_INSERT_MY_VTI03 (0x409FU)    // 注入
#endif

#define BOOT_VERSIOIN (0x00000004)

#ifdef MY_ADDR_ID_2
#define APP_MAIN_VERSION (0)     // 0.16.0  App software version
#define APP_SUB_VERSION  (16)
#define APP_REV_VERSION  (0)
#define HARD_MAIN_VERSION (0)    // 0.15.x  Hardware version (rev = PCB code last 4 digits)
#define HARD_SUB_VERSION  (15)
#else
	#define APP_VERSION (06)
	#define HARD_VERSION (01)
#endif
#define APP_USER_VERSION (39)   

/*
typedef union
{
	uint16_t word;
	struct
	{
		uint16_t ChgSta :1;
		
		uint16_t ov_chg_volt_alarm :1;
		uint16_t ov_chg_volt_protection :1;
		uint16_t ov_chg_temp_alarm :1;
		uint16_t ov_chg_curr_protection :1;
		uint16_t ov_chg_time :1;
		
		uint16_t ov_dhg_volt_alarm :1;
		uint16_t ov_dhg_volt_protection :1;
		uint16_t ov_dhg_temp_alarm :1;
		uint16_t ov_dhg_curr_protection :1;
		uint16_t ov_short_curr_protection:1;
		
		uint16_t senond_protect :1;
		uint16_t dVol :1;
		uint16_t ntc_err :1;

	};
}unCanBatteryStatusType;


typedef union
{
	uint8_t byte;
	struct
	{
		uint8_t timeout :1; //power down
		uint8_t mode:2;
		uint8_t cfet:1;
		uint8_t dfet:1;
		uint8_t forceslp:1;
		uint8_t rsv:2;

	};
}unCanFlagType;

typedef struct
{
	uint32_t  data;
	uint16_t Index;
	uint8_t  SubIndex;
	uint8_t  len;
}stCanReadDataType2;
*/
typedef struct
{
	uint8_t*  addr;
	uint16_t Index;
	uint8_t  SubIndex;
	uint8_t  len;
}stCanReadDataType;

typedef struct
{
	unsigned char bit0			:1;	
	unsigned char bit1			:1;
	unsigned char bit2			:1;
	unsigned char bit3			:1;
	unsigned char bit4			:1;
	unsigned char bit5			:1;
	unsigned char bit6			:1;
	unsigned char bit7			:1;
}_STC_BIT;
// - define -
#define ON		1
#define OFF		0
#define HI		1
#define LOW		0

#define NULL	0
#define TRUE	1
#define FALSE	0

#define DEF_BIT7(pdata)	((volatile _STC_BIT*)(pdata))->bit7
#define DEF_BIT6(pdata)	((volatile _STC_BIT*)(pdata))->bit6
#define DEF_BIT5(pdata)	((volatile _STC_BIT*)(pdata))->bit5
#define DEF_BIT4(pdata)	((volatile _STC_BIT*)(pdata))->bit4
#define DEF_BIT3(pdata)	((volatile _STC_BIT*)(pdata))->bit3
#define DEF_BIT2(pdata)	((volatile _STC_BIT*)(pdata))->bit2
#define DEF_BIT1(pdata)	((volatile _STC_BIT*)(pdata))->bit1
#define DEF_BIT0(pdata)	((volatile _STC_BIT*)(pdata))->bit0

//GLOBAL unCanFlagType CanApp_Flag;
GLOBAL uint8_t CanApp_Flag2;
#define CanApp_biSdoRxSuccess DEF_BIT7(&CanApp_Flag2)
#define CanApp_biTestMode     DEF_BIT6(&CanApp_Flag2) 
#define CanApp_biRdLogData    DEF_BIT4(&CanApp_Flag2)

#define CANAPP_TX_MSG_NUM (3U)
#define CANAPP_MODE_WORK0 (0U)
#define CANAPP_MODE_LOW_POW (1U)
#define CANAPP_MODE_SLEEP (2U)

#define CANAPP_FUNC_REQ (0x600U)
#define CANAPP_FUNC_RES (0x580U)
#define CANAPP_NODE_ID (4U)
#define CANAPP_NODE_PRAR_ID (9U)
GLOBAL uint8_t CanApp_CurMsgNum;
GLOBAL uint8_t CanApp_HistoryCurMsgNum;
GLOBAL uint8_t CanApp_ReqMsgNum;
typedef union
{
	struct
 	{
 		uint16_t Flag;
 	};
	struct
	{
		uint16_t CellLowVolProtect :1; //
		uint16_t CellHighVolProtect :1; //
		uint16_t PackLowVolProtect :1; // 
		uint16_t PackHighVolProtect :1; // 
		
		uint16_t DchOcProtect1 :1; // 
		uint16_t DchOcProtect2 :1; // 	
		uint16_t DchShProtect :1;
		uint16_t ChgOcProtect1 :1; // 
		
		uint16_t ChgOcProtect2 :1; // 	
		uint16_t DcgHighTempProtect :1; // 
		uint16_t DcgLowTempProtect :1; // 
		uint16_t ChgHighTempProtect :1; // 
		
		uint16_t ChgLowTempProtect :1; // 
		uint16_t MosHighTempProtect :1;
		uint16_t TempRiseProtect :1;
	};
}UartBmsProtectStatus_T;



typedef union
{
	struct
 	{
 		uint16_t Flag;
 	};
	struct
	{
		uint16_t DcgLvAlarm :1; // 低压告警
		uint16_t ChgFullAlarm :1; // 满充告警
		uint16_t PackLvAlarm :1; // 电池包低压告警
		uint16_t PackHvAlarm :1; // 电池包高压告警

		uint16_t DchCurrAlarm :1; // 放电过流告警
		uint16_t ChgCurrAlarm :1; // 充电过流告警
		uint16_t CurrDetectErrAlarm :1; // 电流检测失效告警
		uint16_t DchHighTempAlarm :1; //放电高温告警

		uint16_t DchLowTempAlarm :1; //放电低温告警
		uint16_t ChgHighTempAlarm :1; //充电高低告警
		uint16_t ChgLowTempAlarm :1; //充电低温告警
		uint16_t MosHighTempAlarm :1; //MOS 高低告警
		
		uint16_t LowCapicityAlarm :1; //低容量告警
		uint16_t AfeErrAlarm :1; //模拟前端失效告警
		uint16_t NtcErrAlarm :1; //NTC 失效告警
		
	};
}UartBmsAlarmStatus_T;

typedef union
{
	struct
 	{
 		uint16_t Flag;
 	};
	struct
	{
		uint16_t DchMos :1;
		uint16_t ChgMos :1;
		uint16_t PreDch :1;
		uint16_t PreChg :1;
		uint16_t Dching :1;
		uint16_t Chging :1;			
		uint16_t Dchenable :1;
		uint16_t Chgenable :1;
        uint16_t ParaDchenable:1;   //并包MOS状态请求      
		uint16_t ParaChgenable:1;		    //并包MOS状态请求
		uint16_t Alarm  :1;
		uint16_t Protect :1;
        uint16_t rsv1:1;     
		uint16_t rsv2:1;		  
		uint16_t rsv3  :1;
		uint16_t rsv4 :1;
	};
}UartBmsStatus_T;
typedef union
{
	struct
 	{
 		uint16_t Flag;
 	};
	struct
	{
		uint16_t cell0 :1;
		uint16_t cell1 :1;
		uint16_t cell2 :1;
		uint16_t cell3 :1;
		uint16_t cell4 :1;
		uint16_t cell5 :1;
		uint16_t cell6 :1;
		uint16_t cell7 :1;
	};
}UartBalanceStatus_T;
typedef union
{
	struct
 	{
 		uint16_t Flag;
 	};
	struct
	{
		uint16_t Para :1;
		uint16_t Pack1Alarm :1;
		uint16_t Pack2Alarm :1;
		uint16_t Pack1Protect :1;
		uint16_t Pack2Protect :1;
		uint16_t Pack1Err :1;
		uint16_t Pack2Err :1;
		uint16_t   :1;
	};
}UartParaStatus_T;
// 并包总信息组合结构体
typedef struct
{
    UartParaStatus_T UartParaStatus;
	uint8_t BmsMode; 
	int32_t Current;					// 电流   //mA 负放电正充电
	uint16_t max_discharge_current;   // 最大允许放电电流 //10mA 0.01A
	uint16_t max_charge_current;	  // 最大允许充电电流 //10mA 0.01A
	uint16_t max_charge_vol;		  // 最大允许充电电压  
}_PARA_DATA_INFO_T;

GLOBAL _PARA_DATA_INFO_T ParaData;
GLOBAL UartBmsProtectStatus_T UartBmsProtectStatus;
GLOBAL UartBmsAlarmStatus_T UartBmsAlarmStatus;
GLOBAL UartBmsStatus_T UartBmsStatus;
GLOBAL UartBalanceStatus_T UartBalanceStatus;

////////////告警参数
#define TEMP_K_OFFSET 2731
#define WARNINGDELAY09  90
#define WARNINGDELAY05  50
#define WARNINGDELAY80  800
#define WARNINGCLRDELAY 100
#define CV_SOC_WARNING        10   //0.9s
#define CV_SOC_WARNING_RE     15
#define OV_CELL_WARNING        3500   //0.9s
#define OV_CELL_WARNING_RE     3380
#define UV_CELL_WARNING        2900   //0.5s
#define UV_CELL_WARNING_RE     3150
#define CHG_BOT_WARNING       (TEMP_K_OFFSET+550) //0.9s
#define CHG_BOT_WARNING_RE    (TEMP_K_OFFSET+500) 
#define CHG_BUT_WARNING       (TEMP_K_OFFSET+50) //0.9s
#define CHG_BUT_WARNING_RE    (TEMP_K_OFFSET+100)
#define DIS_BOT_WARNING       (TEMP_K_OFFSET+550) //0.9s
#define DIS_BOT_WARNING_RE    (TEMP_K_OFFSET+500)
#define DIS_BUT_WARNING       (TEMP_K_OFFSET-150) //0.9s
#define DIS_BUT_WARNING_RE    (TEMP_K_OFFSET-100)
#define DIS_MOT_WARNING       (TEMP_K_OFFSET+800) //0.9s
#define DIS_MOT_WARNING_RE    (TEMP_K_OFFSET+700)
#define OV_PACK_WARNING        28500    //0.5s
#define OV_PACK_WARNING_RE     27200    
#define UV_PACK_WARNING        24000    //0.9s
#define UV_PACK_WARNING_RE     26000
#define CHG_OC_WARNING        20000//28000     //8s
#define CHG_OC_WARNING_RE     16000//26000
#define DIS_OC_WARNING        20000//40000     //8s
#define DIS_OC_WARNING_RE     16000//36000

/**********************************************************************
                                            FUNCTION PROTOTYPES
 **********************************************************************/
GLOBAL void CanApp_CountCbk(void);
GLOBAL void CanApp_Init(void);
GLOBAL void CanApp_LoadData(void);
GLOBAL void CanApp_UserProtocal(CanRxMessage * RxMsgPtr);
GLOBAL void CanApp_SelfProtocal(CanRxMessage * RxMsgPtr);
GLOBAL void CanApp_StatusUp(void);
GLOBAL void WarningFun(void);         ////告警产生和消除函数
GLOBAL void Bat_TemperRiseCalc(void);
GLOBAL bool Comm_open_chg_flag; 

//GLOBAL void CanApp_Main(void);

#undef GLOBAL
#endif /* CANIF_H */

