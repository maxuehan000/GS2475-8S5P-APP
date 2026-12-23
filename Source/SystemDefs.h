/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : SystemDefs.h
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/25
  Last Modified :
  Description   : SystemDefs.h header file
  Function List :
  History       :
  1.Date        : 2022/9/25
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#ifndef __SYSTEMDEFS_H__
#define __SYSTEMDEFS_H__
#include "n32l40x.h"
#include "n32l40x_conf.h"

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

#define SW_VERSION						"0.16.0"
#define HW_VERSION						"090-062"

/*******************************************************************************/
#define MY_ADDR_ID_2			// 副包

#define AFE_NEW_IC				// 新款AFE


#define UART_DEBUG              // 使能调试模式
//#define KEIL_DEBUG              
#define AFE_MODEULE             // 使能前端模块
#define OPA_COC_EN
//#define ENABLE_BANLANCE         // 使能充电均衡
//#define ENABLE_PACK_PROTECT       // 使能pack检测保护
//#define BUZZER_MODEULE             // 使能声音模块	
//#define LCDPLAY_MODEULE             // 使能LCD显示模块
//#define SOCLED_MODEULE             // 使能SOC LED显示模块
//#define MCUID_MODEULE             // 使能MCUID模块
//#define UARTBMS_MODEULE             // 使能主从串口通讯模块
//#define CHGCUR_ENABLE                 //充电电流估算模块
#define DISCUR_ENABLE                 //放电电流估算模块
//#define BOOTBWCANLOADER
#define BWCANEXTID
//#define RTC_PCF85063A
//#define BWBOOT_JUDGE
//#define BALANCENTC_EN
//#define SWCANPRO_EN
//#define CAN_LOOP
#define UARTGS_MODEULE
//#define SW_OTA_FUNC
#define BOOTGWOTA
#define TIME_INCREMENT
//#define PARA_UV_CFET_MOS_ON
//#define PARA_PACK_ON
//#define ADC_NTC_OLD
#define MUL_BAG_ENABLE 1 // 0-单包  1--双包
#define INSERT_ENABLE 0
#define CAN_AND_PROTOCOL
#define EX_FLASH_OTA_FUNC		// 使用外部flash进行OTA升级[BH25Q.../W25x../GD25D...]
/*******************************************************************************/
#define CELL_NUM        		8//16          	/* 电芯串数 */
#define MARGE_NUM       		5///4			/* 电芯并数 */
#define PACK_NTC_NUM    		4           	/* MCU采集 NTC个数 */
#define MOS_NTC_NUM             2           	/* AFE采集 MOS NTC个数 */

#define FAKE_BAT_IDL            CELL_NUM+1      //第CELL_NUM+1节为假电芯//         

#define PACK_NUM_MAX            (2)          	// 支持最大电池组数量


#define BMS_IDLE_CUR_DET		200				// Mask Current
#define	BMS_DSG_CURR_DET		300//500		// Discharge detection current
#define	BMS_CHG_CURR_DET		75//300			// Charge detection current

#define	BMS_STA_CUR_DET		    50				// N*10ms
#define BMS_SHUTDOWN_DELAY	    200		        /* 进入shotdown模式延时:	 	 N*10ms */


/******************************************************************************/
/* 单节过充保护定义 */
#define CHG_OVER_VOL_ALARM  		3500	    /* 单体过充告警电压: mV*/
#define CHG_OVER_VOL  			    3630	    /* 单体过充保护电压: mV*/
#define CHG_OVER_VOL_DELAY			90		    /* 单体过充保护延时: N*10mS */


#define CHG_OVER_VOL_RE  			3380	    /* 单体过充恢复电压:  mV */
#define CHG_OVER_VOL_ALARM_RE       3380         /* 单体过充告警恢复电压: mV*/
#define CHG_OVER_VOL_RE_DELAY		100		    /* 单体过充恢复延时:  N*10mS */

/******************************************************************************/
// 低压保护定义
#define DIS_UNDER_VOL_ALARM                 2900        /* 过放保护告警电压 mV*/
#define DIS_UNDER_VOL                       2550        /* 过放保护电压 mV*/
#define DIS_UNDER_VOL_DELAY                 90         /* 过放保护延时 *10ms*/

#define DIS_UNDER_VOL_RE                    2800        /* 过放恢复电压 mV*/
#define DIS_RE_UV_DELAY						100         /* 过放恢复延时 *10ms*/

/******************************************************************************/
/* 整体过充保护定义 */
#define CHG_OVER_VOL_TOTAL_ALARM			(uint32_t)(CHG_OVER_VOL_ALARM*CELL_NUM)		    /* 总体过充警告电压:  mV */
#define CHG_OVER_VOL_TOTAL			        (uint32_t)(CHG_OVER_VOL*CELL_NUM)		    /* 总体过充保护电压:  mV */
#define CHG_OVER_VOL_TOTAL_DELAY	        90					        /* 总体过充保护延时:  N*10mS */

#define CHG_OVER_VOL_TOTAL_RE		        (uint32_t)(CHG_OVER_VOL_RE*CELL_NUM)		    /* 总体过充恢复电压:  mV */
#define CHG_OVER_VOL_TOTAL_RE_DELAY	        100					        /* 总体过充恢复延时:  N*10mS */


/******************************************************************************/
/* 整体欠压保护定义 */
#define DIS_UNDER_VOL_TOTAL_ALARM			(uint32_t)(DIS_UNDER_VOL_ALARM*CELL_NUM)		    /* 总体欠压警告电压: mV */
#define DIS_UNDER_VOL_TOTAL			        (uint32_t)(DIS_UNDER_VOL*CELL_NUM)		    /* 总体欠压保护电压: mV */
#define DIS_UNDER_VOL_TOTAL_DELAY	        100					        /* 总体欠压保护延时: N*10mS */

#define DIS_UNDER_VOL_TOTAL_RE		        (uint32_t)(DIS_UNDER_VOL_RE*CELL_NUM)		    /* 总体过充恢复电压: mV */
#define DIS_UNDER_VOL_TOTAL_RE_DELAY	    100					        /* 总体过充恢复延时: N*10mS */


/******************************************************************************/
/* 充电过流保护定义 */
#define CHG_OVER_CUR_ALARM			(uint32_t)(12000)	            /* 充电过流警告值: mA */
#define CHG_OVER_CUR1				(uint32_t)(50000)	            /* 充电过流保护值: mA */
#define CHG_OVER_CUR_DELAY1			200								/* 充电过流保护检测延时 N*10mS */
#define CHG_OVER_CUR_ALARM_RE		(uint32_t)(300)	            	/* 充电过流警告值: mA */
#define CHG_OVER_CUR2				(uint32_t)(60000)
#define CHG_OVER_CUR_DELAY2			100

#define CHG_OC_ATOU_RE_TIME			(uint32_t)(6000)	            /* 充电过流1min后自动解除:  N*10mS */
#define CHG_OC_LOCK_CNT             3
#define PRE_CHG_OC_LOCK_CNT         3


#define CHG_OV_SOC_RE  			    96	        					/* 单体过充容量解除:  % */
#define CHG_OC_DCUR_RE				(uint32_t)(300)	            /* 充电过流放电解除: mA */



/******************************************************************************/
/* 过流保护定义 */
//#define DIS_OVER_CUR1_ALARM		(uint32_t)(20000)      	/* 主回路过流一级警告 mA */
#define DIS_OVER_CUR1              (uint32_t)(78000)      	/* 主回路过流一级 mA */
#define DIS_OVER_CUR1_DELAY         10000						/* 放电一级过流电流检测延时		N*10ms */
//#define DIS_OVER_CUR1_ALARM_RE	(uint32_t)(300)      	/* 主回路过流一级警告 mA */


#define DIS_OVER_CUR2               (uint32_t)(100000)      	/* 主回路过流二级警告 mA */
#define DIS_OVER_CUR2_ALARM_DELAY   1000                 		/* 放电二级过流电流检测延时 N*10ms */

/******************************************************************************/
/* 放电过流自动恢复/ 放电短路自动恢复*/
#define DIS_OC_LOCK_CNT             3                            	/* 连续n次保护 */
#define DIS_SHORT_LOCK_TIME         3                               /* 连续n次保护 */
#define PRE_DIS_SHORT_LOCK_TIME     3


#define DOC_ATOU_RE_TIME			(uint32_t)(6000)	    		/* 放电一级过流1min后自动解除:   N*10mS */
#define CHG_CUR_RE_DOC				(uint32_t)(300)	    		/* 放电一级过流充电解除: mA */

#define DIS_UNLOAD_CUR				500
#define DIS_UNLOAD_CUR_DELAY		((u32)30*60*1000/TIMEBASE_LOOP)	// 30min
#define DIS_WAKEUP_CUR				1000
/******************************************************************************/
#define TMP_0C_01K					2731
// mos高温保护定义
#define NTC_MOS_HIGH_ALARM      	(2731+1000)						/* MOS过温保护告警温度 度 */
#define NTC_MOS_HIGH      			(2731+1000)						/* MOS过温保护 度  */
#define NTC_MOS_HIGH_RE   			(2731+800)						/* MOS过温保护解除 度  */

#define NTC_MOS_FAIL_N40C  			(2731-400)      				/* -30度 */
#define NTC_MOS_FAIL_155C  		    (2731+1550)         			/* 120度 */

#define NTC_MOS_OT_DELAY           	300								/* mos放电过温恢复保护延时 	N*10ms*/
#define NTC_MOS_FAIL_DELAY         	500								/* mos异常保护保护延时 		N*10ms*/

/******************************************************************************/
// pack温度保护定义
#define NTC_CHG_HIGH_ALARM         	(2731+550)        				/* 55度   */ 
#define NTC_CHG_HIGH_ALARM_RE       (2731+500)        				/* 50度   */ 
#define NTC_CHG_HIGH         		(2731+600)        				/* 60度   */ 
#define NTC_CHG_HIGH0               (2731+580) 
#define NTC_CHG_HIGH_RE     		(2731+550)        				/* 55度  */ 

#define NTC_CHG_LOW_ALARM			(2731+50)       				/* 5度  */ 
#define NTC_CHG_LOW_ALARM_RE		(2731+100)       				/* 10度  */ 
#define NTC_CHG_LOW					(2731+00)       				/* 0度  */ 
#define NTC_CHG_LOW_RE    		  	(2731+50)       				/* 5度  */ 

// Ticks: 10ms
#define CHG_OVER_NTC_DELAY          90								/* 充电过温保护延时 		N*10ms*/
#define CHG_OVER_NTC_RE_DELAY       100								/* 充电过温恢复保护延时 	N*10ms*/


/******************************************************************************/
// pack温度保护定义
#define NTC_DIS_HIGH_ALARM      	(2731+550)        				/* 60度*/ 
#define NTC_DIS_HIGH_ALARM_RE      	(2731+500)        				/* 60度*/ 
#define NTC_DIS_HIGH      		  	(2731+600)        				/* 60度*/ 
#define NTC_DIS_HIGH0      		  	(2731+590)        				/* 58度*/ 
#define NTC_DIS_HIGH_RE    		 	(2731+550)						/* 55度 */  
#define NTC_DIS_LOW_ALARM         	(2731-150)       				/* -15度  */ 
#define NTC_DIS_LOW_ALARM_RE        (2731-100)       				/* -15度  */ 
#define NTC_DIS_LOW         		(2731-200)       				/* -20度  */ 
#define NTC_DIS_LOW_RE      		(2731-150)       				/* -15度  */ 

#define NTC_FAIL_HIGH       		(2731+1190)        				/* 90度  */
#define NTC_FAIL_LOW        		(2731-390)      					/* -40度  */

// Ticks: 10ms
#define DSG_OVER_NTC_DELAY          90								/* 放电过温保护延时 		N*10ms*/
#define DSG_OVER_NTC_DELAY0         200								/* 放电过温保护延时*/
#define DSG_OVER_NTC_RE_DELAY       100								/* 放电过温恢复保护延时 	N*10ms*/
#define NTC_FAIL_DELAY              500								/* ntc异常保护保护延时 		N*10ms*/


#define DIS_LOW_SOC		            15		                    /* 总体过充容量解除:  % */
#define BAT_FCC_SET		            100		                    /* 满容量设置  AH*/

#define ENTER_SLEEP_BATVOL		    3150		                /* 休眠电压  mV*/
#define ENTER_SLEEP_BATVOL_DELAY	(uint32_t)(30000)		    /* 休眠电压延时  N*10ms*/





/******************************************************************************/
// 预放保护电压定义
#define PRE_DIS_SHORT_VOL			5000							/* 预放过流或者短路检测电压: 	mV */
#define PRE_DIS_SHORT_RE_VOL		12000							/* 预放过流或者短路检测电压: 	mV */
#define PRE_DIS_SHORT_DELAY			150								/* 预放过流或者短路检测延时: 	N*10ms */



/******************************************************************************/
// 放电mos异常保护定义
#define DSG_MOS_FAIL_CUR             1000							/* 放电MOS异常电流:         	3A */
#define DSG_MOS_FAIL_TIME            300           					/* 放电MOS异常电流检测延时:     3S */

/******************************************************************************/
/* 充电mos异常检测 */
#define CHG_MOS_ERR_CUR				1000		                    /* 充电MOS异常电流:             mA */
// tiucks *10ms
#define CHG_MOS_FAIL_TIME		    300                            /* 充电MOS异常电流检测延时:     N*10mS */


/******************************************************************************/
/* 满充保护定义 */
#define CHG_FULL_VOL  				3550	                        /* 单节满充电压:				mV */
#define CHG_FULL_CUR  				2500	                        /* 单节满充电流:        		mA */
#define CHG_FULL_CUR_L  			100	                        	/* 单节满充电流:        		mA */
#define CHG_FULL_VOL_RE  			3380                            /* 单体满充恢复电压:    		mV */

// tiucks *10ms
#define CHG_FULL_VOL_DELAY			500								/* 单节满充保护延时:    		N*10mS */
#define CHG_FULL_VOL_RE_DELAY		500								/* 单体满充恢复延时:    		N*10mS */




/******************************************************************************/
/* 预充充电保护定义 */
#define PRE_CHG_VOL					2200							/* 单体预充电压:        		mV */
#define PRE_CHG_VOL_RE				2500							/* 单体预充恢复电压:    		mV */
#define PRE_CHG_DISCUR_RE			160							    /* 放电电流预充恢复:    		mV */
#define PRE_CHG_OVER_CUR			1300	                            /* 充电预充过流保护值:      	mA */

// tiucks *10ms
#define PRE_CHG_VOL_DELAY			300								/* 单体预充恢复延时:    		N*10ms */
#define PCHG_OVER_CUR_DELAY			500								/* 充电预充过流保护检测延时		N*10mS */
#define PCHG_MIN_DELAY		        6000							/* 充电预充超时保护检测		N*1Min */
// tiucks *1min
#define PCHG_OVER_TIMER_DELAY		60*10								/* 充电预充超时保护检测		N*1Min */


/******************************************************************************/
/* 充电均衡定义 */
#define CHG_BALANCE_VOL_M			3500							/* 均衡启动电压: 				mv */
#define CHG_BALANCE_VOL				3200							/* 均衡启动电压: 				mv */
#define CHG_BALANCE_VOL_W			50								/* 均衡电压窗口: 				mv */
#define CHG_BALANCE_VOL_W_RE		30								/* 均衡电压窗口: 				mv */
// tiucks *10ms
#define CHG_BALANCE_DELAY			100								/* 均衡延时: 					N*10ms */

/******************************************************************************/
/* 充电mos异常检测 */
#define OC_AUTO_KEEP_TIME		 	1500								/* 充电过流/预放过流等待恢复时间			N*10mS */

/******************************************************************************/
/* 有效电芯异常检测 */
#define BAT_VALID_VOL               3200
#define BAT_ERROR_VALUE				800	                			/* 电芯电压差                   mV */
#define BAT_ERROR2_DELAY			500                     		/* 电芯电压差检测延时           N*10ms */

#define BAT_MAX_VALUE               3780                            /* 电芯失效高压                 mV */
#define BAT_MIN_VALUE               1800                            /* 电芯失效低压                 mV */
#define BAT_ERROR1_DELAY            500                             /* 电芯失效检测延时             N*10mS */

/*******************************************************************************/
#define CHGR_PLIN_VOL				(s32)300
#define CHGR_VALID_VOL				(s32)5000

#define CHG_PLIN_CUR				(s32)200	/* 有效充电器电流 160mA */
#define CHG_PLININ_TIME				50
#define CHG_PLIN_TIME				200
#define CHG_PLOUT_TIME				300
#define DIS_PLOUT_TIME				50
/*******************************************************************************/

typedef union
{
	uint16_t us;
	uint8_t uc[sizeof(uint16_t)];
}_SHORT_2_CHAR_T;

typedef union
{
    volatile uint8_t uc;
	struct 
	{
		volatile uint8_t uc0		: 1;	
		volatile uint8_t uc1	    : 1;
		volatile uint8_t uc2	    : 1;
		volatile uint8_t uc3	    : 1;
		volatile uint8_t uc4	    : 1;
		volatile uint8_t uc5	    : 1;
		volatile uint8_t uc6	    : 1;		
		volatile uint8_t uc7	    : 1;

	};
} _UC_T;

typedef union
{
	uint32_t ul;
	uint16_t us[2];
	uint8_t uc[sizeof(uint32_t)];
}_LONG_2_CHAR_T;

typedef union
{
	volatile uint8_t uc[6];
	struct {
		volatile uint8_t second;
		volatile uint8_t minute;
		volatile uint8_t hour;
		volatile uint8_t day;
		volatile uint8_t month;
		volatile uint8_t year;
	};
}_RTC_TIME_T;


typedef struct
{
	volatile uint8_t UID[16];
	volatile uint16_t McuID;
	volatile uint16_t reseave;
 } _SYSTEM_ID_T;

typedef struct
{
    volatile uint16_t ChargerVol;			// 充电器电压校准K	 
    volatile uint16_t DisCur;			    // 放电电流1校准K值
    volatile uint16_t ChgCur;			    // 充电电流校准K值
    volatile int16_t  ZeroCurBias;          // 电流零漂
    volatile uint16_t  ZeroCurOPA;          // 电流零漂
    volatile uint16_t  VolTotalKi;          // 电芯总压校准K
    volatile uint16_t  VolPackKi;           // PACK压校准K
    
}_CALIB_INFO_T;


typedef struct
{
    volatile uint16_t CellVoltage[CELL_NUM]; 
    volatile uint8_t CellVoltageMaxIndex;
    volatile uint8_t CellVoltageMinIndex;
    volatile uint16_t CellVoltageAvg;
    
    volatile uint32_t BatteryVoltage;   
    volatile uint16_t ChargerVoltage;
	volatile uint16_t StakVoltage;
	volatile uint16_t PackVoltage;
	volatile uint16_t LdVoltage;

    volatile int32_t Current;
    volatile uint32_t ChargeCurrent;
    volatile uint32_t DisChargeCurrent;
    
    volatile uint16_t PackNtcK[PACK_NTC_NUM];
    volatile uint8_t PackNtcMaxIndex;
    volatile uint8_t PackNtcMinIndex;
//    volatile uint16_t PackNtcKAvg;
    
    volatile uint8_t MosNtcMaxIndex;
    volatile uint8_t MosNtcMinIndex;
    volatile uint16_t MosNtcK[MOS_NTC_NUM];

    volatile uint16_t BalRNtcK;
	volatile uint16_t PreRNtcK;
	volatile uint16_t EnvirNtcK;    //环境温度

    volatile uint16_t LmtChgCur;
	volatile uint16_t LmtChgVolt;
	volatile uint16_t LmtDisCur;    //环境温度
    volatile uint32_t OverChgCur;
	
    volatile uint8_t TempValid;
    volatile uint8_t BatValidFlag;
    
}_BMS_DATA_INFO_T;

typedef struct
{
    volatile uint8_t B0Chg          : 8;
    volatile uint8_t B1Dis       	: 8;
    volatile uint8_t B2SysErr       : 8;
    volatile uint8_t B3MosSta       : 8;
   volatile uint8_t  B4Ext2         : 8;
	volatile uint8_t B5Ext2         : 8;
    #if(MUL_BAG_ENABLE == 1)
    uint8_t DisProt               : 8;    /* Byte1 */
    uint8_t ChgProt               : 8;    /* Byte2 */
//    uint8_t HardFault             : 8;    /* Byte3 */
//    uint16_t BmsState             : 16;	 /* Byte4-5 */
//    uint8_t InputState            : 8;    /* Byte6 */
//    uint8_t FunSafety			 : 8;	 /* Byte7 */
//    uint8_t ExtState			 	 : 8;	 /* Byte8 */
    #endif
} StatusByte;

typedef struct
{
	// B0Chg status
	volatile uint8_t ChgFull			: 1;	// 满充状态         1: 满充         0: 未满充
	volatile uint8_t ChgOverVol         : 1;    // 充电过压
	//volatile uint8_t PChgOverT          : 1;    // 预充超时
	volatile uint8_t ChgOverNtc0        : 1;    // 充电过温0         1: 充电过温     0: 未过温
	volatile uint8_t ChgOverNtc         : 1;    // 充电过温         1: 充电过温     0: 未过温

	volatile uint8_t ChgUnderNtc        : 1;    // 充电低温状态         1: 充电欠温     0: 未欠温
	volatile uint8_t ChgOverCur         : 1;    // 充电过流状态         1: 过流         0: 未过流
	volatile uint8_t DiffVolt           : 1;    // 压差过大           	: 1;    
	volatile uint8_t PreChgOverCur   	: 1;    //预充电过流

	// B1Dis status
	volatile uint8_t DisUnderVol        : 1;    // 放电欠压状态         1: 放电欠压     0: 未欠压
	volatile uint8_t DisOverNtc         : 1;    // 放电过温状态         1: 放电过温     0: 未过温
	volatile uint8_t DisUnderNtc        : 1;    // 放电欠温状态         1: 放电欠温     0: 未欠温
	volatile uint8_t MosOverNtc         : 1;    // MOS过温状态          1: MOS过温      0: 未过温

	//volatile uint8_t BalOverNtc	        : 1;   	//均衡电阻过温
	volatile uint8_t DisOverNtc0       : 1;    // 放电过温状态 0 
	volatile uint8_t DisOverCur         : 1;    // 放电过流状态         1: 放电过流     0: 未过流
	volatile uint8_t DisShort           : 1;    // 放电短路状态         1: 短路         0: 未短路
	volatile uint8_t PreDisShort        : 1;    // 预放检测过流/短路    1: 有异常		0: 正常

	// B2SysErr status	
	volatile uint8_t AfeFail            : 1;    // 前端通讯超时         1: 超时故障     0: 未超时
	volatile uint8_t NtcFail            : 1;    // NTC故障状态          1: NTC故障      0: NTC正常
    volatile uint8_t BatError           : 1;    // 电芯故障状态         1: 电芯故障     0: 电芯正常
	volatile uint8_t MosNtcFail         : 1;    // MosNtc故障           1: MosNtc坏     0: MosNtc正常
	
	volatile uint8_t ChgMosErr          : 1;    // 充电MOS短路状态      1: 充电MOS短路  0:充电MOS正常
	volatile uint8_t DisMosErr          : 1;    // 放电MOS短路状态      1: 放电MOS短路  0:放电MOS正常
    volatile uint8_t FlashErr           : 1;    //Flash故障
	volatile uint8_t BalErr             : 1;     //均衡故障 
	// B3MosSta Mos status
	volatile uint8_t PreChgFlag          : 1;   //预留
	volatile uint8_t RTCFail             : 1;   //RTC故障
	volatile uint8_t McuIN               : 1;   //预留
	volatile uint8_t RxIN       		 : 1;   //预留
	
	volatile uint8_t DisDeepUV		    : 1;	// 深度过放			  1: 深度过放	0: 正常		
    volatile uint8_t ChgOCLock   		: 1;    // 充电过流锁定状态 		1: 锁定 		0:未锁定
	volatile uint8_t DisOCLock			: 1;	// 放电过流锁定状态 		1: 锁定 		0:未锁定
	volatile uint8_t ChgErr 		    : 1;    //预留
   

	//B4Ext2
	volatile uint8_t Cmos				: 1;	// 主充电Mos状态		1: 开启			0:关闭
	volatile uint8_t PCmos			    : 1;	// 预充电Mos状态		1: 开启			0:关闭
	volatile uint8_t Dmos				: 1;	// 主放电Mos状态		1: 开启			0:关闭
	volatile uint8_t PDmos			    : 1;	// 预放电Mos状态		1: 开启			0:
	
    volatile uint8_t KeyOn      	: 1;       //激活状态
    volatile uint8_t ChgIN      	: 1;       //充电插入
    volatile uint8_t Chg      		: 1;       //允许充电
    volatile uint8_t Dis      		: 1;       //允许放电

		//B5Ext2
	volatile uint8_t BqSleep        : 1;	//前端休眠
	volatile uint8_t HostChg        : 1;	//主控充电开关
	volatile uint8_t HostDis        : 1;	//主控放电开关
	volatile uint8_t RiseNtc		: 1;    //热失控   
	volatile uint8_t CurrId         : 1;	//电流ID
	volatile uint8_t shutdown       : 1;    //关机
	volatile uint8_t paraerr        : 1;    //并包错误
    volatile uint8_t bootflag       : 1;	//预留 
    #if(MUL_BAG_ENABLE == 1)
     /* Byte6 InputState */
	uint8_t DetIn_Test				: 1;
    uint8_t DetIn            : 1;    /* 电池包在位状态       1: 在位         0: 不在位 */ 
    uint8_t RSVD3        : 1;    /* 充电器插入状态       1: 插入         0: 移除 */
	uint8_t Active			: 1;    /* Key led状态          1: 电量显示     0: 不显示 */
    #endif
    
}StatusBit;

typedef union
{
	StatusByte Byte;
	StatusBit Bit;
}_BMS_STATE_INFO_T;


typedef union
{
	volatile uint16_t us;
    volatile uint8_t uc[2];
	struct 
	{
		volatile uint8_t DUT		: 1;	// 放电低温
		volatile uint8_t DOT		: 1;	// 放电过温
		volatile uint8_t DUV		: 1;	// 过放
		volatile uint8_t DOC		: 1;	// 放电过流
		
		volatile uint8_t PUV		: 1;	// pack过放
		volatile uint8_t MOT		: 1;	// mos过温
		volatile uint8_t DDV		: 1;	// 深度过放
        volatile uint8_t DDOT        : 1;   //深度过温

		volatile uint8_t CUT		: 1;	// 充电低温
		volatile uint8_t COT		: 1;	// 充电过温
		volatile uint8_t COV		: 1;	// 充电过压
		volatile uint8_t FCC		: 1;	// 满充

        volatile uint8_t POV		: 1;	// pack过充
        volatile uint8_t COC		: 1;	// 充电过流
        volatile uint8_t BAT		: 1;	//电芯故障永久只能手工清除
        volatile uint8_t FCV        : 1;    //浮充
	};
} _LOCK_STATE_INFO_T;

#define TBUART_TIMEOUT           500    //UART通信等待超时错误s

#if(MUL_BAG_ENABLE == 1)


typedef struct
{
    u32 VolStack; /*前端采集电芯总压*/
    u32 VolPack;  /*前端采集端口总压*/
    s32  cur;
    s32  cadc;
} MulBatData_T;
MainDef MulBatData_T mulBatData;

#pragma pack(1)						// 按1字节对齐
typedef struct
{
    u8 DisProt               : 8;    /* Byte1 */
    u8 ChgProt               : 8;    /* Byte2 */
    u8 HardFault             : 8;    /* Byte3 */
//    u16 BmsState             : 16;	 /* Byte4-5 */
//    u8 InputState            : 8;    /* Byte6 */
//    u8 FunSafety			 : 8;	 /* Byte7 */
//    u8 ExtState			 	 : 8;	 /* Byte8 */
} MulBagStatusByte;

typedef struct
{
    /* Byte1 DisProt */    
    u8 DisUV            : 1;    /* 放电过放状态         1: 过放         0: 未过放 */
    u8 DisDUV           : 1;    /* 放电深度过放状态     1: 深度过放     0: 未深度过放 */
    u8 DisOC          	: 1;    /* 放电过流状态    		1: 过流     	0: 未过流 */
    u8 DisOCL          	: 1;    /* 放电过流锁    		1: 过流     	0: 未过流 */
    //-------------------------------------------------------------------------------
    u8 DisSC            : 1;    /* 放电短路状态         1: 短路         0: 未短路 */    
    u8 DisOT        	: 1;    /* 放电过温状态     	1: 过温         0: 未过温 */   
    u8 DisUL            : 1;	/* 放电空载状态     	1: 空载         0: 正常   */
    u8 DisMOT			: 1;	/* MOS过温状态     		1: 过温         0: 未过温 */
    
    //==============================================================================
    
    /* Byte2 ChgProt */
    u8 ChgOV            : 1;    /* 充电过压状态         1: 充电过压     0: 未过压 */    
    u8 ChgOC            : 1;    /* 充电过流状态         1: 充电过流     0: 未过流 */
    u8 ChgTO       		: 1;    /* 充电超时状态         1: 超时         0: 未超时 */
    u8 ChgER            : 1;    /* 充电器故障           1: 故障         0: 正常 */
    //-------------------------------------------------------------------------------
    u8 ChgOT            : 1;    /* 充电过温状态         1: 充电过温     0: 未过温 */
    u8 ChgMOT           : 1;    /* 充电MOS过温状态     	1: 过温         0: 未过温 */    
    u8 ChgStop          : 1;    /* 充电停止状态   		1: 停止         0: 正常 */
    u8 ChgFC	        : 1;    /* 充电满充状态         1: 满充         0: 未满充 */  
    
	//===============================================================================
	
    /* Byte3 HardFault */
    u8 CellNtcErr       : 1;    /* 电芯NTC状态          1: NTC故障      0: 正常 */
    u8 MosNtcErr        : 1;    /* MOS NTC状态          1: NTC故障      0: 正常 */
    u8 AfeErr          	: 1;    /* AFE故障状态          1: 故障         0: 正常 */
	u8 CMosErr          : 1;    /* 充电MOS短路状态      1: 故障         0: 正常 */   
    //-------------------------------------------------------------------------------
    u8 VddErr           : 1;    /* Vdd电压状态          1: 故障         0: 正常   */    
    u8 BatErr           : 1;    /* 电芯故障状态         1: 电芯故障     0: 电芯正常 */
    u8 DMosErr          : 1;    /* 放电MOS短路状态      1: 故障         0: 正常 */
    u8 FetExErr			: 1;	/* 双包FET交互异常      1: 异常         0: 正常 */
	//===============================================================================

    /* Byte4-5 BmsState */
    u8 Dis              : 1;    /* 放电输出状态         1: 开启         0: 未开启 */		// 低8位
    u8 Chg              : 1;    /* 充电输出状态         1: 开启         0: 未开启 */
    u8 DsgAble			: 1;	/* 可放电状态			1；正常			0: 有保护 如果保护，则有充电电流延时置位允许*/
    u8 ChgAble     		: 1;	/* 可充电状态			1；正常			0: 有保护 如果保护，则有放电电流延时置位允许*/
    //-------------------------------------------------------------------------------
    u8 AfeDsg			: 1;	/* 前端放电MOS状态      1: 打开         0: 关闭   */
    u8 AfeChg     		: 1;	/* 前端充电MOS状态      1: 打开         0: 关闭   */
    u8 Dmos				: 1;	/* 主放电mos开启    	1: 开启         0: 未开启 */
	u8 PDmos			: 1;	/* 预放电mos开启       	1: 开启         0: 未开启 */
    //-------------------------------------------------------------------------------
        
    u8 PowerOff         : 1;    /* 关机请求             1: 请求         0: 未请求 */		// 高8位
    u8 ShutDown         : 1;    /* 强制关机状态         1: 请求         0: 未请求 */
    u8 Sleep 			: 1;	/* 休眠状态             1: 休眠         0: 未休眠 */
    u8 ChgOV2			: 1;
    //-------------------------------------------------------------------------------
    u8 Cmos				: 1;	/* 主充电mos开启     	1: 开启         0: 未开启 */
	u8 ChgCurWarn       : 1;	/* 有充电电流警告   	1:              0: 正常   */
    u8 CanTO			: 1;	/* 主板CAN通讯超时		1: 超时      	0: 正常 */
    u8 Rcv1				: 1;
    //===============================================================================    
    /* Byte6 InputState */
    u8 KeyOn            : 1;    /* Vlock开机状态        1: ON           0: OFF */  
    u8 DetIn            : 1;    /* 电池包在位状态       1: 在位         0: 不在位 */ 
    u8 ChgPlugin        : 1;    /* 充电器插入状态       1: 插入         0: 移除 */
	u8 Active			: 1;    /* Key led状态          1: 电量显示     0: 不显示 */
	//-------------------------------------------------------------------------------
	u8 LoadOn			: 1;	/* Afe检测负载接入    	1: 已接入了   	0: x-未知 */
	u8 LoadOff			: 1;	/* Afe检测负载移除     	1: 已移除了    	0: x-未知 */
	u8 DetIn_Test				: 1;
    u8 CanErr           : 1;     /*can总线异常*/

    //===============================================================================    
    /* Byte7 FunSafety */
    u8 FuseBlow         : 1;    /* Fuse主动熔断状态     1: ON           0: OFF */ 
    u8         			: 3;    /* 插入状态       		1: 插入         0: 移除 */
	//-------------------------------------------------------------------------------
    u8                  : 4;

    //===============================================================================    
    /* Byte8 ExtState */
    u8 Rcv2				: 1;
    u8 ExFLFail			: 1;
    u8 Rcv3				: 1;
    u8 Rcv4				: 1;
    //-------------------------------------------------------------------------------
    u8 CanAlone			: 1;	/* can状态       		1: 孤立         0: 运行 */
    u8         			: 3;    /* 插入状态       		1: 插入         0: 移除 */  
}MulBagStatusBit;

typedef union
{
    MulBagStatusByte Bytes;
    MulBagStatusBit Bits;
} BmsStatusMulBag_T;
MainDef BmsStatusMulBag_T MulBatStatus; // 本包使用
#pragma pack()						//  取消按1字节对齐
#endif

MainDef u8 ChargeMode;
MainDef volatile u16 TBUartTimer;     // UART通信等待超时错误
MainDef volatile u16 BWUartTimer;     // UART通信等待超时错误

MainDef volatile u8 MCUTestFlag;
MainDef volatile u32 MCUBQTimer;
MainDef volatile u16 MCUBQERRTimer;
MainDef volatile u32 MCURtcTimer;
MainDef volatile u16 MCURtcErrTimer;
MainDef volatile u32 MCUFlashTimer;
MainDef volatile u16 MCUFlashErrTimer;
MainDef volatile u8 NtcBatErrNum;
MainDef volatile u16 ChgStopCnt;
MainDef volatile u16 DisStopCnt;
MainDef volatile u16 DisStopCnt0;
MainDef volatile u8 balOrderCnt;
MainDef volatile u8 Chg_Cv_Flag;
MainDef volatile uint8_t DisCtrl_Step;
MainDef volatile uint8_t PreChgFlag;
MainDef volatile u32 TotalRunTime;
MainDef volatile u8 DchOcFlag;
MainDef volatile u8 ChgOcFlag;
MainDef volatile u8 ChgOverNtcFlag;
MainDef volatile u8 DchOverNtcFlag;

MainDef volatile u8 AfeShutdowndelay;

MainDef volatile u8 MainCtrl_SD;

MainDef volatile unsigned short CycleBak;

MainDef volatile unsigned short Check_QR;

MainDef u8 KeyWakeFlag;               //按键激活标志

MainDef _BMS_STATE_INFO_T BatStatus;
//MainDef _LOCK_STATE_INFO_T BatAlarmStates;
MainDef _BMS_DATA_INFO_T BmsData;
MainDef _RTC_TIME_T SystemRtcTime;
MainDef _SYSTEM_ID_T SystemID;
MainDef volatile u16 AppUpgradeTimer;
MainDef volatile uint8_t TimerRtcFlag;			// tick 1000 ms

MainDef u16 PackVol;
MainDef u32 OpaCur;
MainDef u8 BmsId;

// 并机使用
MainDef u16 Dis_Sleep_Cur_V;
MainDef u32 DisCurAvg;   
MainDef u32 ChgCurAvg;      			

MainDef u16 ShutDownTimer ;
MainDef u16 EnterSleepTimer;
MainDef u8  OrdSleepTimer;
MainDef u16 ComOverSleepTimer; 
MainDef u8 WakeUpFromPin;
MainDef u8 SleepOnMark;
MainDef u8 OvUnlockCnt;
MainDef u8 ChgCurLock; /*不能充电出现充电电流锁标记*/
MainDef u16 Dis_Sleep_Cur_V;
MainDef u8 SingleMosOnMark;/*单包开mos的标志，用于唤醒后不识别canerr直到id移除*/ // 没有赋值，暂未使用；

MainDef u8 AfeDmos;
MainDef u8 AfeCmos;

MainDef u16  ZnyTest1;
MainDef u16  ZnyTest2;
MainDef u16  ZnyTest3;
MainDef u16  ZnyTest4;
MainDef u16  ZnyTest5;
MainDef u16  LjhTest1;
MainDef u16  LjhTest2;
MainDef u16  LjhTest3;
MainDef u16  LjhTest4;
MainDef u16  LjhTest5;

typedef enum
{
	STA_OTA_NULL = 0,
	STA_OTA_RUNNING,
	STA_OTA_BOOT
}StateOta_E;
MainDef StateOta_E  EbikeOtaState;

#define BMS_IS_UPGRADING()  ( (EbikeOtaState==STA_OTA_BOOT)||(EbikeOtaState==STA_OTA_RUNNING)||(AppUpgradeTimer>0))
#define CHG_ONLY_OT_MASK		0x18
#define CHG_ONLY_OT_IVMASK		(~CHG_ONLY_OT_MASK)
#define CHG_ONLY_OT_STATE()		(((BatStatus.Byte.B0Chg!=0) && ((BatStatus.Byte.B0Chg&CHG_ONLY_OT_IVMASK)==0x00)) && (BatStatus.Byte.B2SysErr==0x00))
/* 时基 */
#define TIMEBASE_TICK       	1                       /* 单位: ms */
#define TIMEBASE_LOOP       	10                      /* 单位: ms */
#define TIMEBASE_LOAD       	10

#define UART_SEND_PERIOD        (1000/TIMEBASE_LOOP)

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __SYSTEMDEFS_H__ */

