/******************************************************************************

                  版权所有 (C), 2001-2016, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : key.c
  版 本 号   : 初稿
  作    者   : HuangBingQuan
  生成日期   : 2017年1月6日 星期五
  最近修改   :
  功能描述   : 按键识别C源文件
  函数列表   :
  修改历史   :
  1.日    期   : 2017年1月6日 星期五
    作    者   : HuangBingQuan
    修改内容   : 创建文件

******************************************************************************/

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "Board.h"
#include "key.h"
#include "Event.h"
#include "SystemDefs.h"
#include "BmsCtrl.h"
//#include "Buzzer.h"
//#include "UartBmsCom.h"
#include "AfeFunctional.h"
#include "kc61304h.h"
#include "SocCalc.h"

 _ONLINE_STATE_T OnlineState;
void HostOnlineSet(uint8_t val)
{
    OnlineState.host= val;
}
uint8_t HostIsOnline(void)
{
    return OnlineState.host;      // 主控在线
}
void EventManage(void)
{
    static uint8_t ChgInFlag=0;
//	static uint8_t DebugLedCnt = 0;
//	static uint16_t LedOffCnt=0;
	uint8_t keyBits;
	
    /* 充电器激活 */
    if((BatStatus.Bit.ChgIN == 1) && !ChgInFlag)
    {
       ChgInFlag = 1;
        if(!BatStatus.Bit.KeyOn)
		{
		   BatStatus.Bit.KeyOn = 1;
			BmsSetShutdown(false);
			parashutdown = 0;
//		   EventNormal();
        } 	   
    }
#if 1	
		static uint8_t StartRxIn = 0;
	/* 通讯激活 */
    if(HostIsOnline()&&!BatStatus.Bit.RxIN&&!StartRxIn)
	{
	    StartRxIn = 1;
        if(!BatStatus.Bit.KeyOn)
		{
		   BatStatus.Bit.KeyOn = 1;
		   BatStatus.Bit.RxIN = 1;
			BmsSetShutdown(false);
			parashutdown = 0;
//		   EventNormal();
        }   
	}
#endif	
	keyBits = KeyScan();
    /* 按键激活*/
	if(keyBits==KEY_SHORT)
	{
        if(!BatStatus.Bit.KeyOn)
		{
		#if(MUL_BAG_ENABLE == 1)
			BatStatus.Bit.Active = 1;
		#endif
			BatStatus.Bit.KeyOn = 1;
			BmsSetShutdown(false);
			parashutdown = 0;
//		   EventNormal();
        }
		else
		{
			if((MainCtrl_SD == 0)&&(true == BmsIsShutdown()))
			{
				BmsSetShutdown(false);
				parashutdown = 0;
//				EventNormal();
				//AfeStartCheck();
			}
		}
	}
	else if(keyBits==KEY_LONG)
	{
        if(BatStatus.Bit.KeyOn)
		{
		   BatStatus.Bit.KeyOn = 0;
		   BmsSetShutdown(true);
			 parashutdown = 1;
        }
	}	
//  DebugLedCnt++;
//  if(BatStatus.Bit.KeyOn)  // 按键无效，不能关；20260325
//  {
//        LedOffCnt = 0;
//        if (SocAhCnt.SocDis < 100) 
//        {
//            if(DebugLedCnt < 50)
//            {
//                SYS_LED_ON();
//            }
//            else if(DebugLedCnt < 100)
//            {
//                SYS_LED_OFF();
//            }
//            else
//            {
//                DebugLedCnt = 0;
//            }	      
//        }
//        else
//        {
//            SYS_LED_ON();
//        }
//    }
//  else
//  {     
//	LedOffCnt++;
//	if(LedOffCnt > 250)
//	{
//		SYS_LED_OFF(); 
//		if(BmsData.ChargerVoltage < 16000)
//		{
//			BmsSetShutdown(true);
//			parashutdown = 1;
//		}	
//	}
//  }	
}


