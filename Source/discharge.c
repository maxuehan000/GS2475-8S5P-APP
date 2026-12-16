/*******************************************************************************
  * @file    DisCharge.c
  * @author  Youzikun
  * @version V1.0.0
  * @date    2019-1-15
  * @brief
*******************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include <string.h>

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "Board.h"
#include "DataFlash.h"

#include "Discharge.h"
#include "BatterCheck.h"
#include "AfeFunctional.h"
#include "BmsCtrl.h"
#include "kc61304h.h"
#include "BmsCtrl.h"
#include "SocCalc.h"
#include "Charge.h"
#include "SleepCtrl.h"
#include "ParaPack.h"
#if(MUL_BAG_ENABLE == 1)
#include "multican.h"
#endif
uint8_t DisOCLockCnt = 0;
uint8_t DisSOCLockCnt = 0;
uint8_t PreDisSOCLockCnt = 0;
// 20260828
bool RecordDmosCutOffReason = false;
uint16_t DisStopRet_reason = 0;

void DFET_MOS_Ctrl(uint8_t onoff)
{
#if 0
	if(0==BmsIsFactoryTest())
	{
	    if(onoff==1)
	    {
            AfeSetMosfet(ON_DSG) ;//	        PDSG_ON();  
			BatStatus.Bit.PDmos = 1;
	    }
		else{
            AfeSetMosfet(OFF_DSG) ;//	        PDSG_OFF();
			BatStatus.Bit.PDmos = 0;
		}
	}
#endif
}
#if 0
/*****************************************************************************
 函 数 名  : DisStart
 功能描述  : 开启放电
 输入参数  :
 返 回 值  :
 1:正常开机放电,需预放100ms
*****************************************************************************/
void DisStart(void)
{
    u8 ret = 0;
    if (ret == 0)
    {
        Delay10us(100);

        ret = Bq76942_AllFet_On();
        if (0 == ret)
        {
            BatStatus.Bit.Dis = 1;
        }
    }
}
#endif
/*****************************************************************************
 函 数 名  : DisStop
 功能描述  : 关闭放电
 输入参数  :
 返 回 值  :
*****************************************************************************/
void DisStop(void)
{
	BatStatus.Bit.Dis = 0;
}

#ifdef DISCUR_ENABLE
//****************************************************************************************//
#define SOF_FUN_ENABLE      1        //功能开关使能
#define SOF_FUN_DISABLE     0        //功能开关关闭

#define SOF_MAX_T_POINT      15//18    //功率电池数据表的温度点个数
#define SOF_MAX_T_POINT1     12
#define SOF_MAX_SOC_POINT    19//12    //功率电池数据表的SOC点个数
#define SOF_MAX_SOC_POINT1   5
#define SOF_MAX_VOLT_POINT   4     //计算功率时考虑电压修正的电压表电压个数
#define SOF_DCH_CUR_VOLT_MODIFY   SOF_FUN_DISABLE   //计算最大允许放电电流时考虑根据单体电压做修正的功能开关
#define SOF_DCH_CUR_ERR_MODIFY    SOF_FUN_DISABLE   //计算最大允许放电电流时考虑根据故障条件做修正的功能开关
#define SOF_FD_CUR_VOLT_MODIFY    SOF_FUN_DISABLE   //计算最大允许回馈电流时考虑根据单体电压做修正的功能开关
#define SOF_FD_CUR_ERR_MODIFY     SOF_FUN_DISABLE   //计算最大允许回馈电流时考虑根据故障条件做修正的功能开关
#define SOF_PLUSE_CUR_MODIFY      SOF_FUN_DISABLE   //计算最大允许脉冲电流功能开关
#define SOF_CALC_MAX_POWER        SOF_FUN_DISABLE    //计算最大允许功率（持续功率、脉冲功率）功能开关
#define SOF_USER_FUN              SOF_FUN_DISABLE    //用户自定义计算放电、回馈电流、功率功能


const u16 CnstDisCurArray[SOF_MAX_SOC_POINT][SOF_MAX_T_POINT] =
{
//-201,  -20,   -10,    0,   5,     10,  20,   25,   30,   40,   45,   50,   55, 59.1, 601    // 温度
    {0,    10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,   10, 0, }, // 0% soc
    {0,    30,   30,   30,   30,   30,   75,   75,   75,   75,   75,   50,   50,   50, 0, }, // 5% soc
    {0,    30,   30,   30,   75,   75,  100,  100,  100,  150,  100,   85,   55,   55, 0, }, // 10% soc
    {0,    30,   30,   50,   75,   75,  150,  150,  150,  200,  150,  100,   55,   55, 0, }, // 15% soc
    {0,    30,   45,   50,  100,  120,  150,  150,  180,  230,  180,  160,   75,   75, 0, }, // 20% soc
    {0,    45,   45,   75,  100,  120,  230,  230,  230,  230,  200,  180,   75,   75, 0, }, // 25% soc
    {0,    45,   60,   75,  100,  150,  250,  250,  250,  250,  230,  180,   75,   75, 0, }, // 30% soc
    {0,    50,   80,   80,  100,  150,  250,  250,  250,  250,  230,  180,  100,  100, 0, }, // 35% soc
    {0,    50,   80,   80,  100,  200,  250,  250,  250,  250,  230,  180,  100,  100, 0, }, // 40% soc
    {0,    65,   90,  100,  120,  200,  250,  250,  250,  250,  230,  180,  100,  100, 0, }, // 45% soc
    {0,    65,  100,  100,  120,  200,  250,  250,  250,  250,  230,  180,  100,  100, 0, }, // 50% soc
    {0,    65,  100,  120,  120,  220,  250,  250,  250,  250,  230,  180,  120,  120, 0, }, // 55% soc
    {0,    80,  110,  120,  150,  220,  250,  250,  250,  250,  230,  180,  120,  120, 0, }, // 60% soc
    {0,    80,  110,  120,  150,  220,  250,  250,  250,  250,  230,  200,  120,  120, 0, }, //65% soc
    {0,    80,  110,  120,  150,  220,  300,  300,  300,  300,  280,  200,  120,  120, 0, }, //70% soc
    {0,    80,  110,  150,  150,  220,  300,  300,  300,  300,  280,  200,  120,  120, 0, }, //75% soc
    {0,    80,  120,  150,  150,  250,  300,  300,  300,  300,  280,  200,  150,  150, 0, }, //80% soc
    {0,   100,  120,  150,  180,  250,  300,  300,  300,  300,  280,  200,  150,  150, 0, }, //85% soc
    {0,   100,  120,  150,  180,  250,  300,  300,  300,  300,  280,  200,  150,  150, 0, }, // 100% soc

};

/*
 * max last current of charge
 * unit is 0.1A
 */
const u16 CnstFeedbackCurArray[SOF_MAX_SOC_POINT1][SOF_MAX_T_POINT1] =
{
   //-0.1  1,  10,   11,  20,   21,   45,   46,	  50,   51,  59, 60.1,  				 // 温度
    {0,   50,  50,  120,  120,  180,  180,  120,  120,  50,  50,   0,}, // 0% soc
    {0,   50,  50,  120,  120,  180,  180,  120,  120,  50,  50,   0,}, // 5% soc
    {0,   50,  50,  120,  120,  180,  180,  120,  120,  50,  50,   0,}, //90% soc
    {0,   50,  50,  120,  120,  180,  180,  120,  120,  50,  50,   0,}, //95% soc
    {0,   50,  50,  120,  120,  180,  180,  120,  120,  50,  50,   0,}, // 100% soc

};

/*
 * temperatrue point
 * unit is 1 degree
 */
const u16 DchTemperArray[SOF_MAX_T_POINT] = {2731 - 201, 2731 - 200, 2731 - 100, 2731 + 0, 2731 + 50,2731 + 100, 2731 + 200, 2731 + 250,
                                             2731 + 300, 2731 + 400, 2731 + 450, 2731 + 500, 2731 + 550, 2731 + 591, 2731 + 601
                                            };
const u16 FbTemperArray[SOF_MAX_T_POINT1] =  {2731-1, 2731 + 9,2731 + 100,2731 + 110,2731 + 200, 2731 + 210, 2731 + 450, 2731 + 460, 2731 + 500,
                                             2731 + 510, 2731 + 591, 2731 + 601
                                            };
/*
 * soc point
 * unit is 0.1%
 */
const u16 SocArray[SOF_MAX_SOC_POINT] = {0, 50,100,150,200,250,300,350,400,450,500,550,600,650,700,750,800,850,1000};
const u16 SocArray1[SOF_MAX_SOC_POINT1] = {0, 50,900,950,1000};
typedef struct
{
    const u16  *TemperPtr; // point to t array
    const u16  *SocPtr;    // point to soc array
    const u16  *TablePtr;  // ponit to table
} sSOF_PowerCurveType;

sSOF_PowerCurveType SOF_CnstDisCurCurves =
{
    DchTemperArray,
    SocArray,
    &CnstDisCurArray[0][0]
};

sSOF_PowerCurveType SOF_CnstFeedbackCurCurves =
{
    FbTemperArray,
    SocArray1,
    &CnstFeedbackCurArray[0][0]
};

/*
 * Input: t --- control by temperature  offset is -40
 *        soc --- used 0.1% / bit
 *        curve_ptr --- point to curve
 *        soc_len --- number of soc,or soc arrary length
 *        t_len --- number of temperature, ro temperature array length
 * Return cur --- unit is 0.1
 * NOTICE: curve value is using signed int
 */
static u16 SOF_GetCurveCur(u16 soc, u16 t, sSOF_PowerCurveType *curve_ptr, u8 soc_len, u8 t_len)
{
    u8 i, j, lby_soc_len, lby_t_len;
    u16 lby_t, lby_tmp_t;
    u16 lwd_soc;
    s32 sllwtmp[2], sllwtmp_calc[2];
    s32 llwd_k, llwd_cur;
    u16 wtmp;

#define SOC_MAX 1000 // 100%     
#define CUR_GAIN 10000

    // prevent temperature over max value
    llwd_cur = 0; // initialate current
    lby_tmp_t = t;
    // prevent soc error value
    (soc > SOC_MAX) ? (lwd_soc = SOC_MAX) : (lwd_soc = (u16)soc);

    //if (lby_tmp_t > *(curve_ptr->TemperPtr + SOF_Macro.Sof_Max_T_Point - 1))
	  if (lby_tmp_t > *(curve_ptr->TemperPtr + t_len - 1))
    {
        // if t over max value of table return direct
        return (u16)llwd_cur;
    }
    else if (lby_tmp_t < * (curve_ptr->TemperPtr))
    {
        // if t over min value of table return direct
        return (u16)llwd_cur;
    }
    else
    {
        lby_t = t;
    }

    // prevent length overflow max length
    //(soc_len > SOF_Macro.Sof_Max_Soc_Point) ? (lby_soc_len = SOF_Macro.Sof_Max_Soc_Point) : (lby_soc_len = soc_len);
    //(t_len > SOF_Macro.Sof_Max_T_Point) ? (lby_t_len = SOF_Macro.Sof_Max_T_Point) : (lby_t_len = t_len);
    lby_soc_len = soc_len; 
	lby_t_len = t_len;
    // calculate max cur from curve
    for (i = 0; i < lby_t_len; i++)
    {
        if (lby_t == *(curve_ptr->TemperPtr + i))
        {
            // on the table point
            for (j = 0; j < lby_soc_len; j++)
            {
                if (lwd_soc == *(curve_ptr->SocPtr + j))
                {
                    // on the table point
                    llwd_cur = *(curve_ptr->TablePtr + i + j * lby_t_len);

                    break;
                }
                else
                {
                    if (lwd_soc < * (curve_ptr->SocPtr + j + 1))
                    {
                        // soc between the table point

                        sllwtmp[0] = *(curve_ptr->TablePtr + i + j * lby_t_len);
                        sllwtmp[0] *= CUR_GAIN;
                        sllwtmp[1] = *(curve_ptr->TablePtr + i + (j + 1) * lby_t_len);
                        sllwtmp[1] *= CUR_GAIN;

                        // calculate derivative
                        llwd_k = (sllwtmp[1] - sllwtmp[0])
                                 / (*(curve_ptr->SocPtr + j + 1) - * (curve_ptr->SocPtr + j));
                        llwd_cur = llwd_k * (lwd_soc - * (curve_ptr->SocPtr + j)) + sllwtmp[0];
                        llwd_cur /= CUR_GAIN;

                        break;
                    }
                }
            }

            break;
        }
        else
        {
            if (lby_t < * (curve_ptr->TemperPtr + i + 1))
            {
                // t between the table point
                for (j = 0; j < lby_soc_len; j++)
                {
                    if (lwd_soc == *(curve_ptr->SocPtr + j))
                    {
                        // on the table point

                        sllwtmp[0] = *(curve_ptr->TablePtr + i + j * lby_t_len);
                        sllwtmp[0] *= CUR_GAIN;
                        sllwtmp[1] = *(curve_ptr->TablePtr + (i + 1) + j * lby_t_len);
                        sllwtmp[1] *= CUR_GAIN;

                        llwd_k = (sllwtmp[1] - sllwtmp[0])
                                 / (*(curve_ptr->TemperPtr + i + 1) - * (curve_ptr->TemperPtr + i));
                        llwd_cur = llwd_k * (lby_t - * (curve_ptr->TemperPtr + i)) + sllwtmp[0];
                        llwd_cur /= CUR_GAIN;

                        break;
                    }
                    else
                    {
                        if (lwd_soc < * (curve_ptr->SocPtr + j + 1))
                        {
                            // soc between the table point
                            sllwtmp[0] = *(curve_ptr->TablePtr + i + j * lby_t_len);
                            sllwtmp[0] *= CUR_GAIN;
                            sllwtmp[1] = *(curve_ptr->TablePtr + i + (j + 1) * lby_t_len);
                            sllwtmp[1] *= CUR_GAIN;
                            // calculate derivative
                            llwd_k = (sllwtmp[1] - sllwtmp[0])
                                     / (*(curve_ptr->SocPtr + j + 1) - * (curve_ptr->SocPtr + j));
                            sllwtmp_calc[0] = llwd_k * (lwd_soc - * (curve_ptr->SocPtr + j)) + sllwtmp[0];

                            sllwtmp[0] = *(curve_ptr->TablePtr + (i + 1) + j * lby_t_len);
                            sllwtmp[0] *= CUR_GAIN;
                            sllwtmp[1] = *(curve_ptr->TablePtr + (i + 1) + (j + 1) * lby_t_len);
                            sllwtmp[1] *= CUR_GAIN;

                            // calculate derivative
                            llwd_k = (sllwtmp[1] - sllwtmp[0])
                                     / (*(curve_ptr->SocPtr + j + 1) - * (curve_ptr->SocPtr + j));
                            sllwtmp_calc[1] = llwd_k * (lwd_soc - * (curve_ptr->SocPtr + j)) + sllwtmp[0];


                            llwd_k = (sllwtmp_calc[1] - sllwtmp_calc[0])
                                     / (*(curve_ptr->TemperPtr + i + 1) - * (curve_ptr->TemperPtr + i));
                            llwd_cur = llwd_k * (lby_t - * (curve_ptr->TemperPtr + i)) + sllwtmp_calc[0];
                            llwd_cur /= CUR_GAIN;

                            break;
                        } // end of if(lwd_soc > *(curve_ptr->p_soc + j))
                    }
                } // end of for(j = 0; j < lby_soc_len; j++)

                break;
            }// end of if(lby_t > *(curve_ptr->p_t + i))
        }
    } // end of for(i = 0; i < lby_t_len; i++)

    wtmp = (u16)(llwd_cur);

    return wtmp;
}
#endif
#if 1
static void SOF_CalcRealValue(u16 *cur_ptr, u16 target, u16 unit)
{
    if (*cur_ptr > target)
    {
        if (*cur_ptr > target + unit)
        {
            *cur_ptr -= unit;
        }
        else
        {
            *cur_ptr = target;
        }
    }
    else if (*cur_ptr < target)
    {
        if (*cur_ptr + unit < target)
        {
            *cur_ptr += unit;
        }
        else
        {
            *cur_ptr = target;
        }
    }
    else
    {
        // keep old
    }
}
#endif


void DisBmsSop(void)
{
    u32 lwtmp;
    //,chgfull_delay;//,Smooth_Unit;
    static u8 Smooth_Cnt,FirstCalCurFlag=0;//,Chg_Cv_Flag = 0;
    static u16 LmtDisCur, CalLmtDisCur = 0, LmtChgCur, CalLmtChgCur = 0; //,chgfull_cnt;

	
  uint16_t LmtChgCur1,LmtChgCur2;
	LmtChgCur1 = SOF_GetCurveCur(SocAhCnt.Soc, BmsData.PackNtcK[BmsData.PackNtcMaxIndex],//PowLimit((int16_t)BmsData.PackNtcK[BmsData.PackNtcMinIndex]-2730, SocAhCnt.Soc, 0);
                                 &SOF_CnstFeedbackCurCurves, SOF_MAX_SOC_POINT1, SOF_MAX_T_POINT1);
	LmtChgCur2 = SOF_GetCurveCur(SocAhCnt.Soc, BmsData.PackNtcK[BmsData.PackNtcMinIndex],//PowLimit((int16_t)BmsData.PackNtcK[BmsData.PackNtcMaxIndex]-2730, SocAhCnt.Soc, 1);
                                 &SOF_CnstFeedbackCurCurves, SOF_MAX_SOC_POINT1, SOF_MAX_T_POINT1);
	LmtChgCur = (LmtChgCur1<=LmtChgCur2)?(LmtChgCur1):(LmtChgCur2);
	LmtChgCur *= MARGE_NUM;
	
  uint16_t LmtDisCur1,LmtDisCur2;
  LmtDisCur1 = SOF_GetCurveCur(SocAhCnt.Soc, BmsData.PackNtcK[BmsData.PackNtcMaxIndex],
							  &SOF_CnstDisCurCurves, SOF_MAX_SOC_POINT, SOF_MAX_T_POINT);
  LmtDisCur2 = SOF_GetCurveCur(SocAhCnt.Soc, BmsData.PackNtcK[BmsData.PackNtcMinIndex],
						 &SOF_CnstDisCurCurves, SOF_MAX_SOC_POINT, SOF_MAX_T_POINT);
  
	//LmtDisCur1 = PowLimit((int16_t)BmsData.PackNtcK[BmsData.PackNtcMinIndex]-2730, SocAhCnt.Soc, 2);					
	//LmtDisCur2 = PowLimit((int16_t)BmsData.PackNtcK[BmsData.PackNtcMaxIndex]-2730, SocAhCnt.Soc, 3);
	
	LmtDisCur = (LmtDisCur1<=LmtDisCur2)?(LmtDisCur1):(LmtDisCur2);
    LmtDisCur *=MARGE_NUM;

    if (LmtDisCur > 300)  //0.1A
        LmtDisCur = 300;
    if (LmtChgCur > 250)
        LmtChgCur = 250;
    /*
        if(!Chg_Cv_Flag)
        {
    	    if(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] >= 3450)
    	    {
    	        chgfull_cnt++;
    	        if (chgfull_cnt >= 100)
    	        {
    	            chgfull_cnt = 0;
    	            Chg_Cv_Flag = 1;
    				if(LmtChgCur > 140)
    				{
    				    LmtChgCur = 140;
    				}
    	        }
    	    }
    	    else
    	    {
    	        chgfull_cnt = 0;
    	    }
        }
    	else
    	{
    		if(LmtChgCur > 140)
    		{
    			LmtChgCur = 140;
    		}
    	}*/
    /* smooth current below */
    if((0 == FirstCalCurFlag)
      && (LmtDisCur > 0||LmtChgCur>0))
    {
        		FirstCalCurFlag = 1;
        		CalLmtDisCur = LmtDisCur;
        		CalLmtChgCur = LmtChgCur;
                Smooth_Cnt = 200;
    }
    else
    {
	    Smooth_Cnt++;
    if (Smooth_Cnt >= 100)
    {
	        Smooth_Cnt = 0;
	        SOF_CalcRealValue(&CalLmtDisCur, LmtDisCur, 50);
	        SOF_CalcRealValue(&CalLmtChgCur, LmtChgCur, 50);
	    }
    }

    BmsData.LmtChgCur = CalLmtChgCur;

    if (BmsData.CellVoltage[BmsData.CellVoltageMinIndex] <= PRE_CHG_VOL)  //Pre-Charge
    {
        if (BmsData.LmtChgCur > 50) //
        {
            BmsData.LmtChgCur = 50;
        }
    }

    if (!BatStatus.Bit.Chg)
    {
        BmsData.LmtChgCur = 0;
        Chg_Cv_Flag = 0;
    }

    if ((0 != BmsData.LmtChgCur) && (BmsData.LmtChgCur < 50))
    {
        BmsData.LmtChgCur = 50;
    }

    //BmsData.LmtChgCur = CalLmtChgCur;
    BmsData.LmtDisCur = CalLmtDisCur;
    if (!BatStatus.Bit.Dis)
    {
        BmsData.LmtDisCur = 0;
    }
    if ((0 != BmsData.LmtDisCur) && (BmsData.LmtDisCur < 50))
    {
        BmsData.LmtDisCur = 50;
    }	
#if 0
    BmsData.OverChgCur = 110;
    if (BmsData.LmtChgCur == 70)
    {
        BmsData.OverChgCur = 110;
    }
    else if (BmsData.LmtChgCur == 170)
    {
        BmsData.LmtChgCur = 200;
    }
    else if (BmsData.LmtChgCur)
    {
        BmsData.OverChgCur = BmsData.LmtChgCur + 100;
    }
    else
    {
        BmsData.OverChgCur = 110;
    }
#endif
    lwtmp = BmsData.LmtChgCur;
    lwtmp = lwtmp * 1000000 / BmsData.BatteryVoltage;
    BmsData.OverChgCur = (lwtmp * 130) / 100 + 2000;

}

/*****************************************************************************
 函 数 名  : DisUVCheck
 功能描述  : 放电欠压检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void DisUVCheck(void)
{
    u8 i;
    static uint16_t DisUnderVolReTimer = 0, DisUnderVolTemp;
    static uint16_t DisUnderVolTimer[CELL_NUM] = {0};
    static uint16_t ChgRealseCnt = 0;

    if (0 == BmsData.BatValidFlag)
    {
        for (i = 0; i < CELL_NUM; i++)
        {
            DisUnderVolTimer[i] = 0;
        }
        DisUnderVolReTimer = 0;
        return;
    }
    if (StoreData.lockStateInfo.DUV)
    {
        BatStatus.Bit.DisUnderVol = 1;
    }
#if 1	
    /* 充电模式解除/充电解除*/
    // 充电1A解除
    if ((BmsData.ChargeCurrent >= CHG_CUR_RE_DOC))
      //      && (AfeIsDOC() == 0) && (AfeIsSC() == 0))
    {
        ChgRealseCnt++;
        if (ChgRealseCnt > 100)
        {
            DisOCLockCnt = 0;
            DisSOCLockCnt = 0;
            PreDisSOCLockCnt = 0;

            BatStatus.Bit.DisOCLock = 0;

	#ifdef ENABLE_PACK_PROTECT
            // 总压过放解除
            BatAlarmStates.PUV = 0;
            BatStatus.Bit.DisPackUV = 0;
            StoreData.lockStateInfo.PUV = 0;
	#endif
            // 单节过放解除
            BatStatus.Bit.DisUnderVol = 0;
            StoreData.lockStateInfo.DUV = 0;
            BatStatus.Bit.DisDeepUV = 0;
            StoreData.lockStateInfo.DDV = 0;			
	//		BatAlarmStates.DUV = 0;
        }
    }
    else
    {
        ChgRealseCnt = 0;
    }
#endif
    DisUnderVolTemp = DIS_UNDER_VOL;
    //if (BmsData.PackNtcK[BmsData.PackNtcMinIndex] < 2731)
    //    DisUnderVolTemp = DIS_UNDER_VOL - 350;
    // 过放检测，每节电芯均要做单独检测
    if (0 == BatStatus.Bit.DisUnderVol)
    {
        DisUnderVolReTimer = 0;

        for (i = 0; i < CELL_NUM; i++)
        {
            DisUnderVolTimer[i]++;
            if (BmsData.CellVoltage[i] > DisUnderVolTemp)// && AfeIsUV() == 0)
            {
                DisUnderVolTimer[i] = 0;
            }

            if (DisUnderVolTimer[i] > DIS_UNDER_VOL_DELAY)
            {
                BatStatus.Bit.DisUnderVol = 1;
                StoreData.lockStateInfo.DUV = 1;
                StoreData.OverDischargeTime += 1;
                DataLogUpdata(BMS_UNDERVOL);
                break;
            }
        }
    }
    else
    {
        for (i = 0; i < CELL_NUM; i++)
        {
            DisUnderVolTimer[i] = 0;
        }

        /* 过放恢复检查 */
        DisUnderVolReTimer++;
  //	if ((BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < DIS_UNDER_VOL_RE) ||AfeIsUV() == 1)
        if ( (BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < DIS_UNDER_VOL_RE) )
        {
            DisUnderVolReTimer = 0;
        }
        if (DisUnderVolReTimer > DIS_RE_UV_DELAY)
        {
            BatStatus.Bit.DisUnderVol = 0;
            StoreData.lockStateInfo.DUV = 0;
        }
    }
}

/*****************************************************************************
 函 数 名  : DisDUVCheck
 功能描述  : 放电二级欠压检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void DisDUVCheck(void)
{
    static uint16_t DisDUVTimer = 0, DisDUVTemp;
    static uint16_t DisDUVReTimer = 0;

    if (0 == BmsData.BatValidFlag)
    {
        DisDUVTimer = 0;
        DisDUVReTimer = 0;
        return;
    }
    if (StoreData.lockStateInfo.DDV)
    {
        BatStatus.Bit.DisDeepUV = 1;
    }
//	if ((AfeIsUV() == 1) && (BatStatus.Bit.DisDeepUV == 0))
//	if ( (BatStatus.Bit.DisDeepUV == 0) )
//	if(0)
//    {
//        BatStatus.Bit.DisUnderVol = 1;
//        StoreData.lockStateInfo.DUV = 1;    
//        BatStatus.Bit.DisDeepUV = 1;
//        StoreData.lockStateInfo.DDV = 1;
//        StoreData.OverDischargeTime += 1;
//        DataLogUpdata(BMS_UNDERVOL);
//        //return 1;
//    }
    DisDUVTemp = DIS_UNDER_VOL-300;
    //if (BmsData.PackNtcK[BmsData.PackNtcMinIndex] < 2731)
    //    DisDUVTemp = DIS_UNDER_VOL-300 - 350;

    if (0 == BatStatus.Bit.DisDeepUV)
    {
        DisDUVReTimer = 0;
        /* 放电二级欠压检测 */
        DisDUVTimer++;
        if ((BmsData.CellVoltage[BmsData.CellVoltageMinIndex] > DisDUVTemp))
            //    && (AfeIsUV() == 0))
        {
            DisDUVTimer = 0;
        }

        if (DisDUVTimer > DIS_UNDER_VOL_DELAY)
        {
            BatStatus.Bit.DisDeepUV = 1U;
            StoreData.lockStateInfo.DDV = 1;
            StoreData.OverDischargeTime += 1;
            DataLogUpdata(BMS_UNDERVOL);
        }
    }
    else
    {
        DisDUVTimer = 0;
        /* 放电二级欠压恢复检测 */
        DisDUVReTimer++;
        if ((BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < DIS_UNDER_VOL_RE))
           //     || (AfeIsUV() == 1))
        {
            DisDUVReTimer = 0;
        }
        if (DisDUVReTimer > DIS_RE_UV_DELAY)
        {
            BatStatus.Bit.DisDeepUV = 0U;
            StoreData.lockStateInfo.DDV = 0;
        }
    }
}
/*****************************************************************************
 函 数 名  : DisCurCheck
 功能描述  : 过流检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void DisCurCheck(void)
{
    static uint16_t DisOverCurTimer[2] = {0};              //  过流计时器
//	static uint16_t DisOverCurAlarmTimer = 0;                //  过流计时器
//	static uint16_t DisOverCurAlarmReTimer = 0;                //  过流计时器

    if (0 == BmsData.BatValidFlag)
    {
	//	DisOverCurAlarmTimer = 0;
	//	DisOverCurAlarmReTimer = 0;
        DisOverCurTimer[0] = 0;
        DisOverCurTimer[1] = 0;
        return;
    }
//	if ((AfeIsSC() == 1) && (BatStatus.Bit.DisShort == 0))
//	if ( (BatStatus.Bit.DisShort == 0) )
	if(0)
    {
        BatStatus.Bit.DisShort = 1;
//        BatAlarmStates.DOC = 1;
        StoreData.ShortCircuitTime += 1;
        DataLogUpdata(BMS_DISSHORT);
        //return 1;
    }
//	if ((AfeIsDOC() == 1) && (BatStatus.Bit.DisOverCur == 0))
	if(0)
    {
        BatStatus.Bit.DisOverCur = 1;
//        BatAlarmStates.DOC = 1;
        StoreData.OverCurrentTime += 1;
        DataLogUpdata(BMS_DISOVERCUR);
		DchOcFlag = 3;        
    }
    if (0 == BatStatus.Bit.DisOverCur)
    {
        DisOverCurTimer[0]++;
        if (BmsData.DisChargeCurrent < DIS_OVER_CUR1)
        {
            DisOverCurTimer[0] = 0;
        }
        if (DisOverCurTimer[0] >= (DIS_OVER_CUR1_DELAY))
        {
            BatStatus.Bit.DisOverCur = 1;
            StoreData.OverCurrentTime += 1;
            DataLogUpdata(BMS_DISOVERCUR);
			DchOcFlag = 1;
        }

        DisOverCurTimer[1]++;
        if ((BmsData.DisChargeCurrent < DIS_OVER_CUR2))
        //        && (AfeIsDOC() == 0))
        {
            DisOverCurTimer[1] = 0;
        }
        if (DisOverCurTimer[1] >= (DIS_OVER_CUR2_ALARM_DELAY))
        {
            BatStatus.Bit.DisOverCur = 1;
            StoreData.OverCurrentTime += 1;
            DataLogUpdata(BMS_DISOVERCUR);
			DchOcFlag = 2;
        }
    }
    else
    {
        DisOverCurTimer[0] = 0;
        DisOverCurTimer[1] = 0;
    }
}


/*****************************************************************************
 函 数 名  : DisNtcCheck
 功能描述  : 放电pack过温检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void DisNtcCheck(void)
{
    static u16 NtcFailTimer = 0;
    static u16 NtcDisReTimer = 0;
    static u16 NtcDisReTimerL = 0;
    static u16 NtcDisTimer = 0;						// 放电NTC过温计时器
    static u16 NtcDisTimerL = 0;					// 放电NTC过温计时器
//	static u16 NtcDeepTimer = 0;					// 放电NTC过温计时器

    //static u16 NtcDisAlarmReTimer = 0;
    //static u16 NtcDisAlarmReTimerL = 0;
    //static u16 NtcDisAlarmTimer = 0;				// 放电NTC过温计时器
    //static u16 NtcDisAlarmTimerL = 0;				// 放电NTC过温计时器

    if (StoreData.lockStateInfo.DOT)
    {
        BatStatus.Bit.DisOverNtc = 1;
    }
    if (StoreData.lockStateInfo.DUT)
    {
        BatStatus.Bit.DisUnderNtc = 1;
    }

//	if ((AfeIsOTD() == 1) && (BatStatus.Bit.DisOverNtc == 0))
//	if ( (BatStatus.Bit.DisOverNtc == 0) )
    if(0)
    {
        BatStatus.Bit.DisOverNtc = 1;
        StoreData.lockStateInfo.DOT = 1;
        //BatAlarmStates.DOT = 1;
        StoreData.OverTemperatureTime += 1;
        DataLogUpdata(BMS_DISOVERNTC);
        //return 1;
    }
//	if ((AfeIsUTD() == 1) && (BatStatus.Bit.DisUnderNtc == 0))
//	if (  (BatStatus.Bit.DisUnderNtc == 0) )
	if(0)
    {
        BatStatus.Bit.DisUnderNtc = 1;
        StoreData.lockStateInfo.DUT = 1;
        //BatAlarmStates.DUT = 1;
        StoreData.OverTemperatureTime += 1;
        DataLogUpdata(BMS_DISUNDERNTC);
        //return 1;
    }

    if (BatStatus.Bit.NtcFail || (0 == BmsData.BatValidFlag))
    {
        NtcFailTimer = 0;
        NtcDisReTimer = 0;
        NtcDisReTimerL = 0;
        NtcDisTimer = 0;
        NtcDisTimerL = 0;
        //NtcDisAlarmReTimer = 0;
        //NtcDisAlarmReTimerL = 0;
        //NtcDisAlarmTimer = 0;
        //NtcDisAlarmTimerL = 0;

        return;
    }

    // NTC断线检测
    if((BmsData.PackNtcK[BmsData.PackNtcMinIndex] < NTC_FAIL_LOW
		 && BmsData.PackNtcK[BmsData.PackNtcMinIndex]>10)
            || (BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > NTC_FAIL_HIGH))   
    {
        if (++NtcFailTimer > NTC_FAIL_DELAY)
        {
            BatStatus.Bit.NtcFail = 1;
            DataLogUpdata(BMS_NTCFAIL);
        }
    }
    else
    {
        NtcFailTimer = 0;
    }
    static u16 NtcDisReTimer0 = 0,NtcDisTimer0=0;
    if (0 == BatStatus.Bit.DisOverNtc0)
    {
        NtcDisReTimer0 = 0;
        /* 放电过温0-高温检测 */
        NtcDisTimer0++;
        if (BmsData.PackNtcK[BmsData.PackNtcMaxIndex] <= NTC_DIS_HIGH0)// && AfeIsOTD() == 0)
        {
            NtcDisTimer0 = 0;
        }
        if (NtcDisTimer0 >= DSG_OVER_NTC_DELAY0)
        {
            BatStatus.Bit.DisOverNtc0 = 1;
            //StoreData.lockStateInfo.DOT = 1;
            //StoreData.OverTemperatureTime += 1;
            DataLogUpdata(BMS_DISOVERNTC);
        }

    }
    else
    {
        /* 放电过温-高温恢复检测 */
        NtcDisReTimer0++;
        NtcDisTimer0 = 0;
        if (BmsData.PackNtcK[BmsData.PackNtcMaxIndex] >= NTC_DIS_HIGH_RE)//||AfeIsOTD() == 1)
        {
            NtcDisReTimer0 = 0;
        }
        if (NtcDisReTimer0 >= DSG_OVER_NTC_RE_DELAY)
        {
            BatStatus.Bit.DisOverNtc0 = 0;
            //StoreData.lockStateInfo.DOT = 0;
        }
    }

    if (0 == BatStatus.Bit.DisOverNtc)
    {
        NtcDisReTimer = 0;
        /* 放电过温-高温检测 */
        NtcDisTimer++;
        if (BmsData.PackNtcK[BmsData.PackNtcMaxIndex] <= NTC_DIS_HIGH)// && AfeIsOTD() == 0)
        {
            NtcDisTimer = 0;
        }
        if (NtcDisTimer >= DSG_OVER_NTC_DELAY)
        {
            BatStatus.Bit.DisOverNtc = 1;
            StoreData.lockStateInfo.DOT = 1;
            StoreData.OverTemperatureTime += 1;
            DataLogUpdata(BMS_DISOVERNTC);
        }

    }
    else
    {
        /* 放电过温-高温恢复检测 */
        NtcDisReTimer++;
        NtcDisTimer = 0;
        if (BmsData.PackNtcK[BmsData.PackNtcMaxIndex] >= NTC_DIS_HIGH_RE)//||AfeIsOTD() == 1)
        {
            NtcDisReTimer = 0;
        }
        if (NtcDisReTimer >= DSG_OVER_NTC_RE_DELAY)
        {
            BatStatus.Bit.DisOverNtc = 0;
            StoreData.lockStateInfo.DOT = 0;

        }
    }

    if (0 == BatStatus.Bit.DisUnderNtc)
    {
        /* 放电过温-低温检测 */
        NtcDisReTimerL = 0;
        NtcDisTimerL++;
        if (BmsData.PackNtcK[BmsData.PackNtcMinIndex] >= NTC_DIS_LOW )//&& AfeIsUTD() == 0)
        {
            NtcDisTimerL = 0;
        }
		if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] <= NTC_FAIL_LOW)
        {
            NtcDisTimerL = 0;
        }		
        if (NtcDisTimerL >= DSG_OVER_NTC_DELAY)
        {
            BatStatus.Bit.DisUnderNtc = 1;
            StoreData.lockStateInfo.DUT = 1;
            StoreData.OverTemperatureTime += 1;
            DataLogUpdata(BMS_DISUNDERNTC);
        }
    }
    else
    {
        /* 放电过温-低温恢复检测 */
        NtcDisReTimerL++;
        NtcDisTimerL = 0;
        if (BmsData.PackNtcK[BmsData.PackNtcMinIndex] <= NTC_DIS_LOW_RE)// || AfeIsUTD() == 1)
        {
            NtcDisReTimerL = 0;
        }		
        if (NtcDisReTimerL >= DSG_OVER_NTC_RE_DELAY)
        {
            BatStatus.Bit.DisUnderNtc = 0;
            StoreData.lockStateInfo.DUT = 0;
        }
    }
	}
/*****************************************************************************
 函 数 名  : DisMosNtcCheck
 功能描述  : 放电MOS过温检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void DisMosNtcCheck(void)
{
    static u16 MosNtcOTTimer = 0;
    static u16 MosNtcOTReTimer = 0;
    static u16 MosFailTimer = 0;
//    static u16 NtcDisAlarmTimer = 0;
//    static u16 NtcDisAlarmReTimer = 0;

    if (BatStatus.Bit.MosNtcFail || (0 == BmsData.BatValidFlag))
    {
        MosFailTimer = 0;
        MosNtcOTTimer = 0;
        MosNtcOTReTimer = 0;
//        NtcDisAlarmReTimer = 0;
//        NtcDisAlarmReTimer = 0;
        return;
    }
//	if (AfeIsOTF() == 1
	if(0)
    {
        DisStopCnt = 500;
        ChgStopCnt = 500;
        BatStatus.Bit.MosOverNtc = 1;
    }

    /* mos-NTC断线检测 */
    if ((BmsData.MosNtcK[BmsData.MosNtcMaxIndex] > NTC_FAIL_HIGH)
            || (BmsData.MosNtcK[BmsData.MosNtcMinIndex] < NTC_FAIL_LOW
               && BmsData.MosNtcK[BmsData.MosNtcMinIndex] > 10)
            || (BmsData.PreRNtcK > NTC_FAIL_HIGH)
            || (BmsData.PreRNtcK < NTC_FAIL_LOW && BmsData.PreRNtcK > 10))
    {
        if (++MosFailTimer > NTC_MOS_FAIL_DELAY)
        {
            BatStatus.Bit.MosNtcFail = 1;
            DataLogUpdata(BMS_MOSNTCFAIL);
        }
    }
    else
    {
        MosFailTimer = 0;
    }

    if (BatStatus.Bit.MosOverNtc == 0)
    {
        MosNtcOTReTimer = 0;
        /* mos-NTC高温检测 */
        MosNtcOTTimer++;
        if ((BmsData.MosNtcK[BmsData.MosNtcMaxIndex] <= NTC_MOS_HIGH)
                //&&(BmsData.BalRNtcK < NTC_MOS_HIGH)
                && (BmsData.PreRNtcK <= NTC_MOS_HIGH) )
             //   && (AfeIsOTF() == 0))
        {
            MosNtcOTTimer = 0;
        }
        if (MosNtcOTTimer >= NTC_MOS_OT_DELAY)
        {
            BatStatus.Bit.MosOverNtc = 1;
            StoreData.OverTemperatureTime += 1;
            DataLogUpdata(BMS_MOSOVERNTC);
        }
    }
    else
    {
        MosNtcOTTimer = 0;
        /* mos-NTC高温恢复检测 */
        MosNtcOTReTimer++;
        if ((BmsData.MosNtcK[BmsData.MosNtcMaxIndex] >= NTC_MOS_HIGH_RE)
                //|| (BmsData.BalRNtcK > NTC_MOS_HIGH_RE)
                || (BmsData.PreRNtcK >= NTC_MOS_HIGH_RE))
         //       || (AfeIsOTF() == 1))
        {
            MosNtcOTReTimer = 0;
        }
        if (MosNtcOTReTimer >= NTC_MOS_OT_DELAY)
        {
            BatStatus.Bit.MosOverNtc = 0;
        }
    }	
}

/*******************************************************************************
 ** @ function name : PreDisCheck
 ** @ Description   : 预放短路/过流检测
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void PreDisCheck(void)
{
    static uint16_t PreShortCnt = 0;

    /* 预放开启500ms内检测预放短路/过流 */
    if ((0 == BatStatus.Bit.PDmos) || (1 == BatStatus.Bit.PreDisShort) ||true == SleepStateIs()
            || (1 == BatStatus.Bit.Dmos) || (0 == BatStatus.Bit.Dis))
    {
        PreShortCnt = 0;
        return;
    }
    if (BatStatus.Bit.PDmos)
        PreShortCnt++;
    if (BmsData.ChargerVoltage > PRE_DIS_SHORT_VOL)
    {
        PreShortCnt = 0;
    }
    if (PreShortCnt >= PRE_DIS_SHORT_DELAY)
    {
        BatStatus.Bit.PreDisShort = 1;
        DataLogUpdata(BMS_PREDISSHORT);
    }
}

/*****************************************************************************
 函 数 名  : DisPreCheck
 功能描述  : 开启放电前的过温、过压预检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
static u8 DisPreCheck(void)
{

    if (0 == BmsData.TempValid)
    {
        return 1;
    }
    if (0 == BmsData.BatValidFlag)
    {
        return 1;
    }


    /* 锁存放电过温检测 */
    if (StoreData.lockStateInfo.DOT)
    {
        if (BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > NTC_DIS_HIGH_RE)
        {
            BatStatus.Bit.DisOverNtc = 1;
            //BatAlarmStates.DOT = 1;
            return 1;
        }
        else
        {
            StoreData.lockStateInfo.DOT = 0;
            BatStatus.Bit.DisOverNtc = 0;
        }
    }
    else
    {
        if (BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > NTC_DIS_HIGH)
        {
            BatStatus.Bit.DisOverNtc = 1;
            StoreData.lockStateInfo.DOT = 1;
            return 1;
        }
    }
    /* 锁存放电低温检测 */
    if (StoreData.lockStateInfo.DUT)
    {
        if (BmsData.PackNtcK[BmsData.PackNtcMinIndex] < NTC_DIS_LOW_RE
					&&BmsData.PackNtcK[BmsData.PackNtcMinIndex]>0)
        {
            BatStatus.Bit.DisUnderNtc = 1;
//            BatAlarmStates.DUT = 1;
            return 1;
        }
        else
        {
            StoreData.lockStateInfo.DUT = 0;
            BatStatus.Bit.DisUnderNtc = 0;
        }
    }
    else
    {
        if (BmsData.PackNtcK[BmsData.PackNtcMinIndex] < NTC_DIS_LOW
					&&BmsData.PackNtcK[BmsData.PackNtcMinIndex]>0)
        {
            BatStatus.Bit.DisUnderNtc = 1;
            StoreData.lockStateInfo.DUT = 1;
            return 1;
        }
    }

    /* 锁存放电过放检测 */
    if (StoreData.lockStateInfo.DUV)
    {
        if ((BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < DIS_UNDER_VOL_RE))
        {
            BatStatus.Bit.DisUnderVol = 1;
            StoreData.lockStateInfo.DUV = 1;
            return 1;
        }
        else
        {
            StoreData.lockStateInfo.DUV = 0;
            BatStatus.Bit.DisUnderVol = 0;
        }
    }
    else
    {
        if ((BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < DIS_UNDER_VOL))
        {
            BatStatus.Bit.DisUnderVol = 1;
            StoreData.lockStateInfo.DUV = 1;
            return 1;
        }
    }

    /* 锁存放电过放2检测 */
    if (StoreData.lockStateInfo.DDV)
    {
        if ((BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < DIS_UNDER_VOL_RE))
        {
            BatStatus.Bit.DisDeepUV = 1;
					  StoreData.lockStateInfo.DDV = 1;
            return 1;
        }
        else
        {
            StoreData.lockStateInfo.DDV = 0;
            BatStatus.Bit.DisDeepUV = 0;
        }
    }
    else
    {
        if ((BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < DIS_UNDER_VOL-300))
        {
            BatStatus.Bit.DisDeepUV = 1;
            StoreData.lockStateInfo.DDV = 1;
            return 1;
        }
    }


#ifdef AFE_MODEULE

#endif
    return 0;

}

/*******************************************************************************
 ** @ function name : DisOCRelease
 ** @ Description   : 放电过流/短路自动解除
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void DisOCRelease(void)
{
    static uint16_t DisOcReTime = 0;
    static uint16_t DisOCContinousCnt = 0;

    /* 放电过流/ 放电短路1min自动恢复*/
    if (BatStatus.Bit.DisOverCur || BatStatus.Bit.DisShort || BatStatus.Bit.PreDisShort)
        //&&(AfeIsDOC() == 0) && (AfeIsSC() == 0))
    {
        DisOcReTime++;
        if ((DisOcReTime >= DOC_ATOU_RE_TIME))
            //||((AfeIsDOC() == 0) && (AfeIsSC() == 0)))
        {
            DisOCContinousCnt = 12000;      // 120S
            DisOcReTime = 0;

            /* 统计次数 */
            if (BatStatus.Bit.DisOverCur == 1)
            {
                DisOCLockCnt++;
            }
            if (BatStatus.Bit.DisShort == 1)
            {
                DisSOCLockCnt++;
            }
            if (BatStatus.Bit.PreDisShort == 1)
            {
                PreDisSOCLockCnt++;
            }
            /*
                1,过流连续出现3次，将锁定保护，不再自动解除
                2,短路连续出现3次，将锁定保护，不再自动解除
            */
            if ((DisOCLockCnt >= DIS_OC_LOCK_CNT)
                    || (PreDisSOCLockCnt >= PRE_DIS_SHORT_LOCK_TIME)
                    || (DisSOCLockCnt >= DIS_SHORT_LOCK_TIME))
            {
                BatStatus.Bit.DisOCLock = 1;
            }

            //#ifdef AFE_MODEULE
#if 0
            /* 放电过流、短路需要elock解除，充电过流只能32s定时解除，电压保护自动恢复 */
            if (AfeInfo.AfeSafetyState.scp || AfeInfo.AfeSafetyState.doc1p || AfeInfo.AfeSafetyState.doc2p)
            {
                AfeOCSCRelease();
            }
#endif
      //      if (AfeIsSC() == 0)
      //          BatStatus.Bit.DisShort = 0;
      //      if (AfeIsDOC() == 0)
      //      {
      //         BatStatus.Bit.DisOverCur = 0;
		//	   DchOcFlag = 0;
       //     }  
            BatStatus.Bit.PreDisShort = 0;
            BatStatus.Bit.DisShort = 0;
            BatStatus.Bit.DisOverCur = 0;
        }
    }
    else
    {
        DisOcReTime = 0;
        // 120S内不再次出现保护，清除统计次数
        if (DisOCContinousCnt)
        {
            DisOCContinousCnt--;
        }
        else
        {
            DisOCLockCnt = 0;
            DisSOCLockCnt = 0;
            PreDisSOCLockCnt = 0;
        }

    }

}
/*****************************************************************************
 函 数 名  : DisStopFlag
 功能描述  : 放电关闭标识检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
u8 DisStopFlag(void)
{
#if(MUL_BAG_ENABLE == 1)
    if((OtherBmsData[0].MTBmsStatus.byte[2] & 0x02) ||(OtherBmsData[1].MTBmsStatus.byte[2] & 0x02))
    {
      DisStopRet_reason += 1;  
      return 1; // 关机，关输出，20260529
    }
#endif
    if(!BatStatus.Bit.HostDis)
    {
        DisStopRet_reason += 2;  
        return 1;
    }  
    if (BmsIsShutdown()||SleepStateIs())
    {
        if(BmsData.ChargeCurrent <= BMS_IDLE_CUR_DET)
        {
             DisStopRet_reason += 4;  
          return 1;
        }
    }       
    if ((BatStatus.Bit.DisDeepUV == 1)&&(BmsData.ChargeCurrent <= BMS_IDLE_CUR_DET)) // 没有0.2A充电电流，切断dmos
    {
         DisStopRet_reason += 8;  
        return 1;
    }
    if (BatStatus.Bit.DisOCLock || BatStatus.Bit.DisShort||BatStatus.Bit.DiffVolt 
            /*|| BatStatus.Bit.ChgOCLock*/ || BatStatus.Bit.PreDisShort || BatStatus.Bit.DisOverCur
            || BatStatus.Bit.DisOverNtc || BatStatus.Bit.DisUnderNtc ||BatStatus.Bit.MosOverNtc
            || BatStatus.Bit.RiseNtc || BatStatus.Byte.B2SysErr & 0x3F)
    {
        DisStopRet_reason += 16;  
        return 1;
    }
    if (0 == BmsData.BatValidFlag)
    {
        DisStopRet_reason += 32;  
        return 1;
    }
    if (0 == BmsData.TempValid)
    {
        DisStopRet_reason += 64;  
        return 1;
    }
//    if (!BatStatus.Bit.KeyOn) // 放电不判断按键
//    {
//        return 1;
//    }


	if(WorkState.shutdown == true)
    {
        DisStopRet_reason += 128;  
		return 1;
    }    
	
    if ((BatStatus.Bit.DisUnderVol)&&(BmsData.ChargeCurrent <= BMS_IDLE_CUR_DET))
    {
        if (DisStopCnt >= 200)
        {
            DisStopRet_reason += 256;  
            return 1;
        }
		//if (BmsData.DisChargeCurrent > 300)
        {
            DisStopCnt++;
            if (DisStopCnt >= 200)
            {
                DisStopCnt = 200;
                DisStopRet_reason += 256;  
                return 1;
            }
        }
        //return 1;
    }
    else
    {
        DisStopCnt = 0;
    }
    if (BatStatus.Bit.DisOverNtc0)
    {
        if (DisStopCnt0 >= 6000)
        {
            DisStopRet_reason += 512;  
            return 1;
        }
        DisStopCnt0++;
        if (DisStopCnt0 >= 6000)
        {
            DisStopCnt0 = 6000;
            DisStopRet_reason += 512;  
            return 1;
        }
    }
    else
    {
        DisStopCnt0 = 0;
    }	
//    if(MtBmsAllow.bit.DisMosAllow == 0)
//    {
//       DisStopRet_reason += 1024;  
//         return 1;
//    }
    if(BatStatus.Bit.DetIn == 0)
    {
        DisStopRet_reason += 2048;  
         return 1;
    }
    return 0;
}

/*******************************************************************************
 ** @ function name : DisMosCheck
 ** @ Description   : 放电mos短路检测
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void DisMosCheck(void)
{
    static u16 DisMosShortTimer = 0;
    if (0 == BmsData.BatValidFlag)
    {
        DisMosShortTimer = 0;
        return;
    }
    if (BatStatus.Bit.DisMosErr)
    {
        DisMosShortTimer = 0;
        return;
    }
    /* 主路和预放Mos都未开启:放电MOS短路 */
    if ((!BatStatus.Bit.Dmos) && (!BatStatus.Bit.PDmos) && (!BatStatus.Bit.AfeFail))
    {
        DisMosShortTimer++;
        if (BmsData.DisChargeCurrent < DSG_MOS_FAIL_CUR)
        {
            DisMosShortTimer = 0;
        }

        if (DisMosShortTimer >= DSG_MOS_FAIL_TIME)
        {
            BatStatus.Bit.DisMosErr = 1;
            DataLogUpdata(BMS_DISMOSERR);
        }
    }
    else
    {
        DisMosShortTimer = 0;
    }
}
void ND_MCU_Ctrl(void)
{
  
}



u8 DisErrCheck(void)
{
    if(MulBatStatus.Bytes.DisProt || MulBatStatus.Bytes.HardFault )
        return 0;
    return 1;
}
void DisMosAbleUpdate(void)
{
    /*有充电电流或无放电禁止或未出现放电电流，则放电mos允许开；
    如果已经允许开，则判断充电电流小于0.5a且放电禁止，放电mos禁止开*/
    static u8 delaydisable,delaydisdisable,discurlock,discurlockdelay;
    static u8 lastdisable;
    u8 disable = DisErrCheck();

    if(disable==0)
    {/*不能放电情况下出现放电电流，则放电电流锁置位，不再主动允许dmos开,有充电电流或允许放电情况下可以清掉锁*/
        if(DisCurAvg>Dis_Sleep_Cur_V)
        {
            delaydisable = 0;
            if(discurlockdelay++>30)
                discurlock = 0x5a;
        }
        else discurlockdelay= 0;
    }
    else 
    {
        discurlock  = 0;
        discurlockdelay=0;
    }
    if(MulBatStatus.Bits.DsgAble)
    {/*从能正常放电到异常，清除一下放电允许*/
        if(disable==0)
        {
            if(lastdisable)
            {
                MulBatStatus.Bits.DsgAble = 0;
                delaydisable = 0;
                discurlock = 0x5a;
            }
        }
        lastdisable = disable;
    }
    if(MulBatStatus.Bits.DsgAble==0||discurlock==0)
    {
        delaydisdisable=0;
        if(ChgCurAvg>CHG_SMALL_CUR||disable==1||discurlock==0)
        {
            if(delaydisable++>30)
            {
                MulBatStatus.Bits.DsgAble = 1;
                if(ChgCurAvg>CHG_SMALL_CUR&&discurlock)
                    discurlock = 0;
            }
        }
        else delaydisable = 0;
    }
    else 
    {
        delaydisable = 0;
        if(ChgCurAvg<CHG_SMALL_CUR&&disable==0)
        {
            if(delaydisdisable++>30||discurlock)
                MulBatStatus.Bits.DsgAble = 0;
        }
        else delaydisdisable = 0;
    }
}


/*****************************************************************************
 函 数 名  : DisProtcetCheck
 功能描述  : 放电状态检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void DisProtcetCheck(void)
{
    u8 ret = 0;
    static u16 ResetCnt;
//    static u16 u16OTA_hold_DSG_Cnt = 0;
//    static bool ota_reverse = false;

    DisUVCheck();
    DisDUVCheck();
#ifdef ENABLE_PACK_PROTECT
    DisPackUVCheck();
#endif
    DisCurCheck();
    DisNtcCheck();
    DisMosNtcCheck();
    DisMosCheck();
    DisOCRelease();
#ifdef BALANCENTC_EN	
    BalanceNtcCheck();
#endif

	DisMosAbleUpdate();

//	PreDisCheck();
    DisBmsSop();
    //ND_MCU_Ctrl();
    /* 放电关闭检测 */
    ret = DisStopFlag();

//	if (ret == 1 || !UartBmsStatus.ParaDchenable)
    if (ret == 1)
    {
       if(RecordDmosCutOffReason == false)
       {
          DataLogUpdata(BMS_DmosCutOFF);
       }
       RecordDmosCutOffReason = true;
       DisStopRet_reason = 0;
       DisStop();
       return;
    }
    else
    {
       RecordDmosCutOffReason = false;
    }
//// TEST code    
//    if(ota_reverse == false)
//    {
//        u16OTA_hold_DSG_Cnt++;
//         SystemData.OTA_MOS_HoldStatus = 0x55;
//         if(u16OTA_hold_DSG_Cnt > 200)
//         {
//           u16OTA_hold_DSG_Cnt = 0;
//             ota_reverse = true;
//          }
//    }  
//    else
//    {
//      SystemData.OTA_MOS_HoldStatus = 0;
//    }    
   
    
    if(SystemData.OTA_MOS_HoldStatus != 0x55)
    {
        if (!BatStatus.Bit.Dis) // OTA升级 不断电 20260320
        {
            if (DisPreCheck() == 0) // 预放检测
            {
                //DisStart();
                BatStatus.Bit.Dis = 1;
            } 
        }
    }
    else
    {
        BatStatus.Bit.Dis = 1;
    }
    
    if ((BatStatus.Bit.Dis) && !BatStatus.Bit.Dmos && !BatStatus.Bit.PDmos)
    {
        ResetCnt++;
        if (ResetCnt > 1000)
        {
            // 读取存储boot页的信息
            DataFlashSystemRead();
            SocDataTimingSave();
            DataFlashSystemWrite();
            DataFlashStoreWrite();
            Delay1ms(20);
            DataLogUpdata(BMS_RESET);
            HwMcuReset();		// 软件复位
            // Trap the CPU
            while (1);
        }
	}
}



