/*******************************************************************************
  * @file    Charge.c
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
#include "DataFlash.h"

#include "Charge.h"
#include "BatterCheck.h"
#include "AfeFunctional.h"
#include "SocCalc.h"
#include "kc61304h.h"
#include "BmsCtrl.h"
#include "Discharge.h"
#include "SleepCtrl.h"
#include "ParaPack.h"
#if(MUL_BAG_ENABLE == 1)
#include "multican.h"
#endif

uint16_t ChgOCLockCnt = 0;
uint16_t PreChgOCLockCnt = 0;
int16_t CaChg_MaxChgI_is = 0; // 最大允许充电电流；
int16_t CaChg_MaxDsgI_is = 0; // 最大允许放电电流；
/*  1C--10,温度在后（列），SOC在前（行），从0~100*/
const uint8_t CaChg_SOPDsgCurrTable_uc[6][8] = {
    0,3,3,5,5,5,2,0,
    0,3,5,7,10,5,3,0,
    0,5,7,10,10,5,3,0,
    0,10,10,15,10,5,3,0,
    0,10,10,15,10,5,3,0,
    0,10,10,15,10,5,3,0
}; 
const int16_t CaChg_DsgSOPTempTable_is[8] = {-200,0,100,350,450,500,600,610}; /*SOP温度表，单位:0.1℃*/
const uint8_t CaChg_DsgSOPSOCTable_uc[6] = {0,10,20,30,40,50}; /*SOP剩余电量百分比表,50到100一样*/

const uint8_t CaChg_SOPChgCurrTable_uc[3][10] = {
    0,1,2,5,7,10,7,5,2,0,
    0,1,2,3,5,7,5,3,2,0,
    0,1,1,1,1,1,1,1,1,0}; 
const int16_t CaChg_ChgSOPTempTable_is[10] = {0,50,100,150,200,350,450,500,550,560}; /*SOP温度表，单位:0.1℃*/
const uint8_t CaChg_ChgSOPSOCTable_uc[3] = {80,90,100}; /*SOP剩余电量百分比表,0到80一样*/
uint8_t i,j;


#if(MUL_BAG_ENABLE == 1)
#define CHG_FULL_CUR_MAX					(700) 
#define CHG_FULL_CUR_MIN					(CHG_PLIN_CUR/2) 
static u16 ChgSmallCurTimer;               // 充电小电流计时器
void ChgMultClrSmall(void)
{
    ChgSmallCurTimer = 0;
}
void ChgTimerCallBack(u8 ticks)
{
	if(BmsData.Current > CHG_PLIN_CUR || BatStatus.Bit.ChgIN)
	{
		ChgSmallCurTimer += ticks;
	}
}
/*****************************************************************************
 函 数 名  : ChgCurCheck
 功能描述  : 充电过流检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void ChgCurCheck(void)
{
    // 小电流截止触发
	if (BatStatus.Bit.ChgIN == 0)
    {
    	ChgSmallCurTimer = 0;
    }
//    if (BatStatus.Bit.Chg == 0&& AfeErr.bit.eoc==0)
//    {
//    	ChgSmallCurTimer = 0;
//    }
//    else if ((BmsData.ChargeCurrent > CHG_FULL_CUR_MAX || BmsData.ChargeCurrent < CHG_FULL_CUR_MIN)&&AfeErr.bit.eoc==0)
//    {
//        ChgSmallCurTimer = 0;
//    }
	else if (BmsIsFactoryTest()==1)			// 测试模式识别不到充电器移除
    {
    	ChgSmallCurTimer = 0;
    }  
//    else if (ChgSmallCurTimer > CHG_SMALL_CUR_DELAY)
//    {    	
//        if ((BatData.VolTotal>CHG_SMALL_CUR_TOTALVOL) && (ChgCurAvg>CHG_FULL_CUR_MIN))
//        {
//        	BatStatus.Bits.ChgFC = 1;
//        	BatStatus.Bits.ChgOV = 1;
//        	CHG_FL_LOCK();
//        }
//        else
//        {
//        //	BatStatus.Bits.ChgER = 1;
//        }
//    }
}
#endif
void DsgSopFunction(void)
{
//	uint8_t i,j;
	uint8_t tab_length =0;
    int16_t used_temp = 0;
	tab_length = sizeof(CaChg_DsgSOPSOCTable_uc);
	for(i=0;i<(tab_length-1);i++)
	{
		if(SocAhCnt.SocDis <= CaChg_DsgSOPSOCTable_uc[i])
		{
			break;
		}
	}
	tab_length = sizeof(CaChg_DsgSOPTempTable_is);
    tab_length >>=1;//16位需要除以2
    if(SocInputData.MaxT > 300+2731)
    {
      used_temp = SocInputData.MaxT -2731;
    }
    else
    {
      used_temp = SocInputData.MinT -2731;
    }
	for(j=0;j<(tab_length-1);j++)
	{
		if(used_temp <=CaChg_DsgSOPTempTable_is[j])
		{
			break;
		}
	}
	CaChg_MaxDsgI_is = CaChg_SOPDsgCurrTable_uc[i][j] * 1000; // 10aH
}

void ChgSopFunction(void)
{
	uint8_t i,j;
	uint8_t tab_length =0;
    int16_t used_temp = 0;
	tab_length = sizeof(CaChg_ChgSOPSOCTable_uc);
	for(i=0;i<(tab_length-1);i++)
	{
		if(SocAhCnt.SocDis <= CaChg_ChgSOPSOCTable_uc[i])
		{
			break;
		}
	}
	tab_length = sizeof(CaChg_ChgSOPTempTable_is);
    tab_length >>=1;//16位需要除以2
    if(SocInputData.MaxT > 300+2731)
    {
      used_temp = SocInputData.MaxT-2731;
    }
    else
    {
      used_temp = SocInputData.MinT-2731;
    }
	for(j=0;j<(tab_length-1);j++)
	{
		if(used_temp <=CaChg_ChgSOPTempTable_is[j])
		{
			break;
		}
	}
	CaChg_MaxChgI_is = CaChg_SOPChgCurrTable_uc[i][j] * 1000; // 10aH
}
void CFET_MOS_Ctrl(uint8_t onoff)
{
#if 0
	if(0==BmsIsFactoryTest())
	{
	    if(onoff==1)
	    {
            AfeSetMosfet(ON_CHG) ;//	        PCHG_ON();
			BatStatus.Bit.PCmos = 1;
	    }
		else{
            AfeSetMosfet(OFF_CHG) ;//	        PCHG_OFF();
			BatStatus.Bit.PCmos = 0;
		}
	}
#endif
}
void ChgPreCtrl(void)
{
	if (BatStatus.Bit.Chg == 0)
	{
		PreChgFlag = CHG_MOS_IDLE;
		return;
	}
#if 0	
	if(PreChgFlag == CHG_MOS_IDLE)
	{
	    if(0==AfeSetMosfet(ON_DSG_CHG))
	    {
			PreChgFlag = CHG_MOS_NOR;
			CFET_MOS_Ctrl(0);
			if(3==DisCtrl_Step||0==DisCtrl_Step)
			{
			   DFET_MOS_Ctrl(0);
			} 
			if(1==DisCtrl_Step||0==DisCtrl_Step)
			{
			   if(!BatStatus.Bit.bootflag)
			   {
                  AfeSetMosfet(OFF_DSG_CHG);//Bq76942_Dsg_Pdsg_Off();
			   }
			}				
	    }		    
	}
	else if(PreChgFlag == CHG_MOS_NOR)
	{
	    CFET_MOS_Ctrl(0);
		if(3==DisCtrl_Step||0==DisCtrl_Step)
		{
		   DFET_MOS_Ctrl(0);
		}
		//BatStatus.Bit.bootflag = 0;
	}
#endif	
}

/*****************************************************************************
 函 数 名  : ChgStop
 功能描述  : 关闭充电
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void ChgStop(void)
{
	BatStatus.Bit.Chg = 0;
	
#if 0
	u8 ret = 0;		

	if ((BatStatus.Bit.Chg) && (BmsData.DisChargeCurrent<BMS_DSG_CURR_DET))
	{
		ret =  AfeSetMosfet(OFF_DSG_CHG);//Bq76942_Chg_Pchg_Off();
		if (ret == 0)
		{
//		    CFETOFF_OFF();
			//Delay10us(100);
			if (BatStatus.Bit.Chg)
			{
				BatStatus.Bit.Chg = 0;
				CFET_MOS_Ctrl(0);
				//if(3==DisCtrl_Step)
				if(1!=DisCtrl_Step||2!=DisCtrl_Step)
				{
				   DFET_MOS_Ctrl(0);
				}  
			}
		}
	}
	else
	{
	    if((BatStatus.Bit.Cmos)// || BatStatus.Bit.PCmos)
		 &&((BmsGetMode() != BMS_MODE_DSG)&&(BmsData.DisChargeCurrent<BMS_DSG_CURR_DET)))
	    {
	       ret = AfeSetMosfet(OFF_CHG);//Bq76942_Chg_Pchg_Off(); 
//		   CFETOFF_OFF();
//		   CFET_MOS_Ctrl(0);
	    }
	}
#endif
}
/*****************************************************************************
 函 数 名  : ChgPlugCheck
 功能描述  : 充电器插入、是否有效检测器检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void ChgPlugCheck(void)
{
	static u8 ChgPlugCurCnt = 0;
	static u16 ChgMoveCnt = 0;
	static u8 ChgPlInCnt = 0;
	static u8 ChgPlOutCnt = 0;
	static u8 DisCurCnt = 0;
    #if(MUL_BAG_ENABLE == 1)
    static bool chgClearMarkFlag = false;
    #endif
    
#if 0
	if(TestMode)									// 生产测试模式靠指令清除充电器状态
	{
		ChgPlugCurCnt = 0;
		ChgMoveCnt = 0;
		ChgPlInCnt = 0;
		ChgPlOutCnt = 0;
		DisCurCnt = 0;
		return;
	}
#endif
	/* 检测到放电电流，默认充电器拔出 */
	if(BmsData.DisChargeCurrent > CHG_PLIN_CUR)
	{
		DisCurCnt++;
		if(DisCurCnt > DIS_PLOUT_TIME)
		{
			BatStatus.Bit.ChgIN = 0;
		}
	}
	else
	{
		DisCurCnt = 0;
	}
			
	/* charger 检测要在充电MOS关断的时候才有用 */
	if((!BatStatus.Bit.Cmos)&&(!BatStatus.Bit.PCmos))
	{
		ChgPlugCurCnt = 0;
		ChgMoveCnt = 0;
		
		if((BmsData.PackVoltage > BmsData.BatteryVoltage + CHGR_PLIN_VOL)&&(BmsData.PackVoltage > BmsData.StakVoltage +CHGR_PLIN_VOL))
		{
			ChgPlInCnt ++;	
			ChgPlOutCnt = 0;
			if(ChgPlInCnt > CHG_PLININ_TIME)
			{
			    if(BatStatus.Bit.ChgIN == 0)
			    { 
                    BatStatus.Bit.ChgIN = 1;
                    #if(MUL_BAG_ENABLE == 1)
					 BatStatus.Bit.Active = 1;
                    #endif
//		            BatStatus.Bit.DisOCLock = 0;
					
			#if 0					
                    /* 清除放电状态 */
                    if(BatStatus.Bit.DisDeepUV || BatStatus.Bit.DisUnderVol)
                    {
                        BatStatus.Bit.DisDeepUV  = 0;
                        BmsMode = M_IDLE;/*如果置起来欠压或者深度欠压标志，然后再接入充电器需要清除shutdown模式*/
                    }
                    BatStatus.Byte.B1Dis  &= 0xf8;
                    BatStatus.Bit.DisOCLock= 0;
			#endif					
			    }
			}
		}
		else
		{
			ChgPlInCnt  =0;	
			ChgPlOutCnt ++;
			if(ChgPlOutCnt > CHG_PLIN_TIME)
			{
				BatStatus.Bit.ChgIN = 0;
			}
				
		}
	}
	else
	{
		ChgPlInCnt = 0;
		ChgPlOutCnt = 0;
		/* 充电MOS开启，通过充电电流检测异常 */
		if(BmsData.ChargeCurrent > CHG_PLIN_CUR)
		{
			ChgPlugCurCnt++;
			ChgMoveCnt = 0;
			
			if(ChgPlugCurCnt > CHG_PLININ_TIME)//CHG_PLIN_TIME
			{
				BatStatus.Bit.ChgIN = 1;
                #if(MUL_BAG_ENABLE == 1)
				BatStatus.Bit.Active = 1;
                #endif
			}
		}
		else
		{
			ChgPlugCurCnt = 0;
			ChgMoveCnt++;
			if(ChgMoveCnt > CHG_PLOUT_TIME)
			{
				BatStatus.Bit.ChgIN = 0;
			}
		}
	}
    #if(MUL_BAG_ENABLE == 1)
	if((BatStatus.Bit.HostChg)&&(MulCommOpenChg == 1))
	{
		BatStatus.Bit.ChgIN = 1;
	}
	if (BatStatus.Bit.ChgIN == 0) /**移除充电器再接入 清部分标志位，如充电过流、放电过放-过温 */
	{
		chgClearMarkFlag = false;
	}
	else
	{
		if(chgClearMarkFlag == false)
		{
			if(ReadMtChgPluginState())
			{
				chgClearMarkFlag = true;
				MulBatStatus.Bytes.ChgProt&=0x91;
	            MulBatStatus.Bytes.DisProt&=0x1c;
	            MulBatStatus.Bytes.HardFault=0;
			}
            else
            {
                MulBatStatus.Bytes.ChgProt&=0;
	            MulBatStatus.Bytes.DisProt&=0;
            }
		}
	}			
    #endif
}

/*****************************************************************************
 函 数 名  : SingleOVProtect
 功能描述  : 单节过压保护
 输入参数  :
 返 回 值  :
*****************************************************************************/
void SingleOVProtect(void)
{
	u8 i = 0;
	static uint16_t ChgOverVolTimer[CELL_NUM] = {0};            // 充电单节过充计时器
    static uint16_t ChgOverVolReTimer = 0;                      // 过充恢复计时器
    static uint16_t ChgFullVolReTimer = 0;                      // 满充恢复计时器
//    static uint16_t ChgFcvVolReTimer = 0;                      // 满充恢复计时器
    static uint16_t ChgFullVolTimer = 0;  // 满充计时器
//    static uint32_t ChgFullVolTimer3=0,ChgFullVolTimer2 = 0; 
//    static uint16_t ChgOverVolAlarmTimer = 0;                      // 过充恢复计时器
//    static uint16_t ChgOverVolAlarmReTimer = 0;                      // 过充恢复计时器
	static uint8_t DisRealseCnt = 0;
	
	if(0 == BmsData.BatValidFlag)
	{
    	for(i = 0; i < CELL_NUM; i++)
    	{
            ChgOverVolTimer[i] = 0;
    	}
    	ChgOverVolReTimer = 0;
        ChgFullVolReTimer = 0;
        ChgFullVolTimer = 0;
//        ChgOverVolAlarmReTimer = 0;
//       ChgOverVolAlarmTimer = 0;
        return;
	}
	if(StoreData.lockStateInfo.COV)
	{
	   BatStatus.Bit.ChgOverVol = 1;
		 BatStatus.Bit.ChgFull = 1;
		 StoreData.lockStateInfo.FCC = 1;
//	   BatStatus.Bit.ChgFcv= 1;
	}	
	if(StoreData.lockStateInfo.FCC)
	{
	   BatStatus.Bit.ChgFull = 1;
//	   BatStatus.Bit.ChgFcv= 1;
	}
/*	if(StoreData.lockStateInfo.FCV)
	{
	   BatStatus.Bit.ChgFcv= 1;
	}*/  
//	if((AfeIsOV() == 1)&&(BatStatus.Bit.ChgOverVol==0))
//	if(BatStatus.Bit.ChgOverVol==0)
	if(0)
    {
        BatStatus.Bit.ChgOverVol= 1;
        StoreData.lockStateInfo.COV= 1;
			  BatStatus.Bit.ChgFull = 1;
			  StoreData.lockStateInfo.FCC = 1;
//		BatStatus.Bit.ChgFcv= 1;
//        StoreData.lockStateInfo.FCV = 1;			
//        BatAlarmStates.COV = 1;
        StoreData.OverChargeTime += 1;
		ChgStopCnt = 500;
        DataLogUpdata(BMS_CHGOVERNTC);
		//return 1;
    } 	
	    // 放电解除>0.3A
    if(BmsData.DisChargeCurrent > CHG_OC_DCUR_RE)
    {
        DisRealseCnt++;
        if(DisRealseCnt > 100)
        {
            BatStatus.Bit.ChgOverVol = 0;
            StoreData.lockStateInfo.COV = 0;
	//		BatAlarmStates.COV = 0;
			BatStatus.Bit.ChgFull = 0;
			StoreData.lockStateInfo.FCC = 0;
            BatStatus.Bit.ChgOverCur = 0;
			BatStatus.Bit.PreChgOverCur = 0;
            BatStatus.Bit.ChgOCLock = 0;
            ChgOCLockCnt = 0;
			PreChgOCLockCnt = 0;
        }
    }
    else
    {
        DisRealseCnt = 0;
    }	
	/* 过充检测，每节电芯单独检测 */
	if(0 == BatStatus.Bit.ChgOverVol)
	{
		ChgOverVolReTimer = 0;
    	for(i = 0; i < CELL_NUM; i++)								
    	{
    	    ChgOverVolTimer[i]++;
    	    
    		if((BmsData.CellVoltage[i] < CHG_OVER_VOL))
		//	 &&(AfeIsOV() == 0))	
    		{
    			ChgOverVolTimer[i] = 0;	
    		}

            if(ChgOverVolTimer[i] >= CHG_OVER_VOL_DELAY)
            {
    			BatStatus.Bit.ChgOverVol = 1;
    			StoreData.lockStateInfo.COV = 1;
					BatStatus.Bit.ChgFull = 1;
					StoreData.lockStateInfo.FCC = 1;							
//				BatStatus.Bit.ChgFcv= 1;
//                StoreData.lockStateInfo.FCV = 1;					
    			StoreData.OverChargeTime += 1;
    			DataLogUpdata(BMS_OVERVOL);
#if 1				
				if(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] >= BmsData.CellVoltage[BmsData.CellVoltageMinIndex])
				{
				   SocDataStore.RealStudyCap = BmsData.CellVoltage[BmsData.CellVoltageMaxIndex]-
				   BmsData.CellVoltage[BmsData.CellVoltageMinIndex];
				}  
#endif				
				break;
    		}
    	}
	}
	else
	{
    	for(i = 0; i < CELL_NUM; i++)
    	{
            ChgOverVolTimer[i] = 0;
    	}

    	/* 过充恢复 */
		ChgOverVolReTimer++;
		if((BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > CHG_OVER_VOL_RE))
	//	 ||(AfeIsOV() == 1))	
		{
            ChgOverVolReTimer = 0;
		}
		if(ChgOverVolReTimer >= CHG_OVER_VOL_RE_DELAY)
		{
			BatStatus.Bit.ChgOverVol = 0;
			StoreData.lockStateInfo.COV = 0;
		}
	}
	
	if(0 == BatStatus.Bit.ChgFull)
	{
		ChgFullVolReTimer = 0;
        /* 满充检测 */
		ChgFullVolTimer++;
    	if((BmsData.ChargeCurrent  < CHG_FULL_CUR)
            //&&(BmsData.ChargeCurrent  > 50)
            &&(BmsGetMode() == BMS_MODE_CHG)
    	    &&(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > CHG_FULL_VOL))
    	{
    		if(ChgFullVolTimer > CHG_FULL_VOL_DELAY)
    		{
    			BatStatus.Bit.ChgFull = 1;
    			StoreData.lockStateInfo.FCC = 1;
//				BatStatus.Bit.ChgFcv= 1;
//                StoreData.lockStateInfo.FCV = 1;	
				DataLogUpdata(BMS_OVERVOL);
#if 1				
				if(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] >= BmsData.CellVoltage[BmsData.CellVoltageMinIndex])
				{
				   SocDataStore.RealStudyCap = BmsData.CellVoltage[BmsData.CellVoltageMaxIndex]-
				   BmsData.CellVoltage[BmsData.CellVoltageMinIndex];
				}  
#endif

    		}
    	}
    	else
    	{
    		ChgFullVolTimer = 0;
    	}
	}
	else
	{
	    ChgFullVolTimer = 0;
//		ChgFullVolTimer2 = 0;
//		ChgFullVolTimer3 = 0;
	    /* 满充恢复检测 */
		ChgFullVolReTimer++;
		if(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > CHG_FULL_VOL_RE)
		{
			ChgFullVolReTimer = 0;
		}

		if(ChgFullVolReTimer >= CHG_FULL_VOL_RE_DELAY)
		{
			BatStatus.Bit.ChgFull = 0;
			StoreData.lockStateInfo.FCC = 0;
		}
	}

}
/*****************************************************************************
 函 数 名  : ChgOVCheck
 功能描述  : 充电过充检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
void ChgOVCheck(void)
{
	SingleOVProtect();

}

/*****************************************************************************
 函 数 名  : ChgOCProtect
 功能描述  : 充电过流保护
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void ChgOCProtect(void)
{
	static uint16_t ChgOverCurTimer = 0,ChgOverCurTimer2 = 0;; 
//	static uint16_t ChgOverCurAlarmTimer = 0;
//	static uint16_t ChgOverCurAlarmReTimer = 0;
	
	if((0 == BmsData.BatValidFlag))
    {
        ChgOverCurTimer = 0;
//        ChgOverCurAlarmTimer = 0;
//        ChgOverCurAlarmReTimer = 0;
        return;
    }

// 	if((AfeIsCOC() == 1)&&(BatStatus.Bit.ChgOverCur == 0))
// 	if( (BatStatus.Bit.ChgOverCur == 0) )
 	if(0)
    {
        BatStatus.Bit.ChgOverCur= 1;
//        BatAlarmStates.COC = 1;
        StoreData.OverCurrentTime += 1;
		ChgStopCnt = 500;
        DataLogUpdata(BMS_CHGOVERCUR);
		ChgOcFlag = 3;
    }   
	if(0 == BatStatus.Bit.ChgOverCur)
	{   
    	/* 充电过流1检测 */
	    ChgOverCurTimer++;
    	if((BmsData.ChargeCurrent < CHG_OVER_CUR1))
	//	 &&(AfeIsCOC() == 0))	
    	{
    		ChgOverCurTimer = 0;
    	}
    	if (ChgOverCurTimer >= (CHG_OVER_CUR_DELAY1))
    	{
    		BatStatus.Bit.ChgOverCur = 1;
			ChgOcFlag = 1;
    		StoreData.OverCurrentTime += 1;
    		DataLogUpdata(BMS_CHGOVERCUR);
    	}
    	/* 充电过流2检测 */
	    ChgOverCurTimer2++;
   // 	if(BmsData.ChargeCurrent <= CHG_OVER_CUR2 && AfeIsCOC() == 0)//BmsData.OverChgCur)	
    	if( BmsData.ChargeCurrent <= CHG_OVER_CUR2 )//BmsData.OverChgCur)	
    	{
    		ChgOverCurTimer2 = 0;
    	}
    	if (ChgOverCurTimer2 >= CHG_OVER_CUR_DELAY2)//18000)
    	{
    		BatStatus.Bit.ChgOverCur = 1;
			ChgOcFlag = 2;
    		StoreData.OverCurrentTime += 1;
    		DataLogUpdata(BMS_CHGOVERCUR);
    	}		
	}
	else
	{
        ChgOverCurTimer = 0;
		ChgOverCurTimer2 = 0;
	}

}


/*****************************************************************************
 函 数 名  : ChgOCCheck
 功能描述  : 充电过流检测
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void ChgOCCheck(void)
{
	ChgOCProtect();
}
/*****************************************************************************
 函 数 名  : ChgOTProtect
 功能描述  : 充电过温保护
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void ChgOTProtect(void)
{
    static uint16_t NtcChgTimer = 0;
    static uint16_t NtcChgTimerL = 0;
    static uint16_t NtcChgReTimer = 0;
    static uint16_t NtcChgReTimerL = 0;

	if(BatStatus.Bit.NtcFail||(0 == BmsData.BatValidFlag))
	{
        NtcChgTimer = 0;
        NtcChgTimerL = 0;
        NtcChgReTimer = 0;
        NtcChgReTimerL = 0;

		return;
	}
	if(StoreData.lockStateInfo.COT)
	{
       BatStatus.Bit.ChgOverNtc= 1;
    }	
	if(StoreData.lockStateInfo.CUT)
	{
       BatStatus.Bit.ChgUnderNtc= 1;
    }	
//	if((AfeIsOTC() == 1)&&(BatStatus.Bit.ChgOverNtc == 0))
//	if(BatStatus.Bit.ChgOverNtc == 0)
	if(0)
    {
        BatStatus.Bit.ChgOverNtc= 1;
        StoreData.lockStateInfo.COT = 1;
//        BatAlarmStates.COT = 1;
        StoreData.OverTemperatureTime += 1;
		ChgStopCnt = 500;
        DataLogUpdata(BMS_CHGOVERCUR);
		//return 1;
    } 
	
//	if((AfeIsUTC() == 1)&&(BatStatus.Bit.ChgUnderNtc == 0))
//	if(BatStatus.Bit.ChgUnderNtc == 0)
	if(0)
    {
        BatStatus.Bit.ChgUnderNtc= 1;
        StoreData.lockStateInfo.CUT = 1;
//        BatAlarmStates.CUT = 1;
        StoreData.OverTemperatureTime += 1;
		ChgStopCnt = 500;
        DataLogUpdata(BMS_CHGUNDERNTC);
		//return 1;
    } 
	static uint16_t ChargeCurrentCnt = 0,NtcChgTimer0=0,NtcChgReTimer0=0;
	
    if (0 == BatStatus.Bit.ChgOverNtc0)
    {
    	NtcChgReTimer0 = 0;
		/* 充电过温检测 */
    	NtcChgTimer0++;
		if(BmsData.ChargeCurrent >= CHG_FULL_CUR)
		{
            if(ChargeCurrentCnt <= 1000)
			   ChargeCurrentCnt++;
		}
		else
		{
		    ChargeCurrentCnt = 0;
		}		
        if((BmsData.PackNtcK[BmsData.PackNtcMaxIndex] <= NTC_CHG_HIGH0))
	//	 &&(AfeIsOTC() == 0))	
        {
            NtcChgTimer0 = 0;
        }
        if(NtcChgTimer0 >= CHG_OVER_NTC_DELAY && (ChargeCurrentCnt >= 1000))
        {
            BatStatus.Bit.ChgOverNtc0 = 1;
            //StoreData.lockStateInfo.COT = 1;
            //StoreData.OverTemperatureTime += 1;
            DataLogUpdata(BMS_CHGOVERNTC);
        }
    }
    else
    {
        NtcChgTimer0 = 0;
        /* 充电过温恢复检测 */
        NtcChgReTimer0++;
        if((BmsData.PackNtcK[BmsData.PackNtcMaxIndex] >= NTC_CHG_HIGH_RE))
	//	 ||(AfeIsOTC() == 1))
        {
            NtcChgReTimer0 = 0;
        }
        if(NtcChgReTimer0 >= CHG_OVER_NTC_RE_DELAY)
        {
            BatStatus.Bit.ChgOverNtc0 = 0;
            //StoreData.lockStateInfo.COT = 0;
        }
		if(BMS_MODE_DSG == BmsGetMode())
		{
		    BatStatus.Bit.ChgOverNtc0 = 0;
		}
    }	
    if (0 == BatStatus.Bit.ChgOverNtc)
    {
    	NtcChgReTimer = 0;
		/* 充电过温检测 */
    	NtcChgTimer++;
        if((BmsData.PackNtcK[BmsData.PackNtcMaxIndex] <= NTC_CHG_HIGH))
	//	 &&(AfeIsOTC() == 0))	
        {
            NtcChgTimer = 0;
        }
        if(NtcChgTimer >= CHG_OVER_NTC_DELAY)
        {
            BatStatus.Bit.ChgOverNtc = 1;
            StoreData.lockStateInfo.COT = 1;
            StoreData.OverTemperatureTime += 1;
            DataLogUpdata(BMS_CHGOVERNTC);
        }
    }
    else
    {
        NtcChgTimer = 0;
        /* 充电过温恢复检测 */
        NtcChgReTimer++;
        if((BmsData.PackNtcK[BmsData.PackNtcMaxIndex] >= NTC_CHG_HIGH_RE))
	//	 ||(AfeIsOTC() == 1))
        {
            NtcChgReTimer = 0;
        }
        if(NtcChgReTimer >= CHG_OVER_NTC_RE_DELAY)
        {
            BatStatus.Bit.ChgOverNtc = 0;
            StoreData.lockStateInfo.COT = 0;
        }
    }

    if(0 == BatStatus.Bit.ChgUnderNtc)
    {
        NtcChgReTimerL = 0;
        /* 充电低温检测 */
        NtcChgTimerL++;
        if((BmsData.PackNtcK[BmsData.PackNtcMinIndex]  >= NTC_CHG_LOW))
	//	 &&(AfeIsUTC() == 0))
        {
            NtcChgTimerL = 0;
        }
		if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] <= NTC_FAIL_LOW)
        {
            NtcChgTimerL = 0;
        }			
        if(NtcChgTimerL >= CHG_OVER_NTC_DELAY)
        {
            BatStatus.Bit.ChgUnderNtc = 1;
            StoreData.lockStateInfo.CUT = 1;
            StoreData.OverTemperatureTime += 1;
            DataLogUpdata(BMS_CHGUNDERNTC);
        }

    }
    else
    {
        NtcChgTimerL = 0;
         /* 充电低温恢复检测 */
        NtcChgReTimerL++;
        if((BmsData.PackNtcK[BmsData.PackNtcMinIndex]  <= NTC_CHG_LOW_RE))
	//	 ||(AfeIsUTC() == 1))
        {
            NtcChgReTimerL = 0;
        }
        if(NtcChgReTimerL >= CHG_OVER_NTC_RE_DELAY)
        {
            BatStatus.Bit.ChgUnderNtc = 0;
            StoreData.lockStateInfo.CUT = 0;
        }
    }
#if 0
    if(0 == BatAlarmStates.COT)
    {
    	NtcChgAlarmReTimer = 0;
    	NtcChgAlarmTimer++;
        if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] < NTC_CHG_HIGH_ALARM)
        {
            NtcChgAlarmTimer = 0;
        }
        if(NtcChgAlarmTimer >= CHG_OVER_NTC_DELAY)
        {
            BatAlarmStates.COT = 1;
        }
    }
    else
    {
        NtcChgAlarmTimer = 0;
        NtcChgAlarmReTimer++;
        if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > NTC_CHG_HIGH_ALARM_RE)
        {
            NtcChgAlarmReTimer = 0;
        }
        if(NtcChgAlarmReTimer >= CHG_OVER_NTC_RE_DELAY)
        {
            BatAlarmStates.COT = 0;
        }
    }

    if(0 == BatAlarmStates.CUT)
    {
        NtcChgAlarmReTimerL = 0;
        NtcChgAlarmTimerL++;
        if(BmsData.PackNtcK[BmsData.PackNtcMinIndex]  > NTC_CHG_LOW_ALARM)
        {
            NtcChgAlarmTimerL = 0;
        }
        if(NtcChgAlarmTimerL >= CHG_OVER_NTC_DELAY)
        {
            BatAlarmStates.CUT = 1;
        }
    }
    else
    {
        NtcChgAlarmTimerL = 0;
         /* 充电低温恢复检测 */
        NtcChgAlarmReTimerL++;
        if(BmsData.PackNtcK[BmsData.PackNtcMinIndex]  < NTC_CHG_LOW_ALARM_RE)
        {
            NtcChgAlarmReTimerL = 0;
        }
        if(NtcChgAlarmReTimerL >= CHG_OVER_NTC_RE_DELAY)
        {
            BatAlarmStates.CUT = 0;
        }
    }
#endif		
}

/*****************************************************************************
 函 数 名  : ChgOTCheck
 功能描述  : 充电过温检测
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void ChgOTCheck(void)
{
	ChgOTProtect();
}
#if defined(ENABLE_BANLANCE)
void BalanceCheck(void)
{
     u16 balance_cell;
	 static u16 balerrcnt = 0;

	 balance_cell = BqData.Cell_Balance_Cell;

     if (balance_cell & (1<<BmsData.CellVoltageMinIndex))
     {
         balerrcnt++;
		 if(balerrcnt >= 1000)
		 {
		    balerrcnt = 1000;
			BatStatus.Bit.BalErr = 1;
		 }
     }	 
	 else
	 {
	    if(balerrcnt)
	      balerrcnt--;
	 }
}

uint8_t ChgBalanceLock = 0 ;

/*****************************************************************************
 函 数 名  : ChgBalanceGetSel
 功能描述  : 充电状态下，电芯均衡状态检测
 输入参数  :   
 返 回 值  : 
 			chan_sel: bit位对应需均衡的电芯对应节数
*****************************************************************************/
static u32 ChgBalanceGetSel(void)
{
	u8 i;
	u8 balance_vol_diff;
	u32 chan_sel;			/* 当前需要执行均衡动作的具体节数，奇、偶均衡策略 */
	static u32 chan = 0;	/* 符合均衡条件的所有电芯节数 */
	static u8 swap = 0;
	
	/* 均衡未开启时，需清零均衡通道 */
	if (ChgBalanceLock == 0)
	{
		chan = 0;
	}

	/* 均衡电压初检测: 电压范围在3200mv~3500mv进行均衡处理 */
	//if((BmsData.CellVoltage[BmsData.CellVoltageMinIndex]  < CHG_BALANCE_VOL) 
	//|| (BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > CHG_BALANCE_VOL_M)
	//|| ((BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] - BmsData.CellVoltage[BmsData.CellVoltageMinIndex]) < CHG_BALANCE_VOL_W_RE) )
	if((BmsData.CellVoltage[BmsData.CellVoltageMinIndex]  < SystemData.ProtectData.ChgBalanceStartVol) 
	|| (BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > SystemData.ProtectData.ChgBalanceEndVol)
	|| ((BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] - BmsData.CellVoltage[BmsData.CellVoltageMinIndex]) < SystemData.ProtectData.ChgBalanceVolRe) )
    {
        chan = 0;
        return 0;
	}
	

	for (i=0; i<CELL_NUM; i++)
	{	
		if (chan && (1<<i))
		{
			/* 该节电芯此前已开启均衡，均衡压差阀值为 30mv，设定迟滞区间值 */
			//balance_vol_diff = CHG_BALANCE_VOL_W_RE;
			balance_vol_diff = SystemData.ProtectData.ChgBalanceVolRe;
		}
		else
		{
			/* 该节电芯此前未开启均衡，均衡压差阀值为 50mv */
			//balance_vol_diff = CHG_BALANCE_VOL_W;
            balance_vol_diff = SystemData.ProtectData.ChgBalanceVol;
		}
		//if ( ((BmsData.CellVoltage[i] - BmsData.CellVoltage[BmsData.CellVoltageMinIndex]) >= balance_vol_diff)
			&& (BmsData.CellVoltage[i]>= CHG_BALANCE_VOL) )
		if ( ((BmsData.CellVoltage[i] - BmsData.CellVoltage[BmsData.CellVoltageMinIndex]) >= balance_vol_diff)
			&& (BmsData.CellVoltage[i]>= SystemData.ProtectData.ChgBalanceStartVol) )
		{
			chan |= ((u16)1 << i);
		}
		else
		{
			chan &= ~((u16)1 << i);
		}
	}

	/* 从符合均衡条件的所有电芯节数chan中，确定需要执行均衡的具体节数chan_sel，奇、偶均衡策略 */
	chan_sel = chan;
	if (swap == 0)
	{
		if (chan & 0x55555555)
			chan_sel &= 0x55555555;			
		else
			chan_sel &= 0xAAAAAAAA;

		swap = 1;
	}
	else
	{
		if (chan & 0xAAAAAAAA)
			chan_sel &= 0xAAAAAAAA;
		else
			chan_sel &= 0x55555555;

		swap = 0;
	}
	return chan_sel ;
}

/*****************************************************************************
 函 数 名  : ChgBalanceExit
 功能描述  : 电芯均衡关闭
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void ChgBalanceExit(void)
{
	u8 ret = 0;
	
	if (ChgBalanceLock)
	{			
		ret = AfeBalanceSet(0);
		if (ret == 0)
		{
			ChgBalanceLock = 0;
		}
	}
}

/*****************************************************************************
 函 数 名  : ChgBalance
 功能描述  : 电芯均衡检测
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void ChgBalance(void)
{
	u32 ChSel;
    static uint16_t ChgBalanceTimer = 0;

    // 非充电模式退出均衡
	if(BmsGetMode()!= BMS_MODE_CHG)
	{
		ChgBalanceTimer = 0;
		ChgBalanceExit();		
		return;
	}
	
    ChgBalanceTimer++;
	// CHG_BALANCE_DELAY: 1s 进行一次均衡检测
	//if (ChgBalanceTimer > CHG_BALANCE_DELAY)
	if (ChgBalanceTimer > SystemData.ProtectData.ChgBalanceTime)
	{
		ChgBalanceTimer = 0;
		ChSel = ChgBalanceGetSel();
        if(ChSel != 0)
        {
        	if(0 == AfeBalanceSet(ChSel))
        	{
            	ChgBalanceLock = 1;
        	}
        }
        else
        {
            ChgBalanceExit();
        }
	}
}

#endif

/*******************************************************************************
 ** @ function name : ChgOCRelease
 ** @ Description   : 充电过流自动解除
 ** @ Input param   : void  
 ** @ Return Value  : 
*******************************************************************************/
void ChgOCRelease(void)
{
    static uint16_t ChgOcReTime = 0;
    static uint16_t ChgOCContinousCnt = 0;
    
    /* 充电过流1min自动恢复*/
    if(BatStatus.Bit.ChgOverCur || BatStatus.Bit.PreChgOverCur)
    {
        ChgOcReTime++;
        if(ChgOcReTime >= CHG_OC_ATOU_RE_TIME)
        {
            ChgOCContinousCnt = 1000;      // 10S
            ChgOcReTime = 0;
            
            /* 统计次数 */
            if(BatStatus.Bit.ChgOverCur == 1)
            {
                ChgOCLockCnt++;
            }
            if(BatStatus.Bit.PreChgOverCur == 1)
            {
                PreChgOCLockCnt++;
            }            
            /* 
                1,过流连续出现3次，将锁定保护，不再自动解除
            */
            if(ChgOCLockCnt >= CHG_OC_LOCK_CNT)
            {
                BatStatus.Bit.ChgOCLock = 1;
            }
            if(PreChgOCLockCnt >= PRE_CHG_OC_LOCK_CNT)
            {
                BatStatus.Bit.ChgOCLock = 1;
            } 
		//	if(AfeIsCOC()==0)
		//	{
		//		BatStatus.Bit.ChgOverCur = 0;
		//		ChgOcFlag = 0;
		//	}
			BatStatus.Bit.PreChgOverCur = 0;
            BatStatus.Bit.ChgOverCur = 0;
        }
    }
    else
    {
        ChgOcReTime = 0;

        // 10S内不再次出现保护，清除统计次数
    	if(ChgOCContinousCnt)   
    	{
    		ChgOCContinousCnt--;
        }
        else
        {
            ChgOCLockCnt = 0;
			PreChgOCLockCnt = 0;
        }

    }

}

/*****************************************************************************
 函 数 名  : ChgMosCheck
 功能描述  : 充电MOS检测
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
void ChgMosCheck(void)
{
    static uint16_t ChgMosErrTimer = 0;
    
    if(0 == BmsData.BatValidFlag)
    {
        ChgMosErrTimer = 0;
        return;
    }
    
    if(BatStatus.Bit.ChgMosErr)
    {
        ChgMosErrTimer = 0;
        return;
    }
    
    /* 充电MOS短路 : 未开启充电MOS时,有充电电流路 */
    if((!BatStatus.Bit.PCmos)&&(!BatStatus.Bit.Cmos))//&&(!BatStatus.Bit.AfeFail))
    {
        ChgMosErrTimer++;
        if(BmsData.ChargeCurrent < CHG_MOS_ERR_CUR)
        {
            ChgMosErrTimer = 0;
        }
        
        if (ChgMosErrTimer > CHG_MOS_FAIL_TIME)
        {
        	BatStatus.Bit.ChgMosErr = 1;
        	DataLogUpdata(BMS_CHGMOSERR);
        }
    }
    else
    {
        ChgMosErrTimer = 0;
    }
}
/*****************************************************************************
 函 数 名  : ChgPreCheck
 功能描述  : 开启充电前的过温、过压预检测
 输入参数  :
 返 回 值  :
*****************************************************************************/
static u8 ChgPreCheck(void)
{
        
    if(0 == BmsData.BatValidFlag)
    {
        return 1;
    }
    if(0 == BmsData.TempValid)
    {
        return 1;
    }
	if(BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < BAT_MIN_VALUE)  //低压禁充
    {
        return 1;
    }
#if 0    
    // 容量解除SOC<96%
    if(SocAhCnt.Soc <= SystemData.ProtectData.chgOverVolSocRe)
    {
        BatStatus.Bit.ChgPackOverVol = 0;
        StoreData.lockStateInfo.POV = 0;
        BatAlarmStates.POV = 0;

        BatStatus.Bit.ChgOverVol = 0;
        StoreData.lockStateInfo.COV = 0;
        BatAlarmStates.COV = 0;
        
    }
 #endif	
	/* 锁存充电过温检测 */
	if(StoreData.lockStateInfo.COT)
	{
    	if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > NTC_CHG_HIGH_RE)
        {
        	BatStatus.Bit.ChgOverNtc= 1;
//            BatAlarmStates.COT = 1;
			return 1;
        }
        else
        {
            StoreData.lockStateInfo.COT = 0;
			BatStatus.Bit.ChgOverNtc= 0;
        }
    }
	else
	{
	    if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > NTC_CHG_HIGH)
	    {
        	BatStatus.Bit.ChgOverNtc= 1;
            StoreData.lockStateInfo.COT = 1;	    
	        return 1;
	    }
	}
    
	/* 锁存充电低温检测 */
	if(StoreData.lockStateInfo.CUT)
	{
    	if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] < NTC_CHG_LOW_RE
				&& BmsData.PackNtcK[BmsData.PackNtcMinIndex] > 0)
        {
        	BatStatus.Bit.ChgUnderNtc= 1;
//            BatAlarmStates.CUT = 1;
			return 1;
        }
        else
        {
            StoreData.lockStateInfo.CUT = 0;
			BatStatus.Bit.ChgUnderNtc= 0;
        }
    }
	else
	{
	    if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] < NTC_CHG_LOW 
				&& BmsData.PackNtcK[BmsData.PackNtcMinIndex] > 0)
	    {
        	BatStatus.Bit.ChgUnderNtc= 1;
            StoreData.lockStateInfo.CUT = 1;	    
	        return 1;
	    }
	}
	
#if 0
	/* 锁存充电过充检测 */
	if(StoreData.lockStateInfo.COV)
	{
        if ((BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > CHG_OVER_VOL_RE))
        {
            BatStatus.Bit.ChgOverVol= 1;
            BatAlarmStates.COV= 1;
			return 1;
        }
        else
        {
            StoreData.lockStateInfo.COV = 0;
			BatStatus.Bit.ChgOverVol= 0;
        }
    }
	else
	{
	    if ((BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > CHG_OVER_VOL))
	    {
            BatStatus.Bit.ChgOverVol= 1;
            StoreData.lockStateInfo.COV= 1;	    
	        return 1;
	    }
	}	
#endif	
#ifdef ENABLE_PACK_PROTECT    
    if(StoreData.lockStateInfo.POV)
    {
        if(BmsData.BatteryVoltage > SystemData.ProtectData.chgPackOverVolRe)
        {
            BatStatus.Bit.ChgPackOverVol= 1;
            BatAlarmStates.POV = 1;
			return 1;
        }
        else
        {
            StoreData.lockStateInfo.POV= 0;
        }
    }
	else
	{
	    if ((BmsData.BatteryVoltage > SystemData.ProtectData.chgPackOverVol))
	    {
            BatStatus.Bit.ChgPackOverVol= 1;
            StoreData.lockStateInfo.POV = 1;	    
	        return 1;
	    }
	}	
#endif
	/* 锁存充电过充检测 */
	if(StoreData.lockStateInfo.FCC)
	{
        if (BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > CHG_FULL_VOL_RE)
        {
            BatStatus.Bit.ChgFull= 1;
			return 1;
        }
        else
        {
            StoreData.lockStateInfo.FCC = 0;
			BatStatus.Bit.ChgFull= 0;
        }
    }
	else
	{
	    if ((BmsData.CellVoltage[BmsData.CellVoltageMaxIndex] > CHG_FULL_VOL))
	    {
	        BatStatus.Bit.ChgFull= 1;
	        StoreData.lockStateInfo.FCC = 1;
	        return 1;
	    }
	}
#if 0 	
	if(StoreData.lockStateInfo.FCV)
	{
        if ((SocAhCnt.SocDis > 99) && (BmsData.CellVoltage[BmsData.CellVoltageMinIndex]>=3200)) 
        {
            BatStatus.Bit.ChgFcv= 1;
			return 1;
        }
        else
        {
            StoreData.lockStateInfo.FCV = 0;
			BatStatus.Bit.ChgFcv= 0;
        }
    }
#endif	
	/*else
	{
        if (SocAhCnt.SocDis >= 95)
        {
            BatStatus.Bit.ChgFcv= 1;
			StoreData.lockStateInfo.FCV = 1;
			return 1;
        }	    
	}*/
  
#ifdef AFE_MODEULE  

#endif      

    return 0;
}
/*****************************************************************************
 函 数 名  : ChgStopFlag
 功能描述  : 充电关闭标识检测
 输入参数  :   
 返 回 值  : 
*****************************************************************************/
u8 ChgStopFlag(void)
{  
	if((!BatStatus.Bit.HostChg)&&(MulsingleMode == 0)&&(MulCommOpenChg == 1))//||BmsIsShutdown()||SleepStateIs())
	{ // 双包高压包才用；
	    return 1;
	}
	if((BatStatus.Byte.B0Chg) //|| BatStatus.Bit.ChgFcv 
	 ||(BatStatus.Bit.MosOverNtc))
	{
	    /*ChgStopCnt++;
		if(ChgStopCnt>= 500)
		{
		   ChgStopCnt = 500;
		   return 1;
		}*/
		return 1;
	}
	else
	{
	    ChgStopCnt = 0;
	}

    if(0 == BmsData.BatValidFlag)
    {
        return 1;
    }
    if(0 == BmsData.TempValid)
    {
        return 1;
    }	
#if 0	
	if (!BatStatus.Bit.KeyOn) // 充电不判断按键
	{
		return 1;
	}
#endif

	if (BatStatus.Bit.DisShort || BatStatus.Bit.DiffVolt || BatStatus.Bit.PreDisShort || BatStatus.Bit.DisOverCur
	|| BatStatus.Bit.ChgOCLock || BatStatus.Bit.PreChgOverCur || BatStatus.Bit.ChgOverCur
	|| BatStatus.Bit.RiseNtc || BatStatus.Byte.B2SysErr&0x3F)
	{
		return 1;
	}
//    if(SystemData.OTA_MOS_HoldStatus == 0x55) // OTA升级后，切断2s
//    {
//		return 1;
//	}
	return 0;
}
#ifdef CHGCUR_ENABLE
#define T_SEC  8
typedef struct
{
    u16    t;		   /* control variable, lby_max_t or lby_min_t, unit -40C  */
    u16    Cur;		 /* pmt charge current which calc by temper, unit: 0.01C for Dc chg, 0.1 for ac chg*/
} sChg_CurTableType;
/* table for charge manage */
const sChg_CurTableType  Chg_TemperCurTable1[T_SEC] =
{
    {2731+20,  0}, {2731+50,  20}, {2731+100, 50}, {2731+200, 50},  
    {2731+300, 50}, {2731+450, 50}, {2731+530, 20}, {2731+630, 0}

};
//2731
const sChg_CurTableType Chg_TemperCurTable2[T_SEC] =
{
    {2760,  0}, {2780,  50}, {2880, 50}, {2930, 50},  
    {2980, 85}, {3180, 85}, {3230, 20}, {3231, 0}
};

/* Look up the temper-Cur tabel */
void ChgM_GetCurByTemper(u16 *Cur, u16 MinT, u16 MaxT, const sChg_CurTableType * ChgTable)
{
    u8  i;
    static u16 CurMinT;
    static u16 CurMaxT;

    /* calc charge current by lby_min_t  */
    for (i = 0; i < T_SEC; i++)
    {
        if (MinT <= ChgTable[i].t)
        {
            CurMinT = ChgTable[i].Cur;
            break;
        }
    }
    if(T_SEC == i)
    {
        CurMinT = 0;
    }

    /* calc charge current by lby_max_t  */
    for (i = 0; i < T_SEC; i++)
    {
        if (MaxT <= ChgTable[i].t)
        {
            CurMaxT = ChgTable[i].Cur;
            break;
        }
    }
    if(T_SEC == i)
    {
        CurMaxT = 0;
    }  
    *Cur = CurMinT*INIT_CAP/10000;  
    *(++Cur) = CurMaxT*INIT_CAP/10000;  
}
void ChgBmsReq(void)
{
   uint16_t bmsreqchgv;//,CurTmp[2],chgfull_delay,bms_reqchgcurr;
   //static uint16_t chgfull_cnt;
   //static uint8_t Chg_Cv_Flag=0;

   if(SocDataStore.BattCycleCnt>500)
   	{
   	   bmsreqchgv = 3500;
   	}   
   else if(SocDataStore.BattCycleCnt>300)
   	{
   	   bmsreqchgv = 3500;
   	}
   else if(SocDataStore.BattCycleCnt>50)
   	{
   	   bmsreqchgv = 3500;
   	} 
    else
   	{
   	   bmsreqchgv = 3500;
   	}  
	
    BmsData.LmtChgVolt = bmsreqchgv*CELL_NUM;

}
#endif


u8 ChgErrCheck(void)
{
	if (MulBatStatus.Bytes.ChgProt || MulBatStatus.Bytes.HardFault ) 
        return 0;
    return 1;
}

void ChgMosAbleUpdate(void)
{
    /*有放电电流或无充电禁止或未出现充电电流，则充电mos允许开；
    如果已经允许开，则判断放电电流<0.5a且不允许充电,充电mos禁止开*/
    static u8 delaychgable,delaychgdisable,chgcurlockdelay,lastchgable;
    u8 chgable=ChgErrCheck();
   
    if(chgable==0)
    {/*不能充电情况下出现充电电流，则充电电流锁置位，不再主动允许cmos开,有放电电流或允许充电情况下可以清掉锁*/
        if(ChgCurAvg>CHG_SLEEP_CUR)
        {
            delaychgable = 0;
            if(chgcurlockdelay++>30)
                ChgCurLock = 0x5a;
        }
        else chgcurlockdelay= 0;
    }
    else 
    {
        ChgCurLock  = 0;
        chgcurlockdelay=0;
    }
    if(MulBatStatus.Bits.ChgAble)
    {/*从能正常充电到异常，如果有充电电流，清除一下充电允许*/
        if(chgable==0)
        {
            if(lastchgable)
            {
                if(ChgCurAvg>CHG_SLEEP_CUR)
                {
                    MulBatStatus.Bits.ChgAble = 0;
                    delaychgable = 0;
                    ChgCurLock = 0x5a;
                }
            }
        }
        lastchgable = chgable;
    }
    /*有充电器在情况下触发了充电保护且无放电电流，关充电mos允许*/
    if(MulBatStatus.Bits.ChgPlugin&&DisCurAvg<DIS_UNLOAD_CUR&&(MulBatStatus.Bits.ChgFC||MulBatStatus.Bits.ChgOV))
    {
        MulBatStatus.Bits.ChgAble = 0;
        delaychgable = 0;
    }
    if(MulBatStatus.Bits.ChgAble==0||ChgCurLock==0)
    {
        delaychgdisable=0;
        if( (DisCurAvg>DIS_UNLOAD_CUR) || chgable==1 || (ChgCurLock==0) )
        {/*有放电电流或允许充电或未充电电流锁下允许充电MOS开*/
            if(delaychgable++>50)
            {
                MulBatStatus.Bits.ChgAble = 1;
                if(DisCurAvg>DIS_UNLOAD_CUR&&ChgCurLock)
                    ChgCurLock = 0;
            }
        }
        else delaychgable = 0;
    }
    else 
    {
        delaychgable = 0;
        if(DisCurAvg<DIS_UNLOAD_CUR&&chgable==0)
        {
            if(delaychgdisable++>80||(ChgCurLock))
                MulBatStatus.Bits.ChgAble = 0;
        }
        else delaychgdisable = 0;
    }
    
        // MCU运放过流保护
#ifdef OPA_COC_EN
//    if (BatOpaCurGet() < CHG_OVER_CUR_OPA)
//	{
//		ChgOverCurTimer[2] = 0;
//	}
//	if (ChgOverCurTimer[2] > CHG_OVER_CUR_OPA_DELAY)
//	{
//		BatStatus.Bits.ChgOC = 1;
//        BatStatus.Bits.ChgPlugin = 1;
//	}    
#endif
}


/*****************************************************************************
 函 数 名  : ChgProtcetCheck
 功能描述  : 充电状态检测
 输入参数  : void
 返 回 值  : void
*****************************************************************************/
void ChgProtcetCheck(void)
{
    u8 ret = 0;
    static u16 ResetCnt; 
	ChgPlugCheck();
	ChgOVCheck();			/* 充电过充检测 */
	ChgOCCheck();			/* 充电过流检测 */
	ChgOTCheck();			/* 充电过温检测 */
#if defined(ENABLE_BANLANCE)
	ChgBalance();			/* 充电均衡  */
#endif
//    BalanceCheck();
#ifdef CHGCUR_ENABLE
    ChgBmsReq();
#else
	  BmsData.LmtChgVolt = 28800;	
#endif
//	ChgPreCtrl();
    //PChgCheck();
    ChgMosCheck();      	/* 充电mos检测 */
    
    ChgMosAbleUpdate();		/* 并包使用 */
    
	ChgOCRelease();         /* 充电过流/预充过流自动恢复 */
    DsgSopFunction();  /* 放电SOP计算 */
    ChgSopFunction();  /* 充电SOP计算 */
	//ChgPreCheck();          /* 锁存状态解除 */
    #if(MUL_BAG_ENABLE == 1)
//    ChgCurCheck(); // 原来 也没有调用；
//    ChgTimerCallBack(ChgSmallCurTimer); // 原来 也没有调用；
    #endif
//    ChgMosAbleUpdate();
	/* 充电关闭检测 */	
	ret = ChgStopFlag();
	if (ret == 1)
	{		
		ChgStop();
		return;
	}

	if (!BatStatus.Bit.Chg)
	{   
		if (ChgPreCheck() == 0)
		{	
            BatStatus.Bit.Chg = 1;
            #if(MUL_BAG_ENABLE == 1)
            BatStatus.Bit.Active = 1;
            #endif
		}
		ResetCnt = 0;
	}
	else if((BatStatus.Bit.Chg) && !BatStatus.Bit.Cmos && !BatStatus.Bit.PCmos)
	{
	    ResetCnt++;
		if(ResetCnt>600)
		{
			// 读取存储boot页的信息
			DataFlashSystemRead();
			SocDataTimingSave();
			DataFlashSystemWrite();
			DataFlashStoreWrite();
			Delay1ms(20);
			
			HwMcuReset();		// 软件复位
			// Trap the CPU
			while(1);
		}
	}
}

