/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : PowerCtrl.c
  Version       : Initial Draft
  Author        : 2615E
  Created       : 2023/3/13
  Last Modified :
  Description   : 电源掉电管理
  Function List :
              PowerOffCtrl
  History       :
  1.Date        : 2023/3/13
    Author      : 2615E
    Modification: Created file

*******************************************************************************/
#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "BmsCtrl.h"
#include "DataFlash.h"
#include "SocCalc.h"
#include "AfeFunctional.h"
#include "kc61304h.h"
#include "Event.h"
#include "Discharge.h"
#include "Charge.h"
#include "PowerCtrl.h"
/*****************************************************************************
 函 数 名  : PowerOffCtrl
 功能描述  : 关机执行，关闭前端负载检测功能-Eeprom存储-关机命令
 输入参数  :
 返 回 值  :
*****************************************************************************/
void PowerOffCtrl(void)
{
    static u16 shutdowncnt = 0, poweroffcnt = 0;
    uint8_t ret;

    if (false == BmsIsShutdown())
    {
        shutdowncnt = 0;
        poweroffcnt = 0;
        return;
    }
    if (poweroffcnt < 1000)
    {
        poweroffcnt++;
    }
    else
    {
        if((TBUartTimer >= TBUART_TIMEOUT - 50)||(BatStatus.Bit.ChgIN))
        {
			poweroffcnt = 0;
			BmsSetShutdown(false);
			parashutdown = 0;		

        }
    }

//    if ((TBUartTimer >= TBUART_TIMEOUT - 50) || (GET_KEY_DET() == 1)||GET_PDIS_INT()==1)
//    {
//        if (shutdowncnt)
//        {
//            shutdowncnt--;
//        }
//        return;
//    }
    
    if (shutdowncnt == 0)
    {

        SocDataTimingSave();
        ret = DataFlashStoreWrite();
        if (SUCCESS == ret)
        {
            shutdowncnt++;
        }
        HwClrWdt();
        DataLogUpdata(BMS_POWER_OFF);
    	AfeShutdowndelay = 200;
    }
    else
    {
        if (++shutdowncnt >= 320)/* 500*10ms 需要较长的时间等待wkup管脚掉电(800ms)，避免反复激活导致无法掉电 */
        {
			shutdowncnt = 320;
//			if(BmsData.PackVoltage < 5500)		
			{
				AfeSetPowerMode(2);				// 关机下电
			}
        }
	}
}


/************************ (C) Blueway Electronics Co. *****END OF FILE*********/



