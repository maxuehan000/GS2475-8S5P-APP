#include "n32l40x.h"
#include "SystemDefs.h"
#include "Calib.h" 
#include "DataFlash.h" 
#include "BatterCheck.h" 
#include "McuHal_N32L40X.h"
#include "AdcConvert.h"
#include "AfeFunctional.h"

int16_t ZeroCur;
#ifdef OPA_COC_EN
u16 OpaCurBias = 0;
#endif
void CalibZeroCurRun(s32 Current)
{
    static u8 cnt = 0;
    static s32 CurSum = 0;
    
    if(cnt++ < 8)
    {
        CurSum += Current;
    }
    else
    {
        ZeroCur = (s16)(CurSum/8);
        CurSum = 0;
        cnt = 0;
    }
}

uint8_t CalibZeroCurrent(_CALIB_INFO_T *calibinfo)
{
    uint8_t ret;

    ret = true;
    calibinfo->ZeroCurBias = ZeroCur;
    
    if((calibinfo->ZeroCurBias > CUR_ZERO_MAX) || (calibinfo->ZeroCurBias < (-CUR_ZERO_MAX)))
    {
        ret = false;
        calibinfo->ZeroCurBias = CUR_ZERO_DEFAULT;
    }
    return ret;
}

#ifdef OPA_COC_EN
uint8_t CalibCurBias(void)
{
	u8 i;
	u16 TempCur;

	OpaCurBias = 0;
	
	if(SystemData.calibInfo.ZeroCurOPA>CHG_CUR_ZERO_MAX || SystemData.calibInfo.ZeroCurOPA<CHG_CUR_ZERO_MIN)
	{
		for(i=0; i<8; i++)							// 读取放电零漂电流值
		{
            AdcGetConvertedValue();
            TempCur = AdcConvertedValue[ADC_INDEX_OPA_CUR];
//            AdcGetOpaCur();
			if((TempCur>CHG_CUR_ZERO_MAX) || (TempCur<CHG_CUR_ZERO_MIN))
			{
				TempCur = CHG_CUR_ZERO_DEFAULT;
			}
			OpaCurBias += TempCur;
			Delay1ms(2);
		}
	
		OpaCurBias = OpaCurBias>>3;
        SystemData.calibInfo.ZeroCurOPA = OpaCurBias;
        DataFlashSystemWrite(); 
	}
	OpaCurBias =  SystemData.calibInfo.ZeroCurOPA;
 return 0;
}

u16 CalibGetCurBias(void)
{
	return OpaCurBias;
}
#endif

uint8_t CalibInit(volatile _CALIB_INFO_T *calibinfo)
{
    uint8_t ret ;
    
    ret = true;
    if((calibinfo->ChargerVol < VOL_K_MIN) || (calibinfo->ChargerVol > VOL_K_MAX))
    {
        calibinfo->ChargerVol = VOL_K_DEFAULT;
        ret = false;
    }
        
    if((calibinfo->DisCur < CUR_K_MIN) || (calibinfo->DisCur > CUR_K_MAX))
    {
        calibinfo->DisCur = CUR_K_DEFAULT;
        ret = false;
    }
        
    if((calibinfo->ChgCur < CUR_K_MIN) ||( calibinfo->ChgCur > CUR_K_MAX))
    {
        SystemData.calibInfo.ChgCur = CUR_K_DEFAULT;
        ret = false;
    }

    if((calibinfo->ZeroCurBias > CUR_ZERO_MAX) || (calibinfo->ZeroCurBias < (-CUR_ZERO_MAX)))
    {
        calibinfo->ZeroCurBias = CUR_ZERO_DEFAULT;
        ret = false;
    }

    if((calibinfo->VolTotalKi < VOL_K_MIN) || (calibinfo->VolTotalKi > VOL_K_MAX))
    {
        calibinfo->VolTotalKi = VOL_K_DEFAULT;
        ret = false;
    }

    if((calibinfo->VolPackKi < VOL_K_MIN) || (calibinfo->VolPackKi > VOL_K_MAX))
    {
        calibinfo->VolPackKi = VOL_K_DEFAULT;
        ret = false;
    }
#ifdef OPA_COC_EN
    CalibCurBias();
#endif
    return ret;
}

void CalibInfoDefault(_CALIB_INFO_T *calibinfo)
{
    calibinfo->ChargerVol= VOL_K_DEFAULT;
    calibinfo->DisCur = CUR_K_DEFAULT;
    calibinfo->ChgCur = CUR_K_DEFAULT;
    calibinfo->ZeroCurBias = CUR_ZERO_DEFAULT;
    calibinfo->VolTotalKi = VOL_K_DEFAULT;
    calibinfo->VolPackKi  = VOL_K_DEFAULT;
}

/*****************************************************************************
 函 数 名  : CalibTotalVol
 功能描述  : 上位机下发真实总电压(mV)，由MCU进行电芯总电压(B+/B-)校准，确定校准K值
 输入参数  : uartbuf 4字节真实总电压(mV，大端)
 返 回 值  : 1 校准成功, 0 校准失败
*****************************************************************************/
uint8_t CalibTotalVol(u8 *uartbuf)
{
    uint8_t ret = 0;
    u32 vol_cal;

    vol_cal = ((u32)uartbuf[0] << 24);
    vol_cal += ((u32)uartbuf[1] << 16);
    vol_cal += ((u32)uartbuf[2] << 8);
    vol_cal += (u32)uartbuf[3];

    if (qcgChip.vbat <= 0)                 // 防止除零(AFE未采样到总压原始值)
    {
        return ret;
    }

    ret = 1;
    SystemData.calibInfo.VolTotalKi = (u16)(((u32)vol_cal * VOL_K_DEFAULT) / (u32)qcgChip.vbat);

    if (SystemData.calibInfo.VolTotalKi < VOL_K_MIN || SystemData.calibInfo.VolTotalKi > VOL_K_MAX)
    {
        ret = 0;
        SystemData.calibInfo.VolTotalKi = VOL_K_DEFAULT;
    }
    return ret;
}

/*****************************************************************************
 函 数 名  : CalibPackVol
 功能描述  : P+电压(PACK端, P+/P-)校准，确定校准K值
 输入参数  : uartbuf (保留, 标准值取当前总压)
 返 回 值  : 1 校准成功, 0 校准失败
*****************************************************************************/
uint8_t CalibPackVol(u8 *uartbuf)
{
    uint8_t ret = 0;
    s32 vol_cal, vol_ad, vol_diff;

    vol_cal = (s32)BmsData.BatteryVoltage;   // 标准值: 总压(mV)
    vol_ad  = qcgChip.vpack;                 // 待校准: PACK压原始采样(mV)

    if (vol_cal <= 0 || vol_ad <= 0)         // 防止除零/异常
    {
        return ret;
    }

    if (vol_cal >= vol_ad)
    {
        vol_diff = vol_cal - vol_ad;
    }
    else
    {
        vol_diff = vol_ad - vol_cal;
    }

    if (vol_diff > 2000)                     // 2000mV 校准误差上限
    {
        return ret;
    }

    ret = 1;
    SystemData.calibInfo.VolPackKi = (u16)(((u32)vol_cal * VOL_K_DEFAULT) / (u32)vol_ad);

    if (SystemData.calibInfo.VolPackKi < VOL_K_MIN || SystemData.calibInfo.VolPackKi > VOL_K_MAX)
    {
        ret = 0;
        SystemData.calibInfo.VolPackKi = VOL_K_DEFAULT;
    }
    return ret;
}


#if 0
/*****************************************************************************
 函 数 名  : BatCalib
 功能描述  : 上位机下发校准数据，由MCU进行电芯自校准，确定校准K值
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void BatCalib(void)
{
	u8 i;
	u16 Temp_Vol;
	u32 AdRead_Vol;

    for(i = 0; i < CELL_NUM; i++)
    {
    	// 串口读取到的电芯电压：
        Temp_Vol = ((u16)UartBuf[6 + i * 2] << 8) + UartBuf[7 + i * 2];											
        // Mcu AD采集换算到的电芯电压：
        AdRead_Vol = (u32)BatData.Vol[i] ;
        
        if((0 == i) || (CELL_NUM - 1 == i))													// 判断最低及最高节:200mv误差范围自检
        {
        	if(Temp_Vol > AdRead_Vol)
        	{
        		if(Temp_Vol > AdRead_Vol + 200)												// 实际值比AD读取值高200mV
        		{
        			FactoryData.KiCell[i]= 0xffff;
        			CalibNgFlag = 0;
        			break;
        		}
        	}
        	else
        	{
        		if(AdRead_Vol > Temp_Vol + 200)												// AD读取值比实际值高200mV
        		{
        			FactoryData.KiCell[i] = 0xffff ;
        			CalibNgFlag = 0;
        			break;
        		}
        	}
        }
        
		// 计算实际K值：
        FactoryData.KiCell[i] = (u16)((u32)Temp_Vol * 10000 / AdRead_Vol);
    }

    FlashReadPage((u8 *)&FactoryData, ADDR_BW_FAC, sizeof(FactoryData));
}

#endif


