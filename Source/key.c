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
#include "BmsCtrl.h"
#include "AdcConvert.h"
//#include "Buzzer.h"
#if(MUL_BAG_ENABLE == 1)
#include "multican.h"
#endif
#include "SocCalc.h"

#define KEY_SWITCH_SWAP_DELAY		8		// swap switch counter

#define KEY_PRESS_DELAY             5       /* 按键按下检测时长: 50ms */
#define KEY_RELEASE_DELAY           10       /* 按键释放检测时长: 100ms */

typedef struct
{
    u8 ReleaseCnt;
    u8 ReleaseFlag;
//    u8 PressFlag;
    u16 PressTime;
    u16 PressCnt;

} KEY_TYPE;
KEY_TYPE KeyOnOff = {0};
KEY_TYPE PresIn = {0}; 

/*****************************************************************************
 函 数 名  : KeyPressCheck
 功能描述  : 按键按下状态检测
 输入参数  : 对应按键结构体变量指针
 返 回 值  : 1:按键按下状态触发, 0:其他
*****************************************************************************/
u8 KeyPressCheck(KEY_TYPE *Key)
{
    Key->ReleaseCnt = 0;

    if(Key->ReleaseFlag == 1)
    {
        Key->PressCnt++;

        if(Key->PressCnt >= Key->PressTime)
        {
            //  Key->PressFlag = 1;
            Key->ReleaseFlag = 0;
            return 1;
        }
    }

    return 0;
}
/*****************************************************************************
 函 数 名  : KeyReleaseCheck
 功能描述  : 按键松开状态检测
 输入参数  : 对应按键结构体变量指针
 返 回 值  : 1:按键松开状态触发, 0:其他
*****************************************************************************/
u8 KeyReleaseCheck(KEY_TYPE *Key)
{
    Key->PressCnt = 0;

    if(Key->ReleaseFlag == 0)
    {
        Key->ReleaseCnt++;

        if(Key->ReleaseCnt >= KEY_RELEASE_DELAY)
        {
            Key->ReleaseFlag = 1;
            //  Key->PressFlag = 0;
            return 1;
        }
    }

    return 0;
}

void KeyInit(void)
{
#ifdef MCUID_MODEULE
	GetUID((uint8_t *)&SystemID.UID);        // 读取MCU系列产品内置的唯一设备序列号
	SystemID.McuID = 0xFFFF;
#endif
    SYS_LED_OFF();
}


#ifdef MCUID_MODEULE
uint8_t McuIdGetPinState(void)
{
	uint8_t result;

	result = 0;
	
	if(GET_MCU_ID1())
	{
		result |= 0x01;
	}
	if(GET_MCU_ID2())
	{
		result |= 0x02;
	}
	if(GET_MCU_ID3())
	{
		result |= 0x04;
	}
	if(GET_MCU_ID4())
	{
		result |= 0x08;
	}

	return result;
}

uint8_t  McuIDScan(void)
{
	static uint8_t highCount = 0;
    uint8_t tempID;
    uint8_t ret;

    ret = false;
    tempID = McuIdGetPinState();
	if(SystemID.McuID != tempID)	// release or no press
	{
		if(highCount < KEY_SWITCH_SWAP_DELAY)
		{
			highCount += 1;
		}
		else if(highCount == KEY_SWITCH_SWAP_DELAY)
		{
			SystemID.McuID = tempID;
            ret = true;
			highCount = KEY_SWITCH_SWAP_DELAY + 1;
		}
		else
		{
			// do nothing
		}
	}
    else
    {
        highCount = 0;
    }
    return ret;
}
#endif
#if 1

#define KEY_OPEN_TIME  300
#define KEY_SHUT_TIME  1000

#define KEY_FRIST_DELAY				8		// frist press delay counter
#define KEY_SECOND_DELAY			20//300		// continue press key counter
#define KEY_MAX_DELAY				1000//600


uint8_t KeyScan(void)
{
	uint8_t result;
	uint8_t keyBits;
	static uint8_t pressCount = 0;
	static uint8_t releaseCount = 0;
	static uint16_t keyCount = 0;
	static uint8_t confirmCount = 0;
	static uint8_t CtrlSDCnt = 0;
    
	if(0 == BmsData.BatValidFlag)
    {
  ///	return 0;
    }

	keyBits = GET_KEY_DET();
	if(keyBits == 0)
	{
	    KeyWakeFlag = 0;
		pressCount = 0;
		if(releaseCount < KEY_RELEASE_DELAY)
		{
			releaseCount += 1;
		}

		if(++CtrlSDCnt > 50)
		{
			MainCtrl_SD = 0;
		}
	}
	else
	{
		releaseCount = 0;
		CtrlSDCnt = 0;
		
		if(KeyWakeFlag)
		{
		
		}
		else if(pressCount < KEY_PRESS_DELAY)
		{
			pressCount += 1;
		}
	}

	if(releaseCount == KEY_RELEASE_DELAY)
	{
		if(confirmCount != 0)
		{
		    if(keyCount < KEY_SECOND_DELAY)
            {
				result = KEY_MILD;
            }      
			keyCount = 0;
			confirmCount = 0;
		}
	}

	if(pressCount == KEY_PRESS_DELAY)
	{
		if(confirmCount < 0xFF)
		{
			confirmCount += 1;
		}
		if(keyCount < KEY_MAX_DELAY)
		{
			keyCount += 1;
            if(keyCount  == KEY_SECOND_DELAY)
			{
				result = KEY_SHORT;
                #if(MUL_BAG_ENABLE == 1)
                BatStatus.Bit.Active = 1;
                #endif
			}
			if(keyCount == KEY_MAX_DELAY)
			{
				result = KEY_LONG;
                #if(MUL_BAG_ENABLE == 1)
                BatStatus.Bit.Active = 0;
                #endif
			}
		}
	}
    #if(MUL_BAG_ENABLE == 1)
    // 双包使用
    if(MulBatStatus.Bits.ChgPlugin && ReadMtChgPluginState())				// 充电不检测按键，避免高压包误判充电器
    {
    	BatStatus.Bit.Active = 1;
    }
    DetCheck();
    BatStatus.Bit.DetIn = GetDetId()>0? 1: 0;		
    #endif
    Update_4LEDs(SocAhCnt.SocDis); 
    return result;
}

#endif

#if(MUL_BAG_ENABLE == 1)
static u8 Bat_DetId = 0;
u8 Bat_DetId_ByCAN = 0;
/*****************************************************************************
 函 数 名  : DetCheck
 功能描述  : 在位信号检测
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void DetCheck(void)
{
    static u8 Idcount1 = 0;
    static u8 Idcount2 = 0;
    
    if(AdcGetIdNum() == 1)
    {
    	Idcount1++;
    	Idcount2 = 0;
    	if(Idcount1 > 30)
    	{
    		Bat_DetId = 1;
    	}
    }
    else if(AdcGetIdNum() == 2)
    {
    	Idcount2++;
    	Idcount1 = 0;
    	if(Idcount2 > 30)
    	{
//		#ifdef MY_ADDR_ID_2
    		Bat_DetId = 2;
//    	#else
//    		Bat_DetId = 1;
//    	#endif	
    	}
    }
    else
    {
    	Idcount1 = 0;
    	Idcount2 = 0;
        if(Bat_DetId_ByCAN == 0)
        {
           Bat_DetId = 0;
        }
    }
}

uint8_t  GetDetId(void)
{
    if(Bat_DetId_ByCAN > 0)
    {
        Bat_DetId = Bat_DetId_ByCAN;
    }
	return Bat_DetId;
}
#endif


void Update_4LEDs(uint8_t soc) 
{  // 红灯 ，小于100 闪；大于等于100，常亮；
   static uint16_t LedOffCnt=0;
    
   LedOffCnt++;
    #if 0
  if (soc <= 25) 
  {
//    SYS_LED_ON();
      GR1_LED_OFF();GR2_LED_OFF();GR3_LED_OFF();
  }
  else if (soc <= 50) 
  {
//    SYS_LED_ON(); 
      GR1_LED_ON();GR2_LED_OFF();GR3_LED_OFF();
  }
  else if (soc <= 75) 
  {
//    SYS_LED_ON();
      GR1_LED_ON();GR2_LED_ON();GR3_LED_OFF();
  }
  else 
  {
//   SYS_LED_ON(); 
      GR1_LED_ON();GR2_LED_ON();GR3_LED_ON();
  }
  #endif
    if (SocAhCnt.SocDis < 100) 
    {
        if(LedOffCnt < 50)
        {
            SYS_LED_ON();
        }
        else if(LedOffCnt < 100)
        {
            SYS_LED_OFF();
        }
        else
        {
            LedOffCnt = 0;
        }	
    }
    else 
    {
        SYS_LED_ON(); 
     }    
    
}


