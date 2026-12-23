/***
                                 _
                              _ooOoo_
                             o8888888o
                             88" . "88
                             (| -_- |)
                             O\  =  /O
                          ____/`---'\____
                        .'  \\|     |//  `.
                       /  \\|||  :  |||//  \
                      /  _||||| -:- |||||_  \
                      |   | \\\  -  /'| |   |
                      | \_|  `\`---'//  |_/ |
                      \  .-\__ `-. -'__/-.  /
                    ___`. .'  /--.--\  `. .'___
                 ."" '<  `.___\_<|>_/___.' _> \"".
                | | :  `- \`. ;`. _/; .'/ /  .' ; |
                \  \ `-.   \_\_`. _.'_/_/  -' _.' /
  ================-.`___`-.__\ \___  /__.-'_.'_.-'================
                              `=--=-'

                    佛祖保佑    		永无BUG
***/

/*****************************************************************************
 * Copyright (c) 2019, Nations Technologies Inc.
 *
 * All rights reserved.
 * ****************************************************************************
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * - Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the disclaimer below.
 *
 * Nations' name may not be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * DISCLAIMER: THIS SOFTWARE IS PROVIDED BY NATIONS "AS IS" AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT ARE
 * DISCLAIMED. IN NO EVENT SHALL NATIONS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * ****************************************************************************/

/**
 * @file main.c
 * @author Nations
 * @version v1.0.0
 *
 * @copyright Copyright (c) 2019, Nations Technologies Inc. All rights reserved.
 */

#define __MAIN_DEF__

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "I2cSoftware.h"
#include "gotoboot.h"
#include "SW_CAN_Protocol.h"
#include "CanApp.h"
#include "SleepCtrl.h"
#include "key.h"
#ifdef RTC_PCF85063A
//#include "PCF85063A.h"
#endif
#include "PCF85063A.h"
#include "UartDebug.h"
#include "AdcConvert.h"
#include "DataFlash.h"
//#include "Buzzer.h"
#include "AfeFunctional.h"
#include "UartHostCom.h"
//#include "UartBmsCom.h"
//#include "UartLcdCom.h"
#include "Discharge.h"
#include "Charge.h"
#include "BmsCtrl.h"
#include "BatterCheck.h"
#include "DataLog.h"
//#include "CanConfig.h"
#include "PowerCtrl.h"
#include "Event.h"
#include "SocCalc.h"
#include "ParaPack.h"
#if(MUL_BAG_ENABLE == 1)
#include "multican.h"
#include "candrv.h"
#include "AND_CAN_Protocol.h" 
#ifdef BWCANEXTID
#include "CanUpgradeBW.h"
#endif
#endif
#include "Calib.h"
/******************************************************************************/


volatile uint8_t TimerUartFlag;			// tick 1 ms
//volatile uint8_t TimerCanFlag;			// tick 1 ms

volatile uint8_t TimerKeyFlag;			// tick 10 ms
volatile uint8_t TimerAdcFlag;			// tick 10 ms
volatile uint8_t TimerAfeFlag;          // tick 10 ms
volatile uint8_t TimerBmsFlag;			// tick 10 ms

volatile uint8_t TimerPowerFlag;		// tick 100 ms
volatile uint8_t TimerDispalyFlag;		// tick 10 ms
volatile uint8_t TimerSleepFlag;		// tick 100 ms
volatile uint8_t TimerBootFlag;		    // tick 100 ms
volatile uint8_t TimerDataLogFlag;      // tick 100 ms
#if(MUL_BAG_ENABLE == 1)
volatile uint8_t TimerCan10msFlag;
#endif
volatile uint8_t TimerRtcFlag;			// tick 1000 ms
volatile uint8_t SocCalcTimer;

/*****************************************************************************
 函 数 名  : SysVarInit
 功能描述  : 系统变量初始化
 输入参数  :
 返 回 值  :
*****************************************************************************/
void SysVarInit(void)
{
    TimerPowerFlag = 0;
    TimerUartFlag = 0;
    //TimerCanFlag = 0;
    TimerKeyFlag = 0;
    TimerAdcFlag = 0;
    TimerAfeFlag = 0;
    TimerDispalyFlag = 0;
    TimerBmsFlag = 0;
    TimerRtcFlag = 0;
    TimerSleepFlag = 0;
    TimerBootFlag = 0;
    SocCalcTimer = 0;
    KeyWakeFlag = 0;
    UartLen = 0;
    UartCmdActFlag = 0;
    TBUartTimer = TBUART_TIMEOUT;
	  AppUpgradeTimer = 0;
 	  TimerSwCanFlag = 0;
	  GwCanLifeTime = 0;
}

/*****************************************************************************
 函 数 名  : TimeBaseManager 1ms
 功能描述  : 系统时钟定时器
 输入参数  :
 返 回 值  :
*****************************************************************************/
void TimeBaseManager(void)
{
    static uint16_t timeCount = 0;
    if (++timeCount >= 1000)
    {
        timeCount = 0;
    }
	if (AppUpgradeTimer > 0)
	{
		AppUpgradeTimer--;
	}
    TimerUartFlag = 1;					// 1 ms
    TimerSwCanFlag = 1;					// 1ms
    GwCanLifeTime++;
    switch (timeCount % 10)				// tick 10 ms
    {
        case 9:
            SocCalcTimer ++;
            break;

        case 8:
            UartDebugCnt++;
            break;

        case 7:
            TimerKeyFlag = 1;
            if (TBUartTimer > 0)
                TBUartTimer--;
            break;

        case 6:
            TimerDispalyFlag = 1;
            break;

        case 5:
            TimerBmsFlag = 1;
			//TimerDataLogFlag = 1;
            break;

        case 4:
			#if(MUL_BAG_ENABLE == 1)
				TimerCan10msFlag=1;
			#endif
			#ifdef BWCANEXTID
				UpgradeBwTimerCallBack(1);
			#endif
            TimerPowerFlag = 1;
           
            break;

        case 3:
            TimerAfeFlag = 1;
            break;

        case 2:
			if(AfeShutdowndelay)
				AfeShutdowndelay--;
            break;

        case 1:
            TimerAdcFlag = 1;
//				    SwCanTimeBaseCallBack();
					CanApp_CountCbk();
            break;

        default:
            break;
    }

    if ((timeCount % 10) == 0)			// 10 ms
    {
        switch ((timeCount / 10) % 10)	// tick 100 ms
        {
            case 9:
			//	#if(MUL_BAG_ENABLE == 1)
            //	TimerPowerFlag = 1;
			//	#endif
                break;

            case 8:
                break;

            case 7:
                break;

            case 6:
                TimerSleepFlag = 1;
                break;

            case 5:
                break;

            case 4:
                break;

            case 3:
                TimerDataLogFlag = 1;
                break;

            case 2:
                TimerBootFlag = 1;
                break;

            case 1:
                break;

            default:
                break;
        }
    }

    if (timeCount == 0)					// 1000 ms = 1 s
    {
        TimerRtcFlag = 1;
		TotalRunTime++;
    }
}


void PowerCtrl(void)
{
    // ticks 10ms
    if (TimerPowerFlag == 0)
    {
        return;
    }
    TimerPowerFlag -= 1;

    PowerOffCtrl();
}

void BootCtrl(void)
{
    // ticks 100ms
    if (TimerBootFlag == 0)
    {
        return;
    }
    TimerBootFlag -= 1;
#ifdef BWBOOT_JUDGE
    BootJudge();
#endif
    HosBootJudge();
//#ifdef BOOTBWCANLOADER
    BwCanBootGoto();
//#endif
    
    PortSWDInit();  //仿真引脚初始化为输出低电平
}
void SleepCtrl(void)
{
    // ticks 100ms
    if (TimerSleepFlag == 0)
    {
        return;
    }

    TimerSleepFlag = 0;
///	para_handle();				---->并包逻辑
    Sleep_Schedule();		
}

/*****************************************************************************
 函 数 名  : UartCtrl
 功能描述  : 通讯模块总接口
 输入参数  :
 返 回 值  :
*****************************************************************************/
void UartCtrl(void)
{
    /* Uart Ticks: 1 ms */
    if (TimerUartFlag == 0)
    {
        return;
    }
    TimerUartFlag = 0;

    UartBwCmdAct();
    GS_UartCtrl();
}

/*****************************************************************************
 函 数 名  : DisplayCtrl
 功能描述  : 通讯模块总接口
 输入参数  :
 返 回 值  :
*****************************************************************************/
void DisplayCtrl(void)
{
    // ticks 10ms
    if (TimerDispalyFlag == 0)
    {
        return;
    }

    TimerDispalyFlag = 0;
    //    LedDispaly();
}

void BmsCtrl(void)
{
    // ticks 10ms
    if (TimerBmsFlag == 0)
    {
        return;
    }
    TimerBmsFlag = 0;

//    Bat_TemperRiseCalc();

    WarningFun();

    BatCheck();

    DisProtcetCheck();

    ChgProtcetCheck();

    BmsSchedule();
    // ==== DBG: single-pack charge/discharge path diag (round-robin 4 segments) ====
    {
        static uint16_t dbgcnt = 0;
        static uint8_t  dbgseg = 0;
        extern uint16_t DisStopRet_reason;
        if (++dbgcnt >= 50)
        {
            dbgcnt = 0;
            UartResetDebug();
            switch(dbgseg)
            {
                case 0:
                    UartPutStringTo((uint8_t*)"[DIAG] Sgl=");
                    UartPutInt32To((int32_t)MulsingleMode, 10);
                    UartPutStringTo((uint8_t*)" Mode=");
                    UartPutInt32To((int32_t)BmsGetMode(), 10);
                    UartPutStringTo((uint8_t*)" V=");
                    UartPutInt32To((int32_t)BmsData.BatteryVoltage, 10);
                    UartPutStringTo((uint8_t*)" Dc=");
                    UartPutInt32To((int32_t)BmsData.DisChargeCurrent, 10);
                    UartPutStringTo((uint8_t*)" Cc=");
                    UartPutInt32To((int32_t)BmsData.ChargeCurrent, 10);
                    UartPutStringTo((uint8_t*)" VldV=");
                    UartPutInt32To((int32_t)BmsData.BatValidFlag, 10);
                    UartPutStringTo((uint8_t*)" VldT=");
                    UartPutInt32To((int32_t)BmsData.TempValid, 10);
                    UartPutStringTo((uint8_t*)" Key=");
                    UartPutInt32To((int32_t)BatStatus.Bit.KeyOn, 10);
                    UartPutStringTo((uint8_t*)" Det=");
                    UartPutInt32To((int32_t)BatStatus.Bit.DetIn, 10);
                    UartPutStringTo((uint8_t*)" ChgIN=");
                    UartPutInt32To((int32_t)BatStatus.Bit.ChgIN, 10);
                    break;
                case 1:
                    UartPutStringTo((uint8_t*)"[DIAG] Dsg Dis=");
                    UartPutInt32To((int32_t)BatStatus.Bit.Dis, 10);
                    UartPutStringTo((uint8_t*)" Dmos=");
                    UartPutInt32To((int32_t)BatStatus.Bit.Dmos, 10);
                    UartPutStringTo((uint8_t*)" PDmos=");
                    UartPutInt32To((int32_t)BatStatus.Bit.PDmos, 10);
                    UartPutStringTo((uint8_t*)" HostDis=");
                    UartPutInt32To((int32_t)BatStatus.Bit.HostDis, 10);
                    UartPutStringTo((uint8_t*)" StpRes=");
                    UartPutInt32To((int32_t)DisStopRet_reason, 16);
                    break;
                case 2:
                    UartPutStringTo((uint8_t*)"[DIAG] Chg Chg=");
                    UartPutInt32To((int32_t)BatStatus.Bit.Chg, 10);
                    UartPutStringTo((uint8_t*)" Cmos=");
                    UartPutInt32To((int32_t)BatStatus.Bit.Cmos, 10);
                    UartPutStringTo((uint8_t*)" PCmos=");
                    UartPutInt32To((int32_t)BatStatus.Bit.PCmos, 10);
                    UartPutStringTo((uint8_t*)" HostChg=");
                    UartPutInt32To((int32_t)BatStatus.Bit.HostChg, 10);
                    UartPutStringTo((uint8_t*)" ChgProt=");
                    UartPutInt32To((int32_t)MulBatStatus.Bytes.ChgProt, 16);
                    UartPutStringTo((uint8_t*)" DisProt=");
                    UartPutInt32To((int32_t)MulBatStatus.Bytes.DisProt, 16);
                    break;
                case 3:
                    UartPutStringTo((uint8_t*)"[DIAG] MtAllow=");
                    UartPutInt32To((int32_t)MtBmsAllow.byte, 16);
                    UartPutStringTo((uint8_t*)" AfeDsg=");
                    UartPutInt32To((int32_t)MulBatStatus.Bits.AfeDsg, 10);
                    UartPutStringTo((uint8_t*)" AfeChg=");
                    UartPutInt32To((int32_t)MulBatStatus.Bits.AfeChg, 10);
                    break;
                default:
                    break;
            }
            UartStartDebug();
            if (++dbgseg >= 4) dbgseg = 0;
        }
    }
}

void KeyCtrl(void)
{
    // ticks 10ms
    if (TimerKeyFlag == 0)
    {
        return;
    }
    TimerKeyFlag = 0;

    EventManage();
}

void AdcConvertCtrl(void)
{
    // ticks 10ms
    if (TimerAdcFlag == 0)
    {
        return;
    }

    TimerAdcFlag = 0;

    HwClrWdt();

    AdcGetConvertedValue();

    AdcTemperatureGet();

    AdcGetPackVol();

#ifdef OPA_COC_EN
    BatOpaCurUpdate();
#endif	
}

void AfeCtrl(void)
{
	// ticks 10ms
	if (!TimerAfeFlag)
	    return;
	TimerAfeFlag = 0;

    AfeSchedule();
}
#ifdef RTC_PCF85063A
void RtcCtrl(void)
{
    // ticks 500ms
    if (TimerRtcFlag == 0)
    {
        return;
    }

    TimerRtcFlag = 0;

    RtcGetTime();
}
#endif
void DataLogCtrl(void)
{
    // ticks 100ms
    if (TimerDataLogFlag == 0)
    {
        return;
    }
    TimerDataLogFlag = 0;

	#if 0
	static u16 logtestcnt = 0;
	logtestcnt++;
	if(logtestcnt>50)
	{
		DataLogUpdata(BMS_DATALOG_TEST);
		logtestcnt = 0;
	}
    #endif

    DataLogSchedule();
}

void SocCalc(void)
{
    if (SocCalcTimer < 25)
    {
        return;
    }
    SocCalcTimer = 0;


    if (!BmsData.BatValidFlag)
        return;

    /* SOC计算 */
    SOC_CalcFun();
}

/**
 * @brief   Main program
 */
int main(void)
{
	HwIntDisable();
    Delay1ms(1);
    HwIntDisable();
    HwMcuInit();
    Delay1ms(20);
    SysVarInit();
    HwIntEnable();
    AfeInit();
	DataFlashStoreRead();
    DataFlashSystemRead();
    AdcConvertStart();
    BmsInit();

    //KeyInit();
    Bootload_WriteUpgradeMark();
    if (!BatStatus.Bit.KeyOn)
    {
   /////    Bq76942_AllFet_Off();
   /////    AfeInit();
    }
	else
	{
		BmsData.BatValidFlag = 1;
		BmsData.TempValid = 1;
		UartBmsStatus.ParaDchenable = 1;
		UartBmsStatus.ParaChgenable = 1;
	}
#ifdef RTC_PCF85063A
 //   RtcInit();		----> No Use
#endif


#if(MUL_BAG_ENABLE == 1)
    #ifdef ADCOMPUTERIR
        BatIRInit();
    #endif
#endif
    SOC_Init();
    DataLogInit(); 
    StoreData.RestartCnt++;
#if(MUL_BAG_ENABLE == 1)
    HwCompInit();
    Dis_Sleep_Cur_V = DIS_SLEEP_CUR_MIN;
#endif
    CalibInit(&SystemData.calibInfo);
    

// SystemData.OTA_MOS_HoldStatus = 0x55;
//	BatStatus.Bit.KeyOn = 1;

    while (1)
    {
        PowerCtrl();
        AfeCtrl();
        BootCtrl();
        SocCalc();
        AdcConvertCtrl();
        SleepCtrl();
        KeyCtrl();
        BmsCtrl();
		UartCtrl();
#ifdef RTC_PCF85063A
		RtcCtrl();  	// ----> No Use
#endif
        DataLogCtrl(); 
#ifdef TIME_INCREMENT
        TimeCtrl();
#endif
	//	if(!StoreData.f_can_use)
	   {
	      SwCanCtrl();
#ifdef BWCANEXTID
	      UpgradeBWSchedule();
#endif
	   }      
#if(MUL_BAG_ENABLE == 1)
		CanCtrl();
#endif
#ifdef UART_DEBUG
		//UartDebug();  // close periodic debug print, keep UartPutStringTo usable
#endif
    }
}

#ifdef UART_DEBUG
/*****************************************************************************
 函 数 名  : UartDebug
 功能描述  : 调试信息打印
 输入参数  :
 返 回 值  :
*****************************************************************************/
void UartDebug(void)
{
    static u8 debugTask = 0;
//	uint32_t temp;
    if ((debugTask != 0) && (Tx_Flag == 0))				// 一段数据发送完毕
    {
    //	UartDebugCnt = UART_SEND_DELAY;
    }

    if (UartDebugCnt < UART_SEND_DELAY)
    {
		return;
    }

    UartDebugCnt = 0;
    UartResetDebug();

	debugTask = 0;
    switch (debugTask++)
    {
        case 0:
            UartPutStringTo((uint8_t *)"SD=");
            UartPutInt32To(BmsIsShutdown(), 10);
            UartPutStringTo((uint8_t *)" DDV=");
            UartPutInt32To(StoreData.lockStateInfo.DDV, 10);
            UartPutStringTo((uint8_t *)" DDUV=");
            UartPutInt32To(BatStatus.Bit.DisDeepUV, 10);
            UartPutStringTo((uint8_t *)" DUV=");
            UartPutInt32To(BatStatus.Bit.DisUnderVol, 10);
            UartPutStringTo((uint8_t *)" Dis=");
            UartPutInt32To(BatStatus.Bit.Dis, 10);
            UartPutStringTo((uint8_t *)" Dmos=");
            UartPutInt32To(BatStatus.Bit.Dmos, 10);
            UartPutStringTo((uint8_t *)" PDmos=");
            UartPutInt32To(BatStatus.Bit.PDmos, 10);
            UartPutStringTo((uint8_t *)" KeyOn=");
            UartPutInt32To(BatStatus.Bit.KeyOn, 10);
            UartPutStringTo((uint8_t *)" Mode=");
            UartPutInt32To(BmsGetMode(), 10);
            UartPutStringTo((uint8_t *)" Vmin=");
            UartPutInt32To(BmsData.CellVoltage[BmsData.CellVoltageMinIndex], 10);
            UartPutStringTo((uint8_t *)" VminIdx=");
            UartPutInt32To(BmsData.CellVoltageMinIndex, 10);
            UartPutStringTo((uint8_t *)" T=");
            UartPutInt32To(TBUartTimer, 10);
            UartPutStringTo((uint8_t *)"\r\n");
            break;

        case 1:
            UartPutInt32To(BatStatus.Bit.AfeFail, 10);
            UartPutStringTo((uint8_t *)" ");
            UartPutInt32To(BmsData.BatteryVoltage, 10);
            UartPutStringTo((uint8_t *)" ");
            UartPutInt32To(BmsData.CellVoltage[0], 10);
            UartPutStringTo((uint8_t *)" ");
            UartPutInt32To(BmsData.CellVoltage[1], 10);
            UartPutStringTo((uint8_t *)" ");
            break;
        case 2:
		//	UartPutInt32To(BmsData.CellVoltage[CellVoltageMaxIndex], 10);
            UartPutStringTo((uint8_t *)" ");
		//	UartPutInt32To(BmsData.CellVoltage[CellVoltageMinIndex], 10);
            UartPutStringTo((uint8_t *)" ");

            break;
        case 3:
			UartPutInt32To(BmsData.CellVoltage[1], 10);
            UartPutStringTo((uint8_t *)" ");
		//	UartPutInt32To(BmsData.CellVoltage[CellVoltageMaxIndex], 10);
            UartPutStringTo((uint8_t *)" ");
		//	UartPutInt32To(BmsData.CellVoltage[CellVoltageMinIndex], 10);
            UartPutStringTo((uint8_t *)" ");
            break;

        default:
            if (debugTask >= 4)
            {
                UartPutStringTo((uint8_t *)"\r\n");
                debugTask = 0;
            }

            break;
    }

    UartStartDebug();
}
#endif

#ifdef USE_FULL_ASSERT

/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param file pointer to the source file name
 * @param line assert_param error line source number
 */
void assert_failed(const uint8_t *expr, const uint8_t *file, uint32_t line)
{
    /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    /* Infinite loop */
    while (1)
    {
        printf("Wrong parameters value: file %s on line %d\r\n", file, line);
    }
}

#endif

/**
 * @}
 */

/**
 * @}
 */
