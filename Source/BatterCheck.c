
/*******************************************************************************
  * @file    BatterCheck.c
  * @author  Youzikun
  * @version V1.0.0
  * @date    2019-1-15
  * @brief
*******************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"

#include "BatterCheck.h"
#include "AfeFunctional.h"
#include "DataFlash.h"
#include "BmsCtrl.h"
#include "UartHostCom.h"
#include "Calib.h"   
#include "AdcConvert.h"  

int32_t Ac_BatOpaCurrent_i32 = 0;
/*****************************************************************************
 函 数 名  : BatCheck
 功能描述  : 电芯电压检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void BatCheck(void)
{
    static u8 LastMaxIndex = 0;
    static u8 LastMinIndex = 0;
    static u8 VolNumLock = 0;
    static u16 BatError1Timer = 0;                 // 电芯故障1检测计时器
    static u16 BatError2Timer = 0;                 // 电芯故障2检测计时器

    GS_DataUpdate();
    // 如未完成全部电芯电压采样，不进行电压、电量检测
    if((0 == BmsData.BatValidFlag)||(BatStatus.Bit.BatError))
    {
        LastMaxIndex = 0;
        LastMinIndex = 0;
        VolNumLock = 0;
        BatError1Timer = 0;
        BatError2Timer = 0;
        return;
    }
//	if(StoreData.lockStateInfo.BAT == 1)
	{
//	    BatStatus.Bit.BatError = 1;
	}

    /* 有效电芯检测: 最小值、最大值 */
    BatError1Timer++;
    BatError2Timer++;
    if((BmsData.CellVoltage[BmsData.CellVoltageMinIndex]> BAT_MIN_VALUE)
      && (BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] < BAT_MAX_VALUE))
    {
        BatError1Timer = 0;
    }

    if((BatError1Timer > BAT_ERROR1_DELAY)
	 &&(BmsData.CellVoltage[BmsData.CellVoltageMinIndex] > 0))	
    {
        if(!BatStatus.Bit.BatError)
        {
	        BatStatus.Bit.BatError = 1;
//			StoreData.lockStateInfo.BAT = 1;
	        DataLogUpdata(BMS_BATERROR);
        }
    }


#if 1
    /* 充电/静置: 压差保护 */
    //if ((BmsGetMode() != BMS_MODE_CHG)&&(BmsGetMode() != BMS_MODE_IDLE))
    //{
    //    VolNumLock = 0;
    //    BatError2Timer = 0;
    //}
    // 加入电压限制(在电芯末端时，压差较大)
    if(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] < BAT_VALID_VOL)
    {
        VolNumLock = 0;
        BatError2Timer = 0;
    }
    /* 电芯压差检测 */
    if(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] < (BmsData.CellVoltage[BmsData.CellVoltageMinIndex] + BAT_ERROR_VALUE))			/* 1V */
    {
        VolNumLock = 0;
        BatError2Timer = 0;
    }
    else
    {
        if(VolNumLock == 0)
        {
            VolNumLock = 1;
            LastMaxIndex = BmsData.CellVoltageMaxIndex;
            LastMinIndex = BmsData.CellVoltageMinIndex;
        }

        if(BmsData.CellVoltage[LastMaxIndex] < (BmsData.CellVoltage[LastMinIndex] + BAT_ERROR_VALUE))
        {
            VolNumLock = 0;
            BatError2Timer = 0;
        }
    }

    if(BatError2Timer > BAT_ERROR2_DELAY)
    {
        if(!BatStatus.Bit.DiffVolt)
        {
		   BatStatus.Bit.DiffVolt = 1;
           DataLogUpdata(BMS_DIFFVOLT);
        }
    }

#endif
}

#if(MUL_BAG_ENABLE == 1)
#ifdef OPA_COC_EN
//s32 QuickOpaCurGet(void)
//{
//    u32 AdData; 
//	s32 CurData;
//    AdData = ADRead(ADC_CCR_AD);
//    CurData = (s32)(OpaCurBias - AdData)*OPA_CUR_GAIN; 
//    AdData = ADRead(ADC_CCR_AD);
//    CurData += (s32)(OpaCurBias - AdData)*OPA_CUR_GAIN; 
//    return CurData>>1;
//}

#endif
s32 BatOpaCurGet(void)
{ 
	return Ac_BatOpaCurrent_i32;
}
#endif

#ifdef OPA_COC_EN
static u16 OpaCurZero;					// 电流零漂值
void BatOpaCurUpdate(void)
{
	static u16 CurFilter;
	u16 AdData;
	s16 CurData;

	if (OpaCurZero == 0)
	{
		OpaCurZero = CalibGetCurBias();
		CurFilter = OpaCurZero;
	}

    AdData = AdcConvertedValue[ADC_INDEX_OPA_CUR];;
    CurFilter = (CurFilter*7 + AdData)/8;

    CurData = (s16)(OpaCurZero - CurFilter);
    Ac_BatOpaCurrent_i32 = (s32)CurData*OPA_CUR_GAIN;
}
#endif
