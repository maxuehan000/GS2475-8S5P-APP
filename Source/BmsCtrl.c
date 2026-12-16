/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : BmsCtrl.c
  Version       : Initial Draft
  Author        : 2615E
  Created       : 2023/2/17
  Last Modified :
  Description   : 事件处理
  Function List :
  History       :
  1.Date        : 2023/2/17
    Author      : 2615E
    Modification: Created file

*******************************************************************************/
/* Define to Exported recursive inclusion ------------------------------------*/

/* function prototypes -------------------------------------------------------*/
#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "BmsCtrl.h"
#include "key.h"
#include "Board.h"
#include "AfeFunctional.h"
#include "DataFlash.h"
#include "Event.h"
//#include "UartBmsCom.h"
#include "SocCalc.h"
#if(MUL_BAG_ENABLE == 1)
#include "multican.h"
#endif
/*******************************************************************************/

#define PRE_DIS_DELAY					60		// 100*10ms

/* 温度与充电倍率关系 */
typedef struct
{
	uint16_t TempK;
	uint32_t Rate;
}_CHG_RATE_T;

#define FULL_RATE       100000          // 满倍率充电
#define LIMIT_PWM       10              // PWM充电
#define DELTA_CUR       1000            // 限流充电误差

const _CHG_RATE_T ChgRate[]= 
{
    {2731+0,   0},          // 0度之下倍率
    {2731+120,  12000},     // 0~12度的倍率
    {2731+350,  FULL_RATE}, // 12~35度的倍率
    {2731+550,  12000},     // 35~55度的倍率
    {2731+1200, 0},
};

/*******************************************************************************/
#define PRE_DIS_TIMER           50      /* 预放（未保护时）转主放延时	N*10ms */
#define PRE_CHG_LIMIT_CUR       5000    /* 限流压差 *mV */

volatile _WORK_STATE_T WorkState;
volatile _BMS_MODE_T BmsMode;
volatile uint16_t CurrentDuty;
volatile uint32_t CurrentRate;      // 当前充电倍率
volatile uint8_t EnChgRate;         // 倍率充电使能
volatile uint8_t EnChgWarnUp;       // 倍率充电软启动
volatile uint8_t parashutdown;

#if(MUL_BAG_ENABLE == 1)
static _SYS_STATE_T SystemState = SYSTEM_WORK;
static BMS_LOG_EVENT WarnState = LOG_NONE;
#endif

/*******************************************************************************
 ** @ function name : GetChgRate
 ** @ Description   : 倍率充电获取
 ** @ Input param   : void  
 ** @ Return Value  : 充电倍率
*******************************************************************************/
uint32_t GetChgRate(void)
{
    uint16_t i;
    uint16_t rateindex;
    uint16_t rateindexMin;
    
    static uint16_t lastrateindex = 0;
    static uint16_t cnt = 0;

    /* 出现高低温跨度问题时，按照最小倍率充电 */
    rateindex = 0;
    rateindexMin = 0;
	for( i = 0; i < (sizeof(ChgRate)/sizeof(_CHG_RATE_T)); i++ )
	{
        if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] < ChgRate[i].TempK)
        {
            rateindexMin = i;
            break;
        }
	}
	for( i = 0; i < (sizeof(ChgRate)/sizeof(_CHG_RATE_T)); i++ )
	{
        if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] < ChgRate[i].TempK)
        {
            rateindex = i;
            break;
        }
	}
    rateindex = (ChgRate[rateindex].Rate > ChgRate[rateindexMin].Rate)?(rateindexMin):(rateindex);

    /* 倍率切换增加延时 */
    if(rateindex != lastrateindex)
    {
        cnt++;
        if(cnt > 20 )
        {
            lastrateindex = rateindex;
        }
    }
    else
    {
        cnt = 0;
    }
    
	return ChgRate[lastrateindex].Rate;
    
}

void BmsChgRateCtrl(uint32_t rate)
{
    // ticks 10ms
    static uint16_t DelayCnt = 20;
    if(DelayCnt > 0)
    {
        DelayCnt--;
        return;
    }
    DelayCnt = 20;
    
    if(EnChgWarnUp == false)
    {
        DelayCnt = 50;
    }
    
    if(rate > BmsData.ChargeCurrent)
    {
        if((rate - BmsData.ChargeCurrent) > DELTA_CUR)
        {
            CurrentDuty =CurrentDuty + (rate-BmsData.ChargeCurrent)/100;
        }
        else
        {
            EnChgWarnUp = true;
        }
    }
    else
    {
        if((BmsData.ChargeCurrent - rate) > DELTA_CUR)
        {
            if(CurrentDuty > (BmsData.ChargeCurrent - rate)/100)
            {
                CurrentDuty = CurrentDuty - (BmsData.ChargeCurrent - rate)/100;
            }
            else
            {
                CurrentDuty = 0;
            }
        }
        else
        {
            EnChgWarnUp = true;
        }
    }
    if(CurrentDuty > PWM_CC_DUTY_100)
    {
        CurrentDuty = PWM_CC_DUTY_100;
    }
    if(CurrentDuty < PWM_CC_DUTY_1)
    {
        CurrentDuty = PWM_CC_DUTY_1;
    }
}


void BmsSetFactoryTest(uint8_t status)
{
    WorkState.factory = status;
}

uint8_t BmsIsFactoryTest(void)
{
    return WorkState.factory;
}

void BmsSetSleep(uint8_t status)
{
    WorkState.Sleep = status;
}

uint8_t BmsIsSleep(void)
{
    return WorkState.Sleep;
}

uint8_t BmsIsShutdown(void)

{
    return WorkState.shutdown;
}

void BmsSetShutdown(uint8_t status)
{    
     WorkState.shutdown = status;
	 BatStatus.Bit.shutdown = status;
     WorkState.normal = false;
}
#if 0
uint8_t BmsIsNormal(void)

{
    return WorkState.normal;
}

void BmsSetNormal(uint8_t status)

{
     WorkState.normal= status;
}
#endif
uint8_t BmsGetMode(void)
{
    return (BmsMode);
}
void BmsSetMode(_BMS_MODE_T value)
{
    BmsMode = value;
}

#if(MUL_BAG_ENABLE == 1)
_SYS_STATE_T BmsGetSystemState(void)
{
    return SystemState;
}
BMS_LOG_EVENT BmsGetWarnState(void)
{
	return WarnState;
}
#endif

void BmsInit(void)
{
	WorkState.uc= 0;            // initial state
	BmsMode = BMS_MODE_IDLE;    // Idle mode
	BatStatus.Byte.B0Chg= 0;
	BatStatus.Byte.B1Dis= 0;
	BatStatus.Byte.B2SysErr= 0;
	BatStatus.Byte.B3MosSta = 0;
	BatStatus.Byte.B4Ext2 = 0;
	BmsData.BatValidFlag = 0;
	CurrentDuty = 0;
	CurrentRate = 0;
	EnChgRate = false;
	
  BatStatus.Bit.HostDis = 1;
	BatStatus.Bit.HostChg = 0;  

	
	if(StoreData.lockStateInfo.COV||StoreData.lockStateInfo.FCC||StoreData.lockStateInfo.FCV||
	  StoreData.lockStateInfo.CUT||StoreData.lockStateInfo.COT||StoreData.lockStateInfo.POV)
	{
	    ChgStopCnt = 500;
	}
	if(StoreData.lockStateInfo.DOT||StoreData.lockStateInfo.DUT||StoreData.lockStateInfo.DDV||
	  StoreData.lockStateInfo.PUV||StoreData.lockStateInfo.DUV)
	{
	    DisStopCnt = 500;
	}	
}


 #if(MUL_BAG_ENABLE == 1)
/*****************************************************************************
 函 数 名  : BmstWarnCheck
 功能描述  : 检测BMS当期是否保护状态中
 输入参数  :
 返 回 值  :
*****************************************************************************/
static void BmstWarnCheck(void)
{
	WarnState = LOG_NONE;
	
	if(MulBatStatus.Bits.FuseBlow)
	{
		WarnState = LOG_FUSE_BURN;
		return;
	}
	
	if(MulBatStatus.Bits.ChgOV || MulBatStatus.Bits.ChgFC)
	{
		if(MulBatStatus.Bits.ChgPlugin)
		{
			WarnState = LOG_CELL_OV;
			return;
		}
	}
	if(MulBatStatus.Bits.DisUV)
	{
		WarnState = LOG_CELL_UV;
		return;
	}
	if(MulBatStatus.Bits.BatErr)
	{
		WarnState = LOG_CELL_ERR;
		return;
	}
	if(MulBatStatus.Bits.DisOC)
	{
		WarnState = LOG_DISG_OC;
		return;
	}
	if(MulBatStatus.Bits.ChgOC)
	{
		WarnState = LOG_CHG_OC;
		return;
	}
	if(MulBatStatus.Bits.DisSC)
	{
		WarnState = LOG_DISG_SC;
		return;
	}
	if(MulBatStatus.Bits.DisOT)
	{
		WarnState = LOG_DISG_OT;
		return;
	}
	if(MulBatStatus.Bits.ChgOT && MulBatStatus.Bits.ChgPlugin)
	{
		WarnState = LOG_CHG_OT;
		return;
	}
	if(MulBatStatus.Bits.ChgMOT && MulBatStatus.Bits.ChgPlugin)
	{
		WarnState = LOG_CHG_MOT;
		return;
	}
	if(MulBatStatus.Bits.DisMOT)
	{
		WarnState = LOG_DISG_MOT;
		return;
	}
	if(MulBatStatus.Bits.AfeErr)
	{
		WarnState = LOG_Afe_ERR;
		return;
	}
	if(MulBatStatus.Bits.CanErr)
	{
		WarnState = LOG_CAN_ERR;
		return;
	}
/*	if(BatStatus.Bits.xxx)
	{
		WarnState = LOG_EXFLASH_ERR;
		return;
	}		*/
	if(MulBatStatus.Bits.CellNtcErr)
	{
		WarnState = LOG_CELL_NTC_ERR;
		return;
	}
	if(MulBatStatus.Bits.MosNtcErr)
	{
		WarnState = LOG_MOS_NTC_ERR;
		return;
	}
			
	if(MulBatStatus.Bits.ChgER)
	{
		WarnState = LOG_CHG_ERR;
		return;
	}
/*	if(MulBatStatus.Bits.xxx)
	{
		WarnState = LOG_MUTI_ERR;
		return;
	}	*/
}
#endif


void BmsModeCheck(void)
{
    static uint8_t dsgCount = 0;
    static uint8_t chgCount = 0;
    static uint8_t idleCount = 0;
    static uint16_t shutdownCount = 0;

	/* 故障状态识别,进入深度休眠->掉电 */
	/* 深度过放后 充电器没有介入，进入深度休眠->掉电 */
	/* 放电过流锁定 充电器没有介入，进入深度休眠->掉电 */
    shutdownCount++;
	if (((BatStatus.Bit.AfeFail) || (BatStatus.Bit.BatError) || (BatStatus.Bit.DisUnderVol) //|| (BatStatus.Bit.ChgMosErr)
        || (BatStatus.Bit.NtcFail) || (BatStatus.Bit.MosNtcFail) || (BatStatus.Bit.DisMosErr)
		||(BatStatus.Bit.DisDeepUV) ||(BatStatus.Bit.DisOCLock)/*||(BatStatus.Bit.ChgOCLock)*/)
		&&(!BatStatus.Bit.ChgIN))
//    if (((BatStatus.Bit.DisUnderVol)||(BatStatus.Bit.DisDeepUV))
//		&&(!BatStatus.Bit.ChgIN))
	{
		if (shutdownCount >= BMS_SHUTDOWN_DELAY) 
		{
			BmsSetShutdown(true);
		}
	}
	else
	{
		shutdownCount = 0;
	}

    idleCount++;
    if((BmsData.ChargeCurrent >= BMS_IDLE_CUR_DET)
    ||(BmsData.DisChargeCurrent >= BMS_DSG_CURR_DET))
    {
       idleCount = 0;
    }
    if(idleCount > BMS_STA_CUR_DET)
    {
        BmsSetMode(BMS_MODE_IDLE);
    }

    dsgCount++;
    if(BmsData.DisChargeCurrent < BMS_DSG_CURR_DET)
    {
       dsgCount = 0;
    }
    if(dsgCount > BMS_STA_CUR_DET)
    {
       BmsSetMode(BMS_MODE_DSG);
    }

    chgCount++;
    if(BmsData.ChargeCurrent < BMS_CHG_CURR_DET)
    {
       chgCount = 0;
    }
    if(chgCount > BMS_STA_CUR_DET)
    {
       BmsSetMode(BMS_MODE_CHG);
    }
    
    if(BmsIsShutdown())
    {
    	BmsSetMode(BMS_MODE_SHUTDOWN);
    }
    
    #if(MUL_BAG_ENABLE == 1)
     ////////////////////////////////////////////////////////
    SystemState = SYSTEM_WORK;

    if (MulBatStatus.Bytes.HardFault)
    {
    	SystemState = SYSTEM_FAULT;
    }
    else if (BMS_IS_UPGRADING())
    {
    	SystemState = SYSTEM_UPDATING;
    }
    else if(MulBatStatus.Bits.ChgPlugin)
    {
    	SystemState = SYSTEM_CHARGE_IN;
		if(MulBatStatus.Bits.ChgOV || MulBatStatus.Bits.ChgFC)
    	{
    		SystemState = SYSTEM_FULL_CHARGE;
    	}
    	else if(MulBatStatus.Bits.ChgOC || MulBatStatus.Bits.ChgTO || MulBatStatus.Bits.ChgER)
    	{
    		SystemState = SYSTEM_CHARGE_FAIL;
    	}
    	else if (BmsGetMode() == BMS_MODE_CHG)
    	{
    		SystemState = SYSTEM_CHARGING;
    	}
    	else if (BmsGetMode() == BMS_MODE_DSG)
    	{
    		SystemState = SYSTEM_DISCHARGING;
    	}
    }
    else
    {
    	if (BmsGetMode() == BMS_MODE_DSG)
    	{
    		SystemState = SYSTEM_DISCHARGING;
    	}
    	else if (MulBatStatus.Bits.Sleep == 1)
    	{
    		SystemState = SYSTEM_WORK;
    	}
    	else if (MulBatStatus.Bytes.DisProt)
    	{
    		SystemState = SYSTEM_DISCHARGE_FAIL;
    	}
    }
    #endif
}


/*****************************************************************************
 函 数 名  : BmsMosCheck
 功能描述  : MOS控制，根据工作模式和保护状态更新MosState
 输入参数  :
 返 回 值  :
*****************************************************************************/
void BmsMosCheck(void)
{
	static u8 PreDisStep = 0;
    static u16 PreDisTimer = 0;
    static u16 PreDisShortCnt1 = 0;
    
	if (!BmsData.BatValidFlag)
	{
		PreDisStep = 0;
		PreDisTimer = 0;
		return;
	}

	if(SleepOnMark == 0x5a)
	{
		if(BatStatus.Bit.Dis && BatStatus.Bit.Dmos)
		{
			PreDisStep = 2;										// 休眠唤醒后，跳过开预放mos,维持主放开启
		}
		SleepOnMark = 0;
	}
    if(SystemData.OTA_MOS_HoldStatus == 0x55) // 升级后，跳过预放，维持主放开启
    {
        PreDisStep = 2;	
        BatStatus.Bit.Dis = 1;
        AfeSetMosfet(ON_DSG);
    }  

	if (BatStatus.Bit.Dis)										// 放电输出状态
	{
		switch(PreDisStep)
		{
			case 0:
				/* 预放开启 */
				BatStatus.Bit.PDmos = 1;
                BatStatus.Bit.Dmos = 0;   
				
				if(PreDisTimer < 2)							// 前20ms不检测
				{
					PreDisShortCnt1 = 0;
				}
				else
				{
					if(BmsData.PackVoltage < PRE_DIS_SHORT_VOL)	// 总压小于5V判定为短路
					{
						PreDisShortCnt1++;
						
						if(PreDisShortCnt1 > 36)				// 360ms异常则报错
						{
							BatStatus.Bit.DisShort = 1;
							BatStatus.Bit.DisOverCur = 1;
							BatStatus.Bit.PDmos = 0;
							BatStatus.Bit.Dmos = 0;
							PreDisTimer = 0;
						}
					}
				}
    		#if(MUL_BAG_ENABLE == 1)
				if(ReadMtOutputState() == 1)				// 检测到外部已开启放电,直接转主放电Mos
				{
					BatStatus.Bit.Dmos = 1;					// 开启主放Mos
					PreDisTimer = PRE_DIS_DELAY;
				}
    		#endif  
            #if(MUL_BAG_ENABLE == 1)
                if(MtBmsAllow.bit.DisMosAllow)  //并包项目，要等并包允许打开mos才开始计时，否则实际mos未打开，会误报预防异常     
            #endif  
                {
                    PreDisTimer++;
                }
                
				if(PreDisTimer > PRE_DIS_DELAY)
				{
					PreDisStep = 1;
					PreDisShortCnt1 = 0;
				}
				break;

			case 1:
				/* 先保持主放Mos和预放Mos都开启100ms */
				BatStatus.Bit.PDmos = 1;
				BatStatus.Bit.Dmos = 1;
				PreDisTimer++;
				if(PreDisTimer > PRE_DIS_DELAY + 10)
				{
					PreDisStep = 2;
					PreDisTimer = 0;
				}
				break;

			case 2:
				/* 延迟100ms后关预放Mos,维持主放Mos开 */
				BatStatus.Bit.PDmos = 0;
				BatStatus.Bit.Dmos = 1;
				break;

			default:
				PreDisStep = 0;
				PreDisTimer = 0;
				BatStatus.Bit.PDmos = 0;
				BatStatus.Bit.Dmos = 0;
				break;
		}
	}
	else
	{
		PreDisStep = 0;
		PreDisTimer = 0;
		BatStatus.Bit.PDmos = 0;
		BatStatus.Bit.Dmos = 0;
		PreDisShortCnt1 = 0;
	}

	if ((BmsGetMode() == BMS_MODE_CHG) && BatStatus.Bit.Chg)	// 充电时，强制开放电Mos
	{
		BatStatus.Bit.Dmos = 1;
	}
	if ((BmsGetMode() == BMS_MODE_DSG) && BatStatus.Bit.Dis)	// 放电时，强制开充电Mos
	{
		BatStatus.Bit.Cmos = 1;
	} 
	else if (1 == BatStatus.Bit.Chg)									// 充电输出状态
	{
		BatStatus.Bit.Cmos = 1;
	}
	else
	{
		BatStatus.Bit.Cmos = 0;
	}

//#if(MUL_BAG_ENABLE == 1)	
//	if(BatStatus.Bit.PDmos || BatStatus.Bit.Dmos)
//	{
//		MulBatStatus.Bits.DsgAble = 1;
//	}
//	else
//	{
//		MulBatStatus.Bits.DsgAble = 0;
//	}
//	
//	if(BatStatus.Bit.Cmos)
//	{
//		MulBatStatus.Bits.ChgAble = 1;
//	}
//	else
//	{
//		MulBatStatus.Bits.ChgAble = 0;
//	}
//#endif    
}

/*****************************************************************************
 函 数 名  : BmsMosCtrl
 功能描述  : BMS控制MOS
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void BmsSchedule(void)
{
    BmsModeCheck();

	BmsMosCheck();				// MOS控制

    #if(MUL_BAG_ENABLE == 1)
    BmstWarnCheck();			// BMS故障状态检测查询
    #endif
}

/************************ (C) Blueway Electronics Co. *****END OF FILE*********/


