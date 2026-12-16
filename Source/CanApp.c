/**********************************************************************
                                                 CAN MODULE
 ***********************************************************************
 File Name: CanApp.c

 Description: This module is used to control get tx and rx application message to software buffers.

 Author                Date                      Vertion            Change
 xxl                    2017/12/11              V1.0               Create.
 xxl                    2018/02/24              V2.0               Allocate soft buffer for each tx mailbox.
***********************************************************************

***********************************************************************/
#define  _CANAPP_C_

#include "CanApp.h"
#include "SW_CAN_Protocol.h"
#include "dataflash.h"
#include "SocCalc.h"
#include "AfeFunctional.h"
#include "gotoboot.h"
#include "BmsCtrl.h"
#include "SystemDefs.h"
#include "Event.h"
#include "n32l40x.h"
#include "ParaPack.h"
#include "PCF85063A.h"


#include "multican.h"


extern uint8_t Time10msMark;

static uint16_t CanApp_Cnt[3];
static CanTxMessage CanApp_TxMsg[CANAPP_TX_MSG_NUM];
static uint16_t CanApp_SdoIndex;
static uint8_t  CanApp_SdoSubIndex;
//static uint8_t CanApp_SdoCmdSpec;
static uint8_t CanApp_Id;

uint8_t CanApp_CurMsgNum;
uint8_t CanApp_ReqMsgNum;
static uint8_t CanApp_TestTxNum = 0U;

 #if (INSERT_ENABLE == 1) 
uint8_t AcCanAPP_insertMode = 0;
MtBmsDataStr MtBmsDataInsert[1];
 MtBmsDataStr MyBmsDataInset;
int16_t Insert_I = 0;
int16_t Insert_Vpack = 0;
#endif

queue  AppTxQueue;

#define LENGTH(x) (x)
static const uint8_t CMD_SPEC[4] = {0x4FU,0x4BU,0x47U,0x43U}; 

static const stCanReadDataType CAN_DATA[] = 
{
	{NULL, 0x4010U, 0x00U, LENGTH(1U)}, // 0x15   电芯数量
	{NULL, 0x4011U, 0x00U, LENGTH(1U)}, // 0x15   温度数量
	{NULL, 0x4012U, 0x00U, LENGTH(4U)}, // 0x15   BOOT软件版本
	{NULL, 0x4013U, 0x00U, LENGTH(4U)}, // 0x15   应用软件版本
	{NULL, 0x4014U, 0x00U, LENGTH(4U)}, // 0x15   硬件版本
	{NULL, 0x4015U, 0x00U, LENGTH(4U)}, // 0x15   运行总时间

	{NULL, 0x4016U, 0x00U, LENGTH(2U)}, // 0x14  总电压
	{NULL, 0x4017U, 0x00U, LENGTH(4U)}, // 0x10 电流
	{NULL, 0x4018U, 0x00U, LENGTH(4U)}, // 0x12  额定容量	
	{NULL, 0x4019U, 0x00U, LENGTH(4U)}, // 0x11  满充容量
	{NULL, 0x4020U, 0x00U, LENGTH(4U)}, // 0x13  剩余容量
	
	{NULL, 0x4021U, 0x00U, LENGTH(1U)}, // 0x15   RSOC
	{NULL, 0x4022U, 0x00U, LENGTH(1U)}, // 0x15   SOH
	{NULL, 0x4023U, 0x00U, LENGTH(2U)}, // 0x16   循环次数
	
	{NULL, 0x4024U, 0x00U, LENGTH(2U)}, // 0x17   保护状态字节
	{NULL, 0x4025U, 0x00U, LENGTH(2U)}, // 0x18   报警状态字节
	{NULL, 0x4026U, 0x00U, LENGTH(2U)}, // 0x19   BMS状态字节
	{NULL, 0x4026U, 0x01U, LENGTH(2U)}, // 0x19   AFE状态字节
	{NULL, 0x4027U, 0x00U, LENGTH(2U)}, // 0x1A   均衡状态字节

	{NULL, 0x4028U, 0x00U, LENGTH(2U)}, // 0x1B   电芯温度1
	{NULL, 0x4028U, 0x01U, LENGTH(2U)}, // 0x1C   电芯温度2
	{NULL, 0x4028U, 0x02U, LENGTH(2U)}, // 0x1D   功率板温度
	{NULL, 0x4028U, 0x03U, LENGTH(2U)}, // 0x1E   环境温度
	{NULL, 0x4028U, 0x04U, LENGTH(2U)}, // 0x1F	 电芯温度1
	{NULL, 0x4028U, 0x05U, LENGTH(2U)}, // 0x20	 电芯温度2
	{NULL, 0x4028U, 0x06U, LENGTH(2U)}, // 0x21	 电芯温度2
	{NULL, 0x4028U, 0xffU, LENGTH(2U)}, // 0x21	 所有温度
		
	{NULL, 0x4029U, 0x00U, LENGTH(2U)}, // 0x22    cell1电压
	{NULL, 0x4029U, 0x01U, LENGTH(2U)}, // 0x23	 cell2电压
	{NULL, 0x4029U, 0x02U, LENGTH(2U)}, // 0x24	 cell3电压
	{NULL, 0x4029U, 0x03U, LENGTH(2U)}, // 0x25	 cell4电压
	{NULL, 0x4029U, 0x04U, LENGTH(2U)}, // 0x26	 cell5电压
	{NULL, 0x4029U, 0x05U, LENGTH(2U)}, // 0x27	 cell6电压
	{NULL, 0x4029U, 0x06U, LENGTH(2U)}, // 0x28	 cell7电压
	{NULL, 0x4029U, 0x07U, LENGTH(2U)}, // 0x29	 cell8电压
	{NULL, 0x4029U, 0x08U, LENGTH(2U)}, // 0x22    cell1电压
	{NULL, 0x4029U, 0x09U, LENGTH(2U)}, // 0x23	 cell2电压
	{NULL, 0x4029U, 0x0AU, LENGTH(2U)}, // 0x24	 cell3电压
	{NULL, 0x4029U, 0x0BU, LENGTH(2U)}, // 0x25	 cell4电压
	{NULL, 0x4029U, 0x0CU, LENGTH(2U)}, // 0x26	 cell5电压
	{NULL, 0x4029U, 0x0DU, LENGTH(2U)}, // 0x27	 cell6电压
	{NULL, 0x4029U, 0x0EU, LENGTH(2U)}, // 0x28	 cell7电压
	{NULL, 0x4029U, 0xFFU, LENGTH(2U)}, // 0x29	 cell8电压

	{NULL, 0x4052U, 0x00U, LENGTH(2U)}, // 0x2A  重启次数
	{NULL, 0x4053U, 0x00U, LENGTH(1U)}, // 0x2B	 剩余充电时间
	{NULL, 0x4054U, 0x00U, LENGTH(1U)}, // 0x2C	 剩余放电时间
	{NULL, 0x4055U, 0x00U, LENGTH(2U)}, // 0x2D	 瞬时放电功率
	{NULL, 0x4056U, 0x00U, LENGTH(1U)}, // 0x2E	 容量学习状态
	{NULL, 0x4057U, 0x00U, LENGTH(4U)}, // 0x2F	 最后一次学习的实际容量
	{NULL, 0x4058U, 0x00U, LENGTH(1U)}, // 0x30	 成功触发学习的次数
	{NULL, 0x4061U, 0x00U, LENGTH(1U)}, // 0x31	 充电MOS控制状态 
	{NULL, 0x4065U, 0x00U, LENGTH(4U)}, // 0x32	 最大充电/放电电流
	{NULL, 0x4066U, 0x00U, LENGTH(2U)}, // 0x33	 最大充电电压
	{NULL, 0x4067U, 0x00U, LENGTH(2U)}, // 0x34	并包告警/故障状态

	{NULL, 0x4068U, 0x00U, LENGTH(4U)}, // 历史故障码+年+月
	{NULL, 0x4068U, 0x01U, LENGTH(4U)}, // 历史故障日+时+分
	{NULL, 0x4068U, 0x02U, LENGTH(4U)}, // 历史故障秒+BMS状态1和2
	{NULL, 0x4068U, 0x03U, LENGTH(4U)}, // 历史故障BMS状态3、4、5
	{NULL, 0x4068U, 0x04U, LENGTH(4U)}, // 历史故障单体电压1和2
	{NULL, 0x4068U, 0x05U, LENGTH(4U)}, // 历史故障单体电压2和3
	{NULL, 0x4068U, 0x06U, LENGTH(4U)}, // 历史故障单体电压4和5
	{NULL, 0x4068U, 0x07U, LENGTH(4U)}, // 历史故障单体电压5和6
	{NULL, 0x4068U, 0x08U, LENGTH(4U)}, // 历史故障单体电压7和8
	{NULL, 0x4068U, 0x09U, LENGTH(4U)}, // 历史故障单体电压8+单体温度1和2
	{NULL, 0x4068U, 0x0AU, LENGTH(4U)}, // 历史故障单体温度3和4+总电压低
	{NULL, 0x4068U, 0x0BU, LENGTH(4U)}, // 历史故障总电压高+放电电流
	{NULL, 0x4068U, 0x0CU, LENGTH(4U)}, // 历史故障充电电流+SOC
	{NULL, 0x4068U, 0x0DU, LENGTH(4U)}, // 历史故障SOH+循环次数
	{NULL, 0x4068U, 0x0EU, LENGTH(4U)}, // 历史故障剩余容量+运行模式
	{NULL, 0x4068U, 0xFFU, LENGTH(4U)}, // 以上0x00~0x11所有历史数据

	{NULL, 0x4069U, 0x00U, LENGTH(4U)}, // 0x36	SN码，电池收到数据 回复8帧数据，从00~07

};
void Bat_TemperRiseCalc(void) 
{
    static u8 MinVBakFlag,MaxTBakFlag,MinVRiseCnt,MaxTRiseCnt;
	static u8 MinVRiseFlag,MaxTRiseFlag;
    static u16 MinVBak,MaxTBak,MinVCalcCnt,MaxTCalcCnt;
	static u16 MinVCalcCLearCnt,MaxTCalcCLearCnt;
    if((0 == MaxTBakFlag) && (0 != BmsData.PackNtcK[BmsData.PackNtcMaxIndex]))
    { 
        MaxTBakFlag = 1; 
		MaxTCalcCnt = 0;
        MaxTBak = BmsData.PackNtcK[BmsData.PackNtcMaxIndex]; 
    }
	else if(MaxTBakFlag)
	{
	    if(MaxTCalcCnt < 100)  // 1 S  //
	    {
	        MaxTCalcCnt++;
	    }
	    else
	    {
	       MaxTBakFlag = 0;
	       if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > (MaxTBak+10))
	       {
	           MaxTCalcCLearCnt = 0;
	           MaxTRiseCnt++;
			   if(MaxTRiseCnt>=3)
			   	 MaxTRiseFlag = 1;
	       }
		   else
		   {
		      if(MaxTRiseFlag)
		      {
		         MaxTCalcCLearCnt++;
				 if(MaxTCalcCLearCnt > 600)   //1min clear
				 {
				    MaxTRiseFlag = 0;
					MaxTCalcCLearCnt = 0;
				 }
		      }
		      if(MaxTRiseCnt)
			  	MaxTRiseCnt--;
		   }
	    }
	}
	else
	{
        MaxTBakFlag = 0;
	}		
    if((0 == MinVBakFlag) && (0 != BmsData.CellVoltage[BmsData.CellVoltageMinIndex]))
    { 
        MinVBakFlag = 1; 
		MinVCalcCnt = 0;
        MinVBak = BmsData.CellVoltage[BmsData.CellVoltageMinIndex]; 
    }
	else if(MinVBakFlag)
	{
	    if(MinVCalcCnt < 100)  // 1 S  //
	    {
	        MinVCalcCnt++;
	    }
	    else
	    {
	       MinVBakFlag = 0;
	       if(BmsData.CellVoltage[BmsData.CellVoltageMinIndex] < (MinVBak*3)>>2)
	       {
	           MinVCalcCLearCnt = 0;
	           MinVRiseCnt++;
			   if(MinVRiseCnt>=1)
			   	 MinVRiseFlag = 1;
	       }
		   else
		   {
		      if(MinVRiseFlag)
		      {
		         MinVCalcCLearCnt++;
				 if(MinVCalcCLearCnt > 600)   //1min clear
				 {
				    MinVRiseFlag = 0;
					MinVCalcCLearCnt = 0;
				 }
		      }
		      if(MinVRiseCnt)
			  	MinVRiseCnt--;
		   }
	    }
	}
	else
	{
        MinVBakFlag = 0;
	}

	if((MinVRiseFlag && MaxTRiseFlag) 
	 ||(MaxTRiseFlag && BatStatus.Bit.DisOverNtc))	
	{
	   UartBmsProtectStatus.TempRiseProtect = 1;
	   BatStatus.Bit.RiseNtc = 1;
	}
}

//告警产生和消除函数
void WarningFun(void)
{  
    static u16 socdelay;
    if(SocAhCnt.SocDis<CV_SOC_WARNING&&UartBmsAlarmStatus.LowCapicityAlarm==0)
    {
        socdelay ++;
        if(socdelay > WARNINGDELAY09)
        {
            UartBmsAlarmStatus.LowCapicityAlarm                           = 1; //低电量告警
            socdelay = 0;
        }
    }
    else if(SocAhCnt.SocDis>CV_SOC_WARNING_RE&&UartBmsAlarmStatus.LowCapicityAlarm==1)
    {
        socdelay ++;
        if(socdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.LowCapicityAlarm                           = 0; //低电量告警解除
            socdelay = 0; 
        }
    }
    else socdelay = 0;
    
    static u16 tovdelay;
    if(BmsData.BatteryVoltage > OV_PACK_WARNING&&UartBmsAlarmStatus.PackHvAlarm==0)
    {
        tovdelay ++;
        if(tovdelay > WARNINGDELAY05)
        {
            UartBmsAlarmStatus.PackHvAlarm                           = 1; //总体过充告警
            tovdelay = 0;
        }
    }
    else if(BmsData.BatteryVoltage < OV_PACK_WARNING_RE&&UartBmsAlarmStatus.PackHvAlarm==1)
    {
        tovdelay ++;
        if(tovdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.PackHvAlarm                           = 0; //总体过充告警解除
            tovdelay = 0; 
        }
    }
    else tovdelay = 0;
     
    static u16 tuvdelay;
    if(BmsData.BatteryVoltage < UV_PACK_WARNING&&UartBmsAlarmStatus.PackLvAlarm==0)
    {
        tuvdelay ++;
        if(tuvdelay > WARNINGDELAY09)
        {
            UartBmsAlarmStatus.PackLvAlarm                           = 1; //总体过放告警
            tuvdelay = 0;
        }
    }
    else if(BmsData.BatteryVoltage > UV_PACK_WARNING_RE&&UartBmsAlarmStatus.PackLvAlarm==1)
    {
        tuvdelay ++;
        if(tuvdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.PackLvAlarm                           = 0; //总体过放告警解除
            tuvdelay = 0; 
        }
    }
    else tuvdelay = 0; 
    
    static u16 covdelay;
    if(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex]>OV_CELL_WARNING&&UartBmsAlarmStatus.ChgFullAlarm==0)
    {
        covdelay ++;
        if(covdelay > WARNINGDELAY09)
        {
            UartBmsAlarmStatus.ChgFullAlarm                           = 1; //单体过充告警
            covdelay = 0;
        }
    }
    else if(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex]<OV_CELL_WARNING_RE&&UartBmsAlarmStatus.ChgFullAlarm==1)
    {
        covdelay ++;
        if(covdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.ChgFullAlarm                           = 0; //单体过充告警解除
            covdelay = 0; 
        }
    }
    else covdelay = 0; 
    
    static u16 duvdelay;
    if(BmsData.CellVoltage[BmsData.CellVoltageMinIndex]<UV_CELL_WARNING && UartBmsAlarmStatus.DcgLvAlarm==0)
    {
        duvdelay ++;
        if(duvdelay > WARNINGDELAY05)
        {
            UartBmsAlarmStatus.DcgLvAlarm                           = 1; //单体过放告警
            duvdelay = 0;
        }
    }
    else if(BmsData.CellVoltage[BmsData.CellVoltageMinIndex]>UV_CELL_WARNING_RE&&UartBmsAlarmStatus.DcgLvAlarm==1)
    {
        duvdelay ++;
        if(duvdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.DcgLvAlarm                           = 0; //单体过放告警解除
            duvdelay = 0; 
        }
    }
    else duvdelay = 0; 
     
    #if 0
    static u16 cocdelay;
    if(BmsData.ChargeCurrent > CHG_OC_WARNING&&UartBmsAlarmStatus.ChgCurrAlarm==0)
    {
        cocdelay ++;
        if(cocdelay > WARNINGDELAY80)
        {
            UartBmsAlarmStatus.ChgCurrAlarm                           = 1; //充电过流告警
            cocdelay = 0;
        }
    }
    else if(BmsData.ChargeCurrent < CHG_OC_WARNING_RE&&UartBmsAlarmStatus.ChgCurrAlarm==1)
    {
        cocdelay ++;
        if(cocdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.ChgCurrAlarm                           = 0; //充电过流告警解除
            cocdelay = 0; 
        }
    }
    else cocdelay = 0;  
    #endif
    static u16 mcotdelay;
    if((BmsData.MosNtcK[BmsData.MosNtcMaxIndex]>DIS_MOT_WARNING || BmsData.PreRNtcK>DIS_MOT_WARNING)
			&& UartBmsAlarmStatus.MosHighTempAlarm==0)
    {
        mcotdelay ++;
        if(mcotdelay > WARNINGDELAY09)
        {
            UartBmsAlarmStatus.MosHighTempAlarm                           = 1; //充电MOS过温告警
            mcotdelay = 0;
        }
    }
    else if(BmsData.MosNtcK[BmsData.MosNtcMaxIndex]<DIS_MOT_WARNING_RE && BmsData.PreRNtcK<DIS_MOT_WARNING_RE
			&& UartBmsAlarmStatus.MosHighTempAlarm==1)
    {
        mcotdelay ++;
        if(mcotdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.MosHighTempAlarm                           = 0; //充电MOS过温告警解除
            mcotdelay = 0; 
        }
    }
    else mcotdelay = 0;   
    
    static u16 cotdelay;
    if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > CHG_BOT_WARNING&&UartBmsAlarmStatus.ChgHighTempAlarm==0&&BatStatus.Bit.ChgIN)
    {
        cotdelay ++;
        if(cotdelay > WARNINGDELAY09)
        {
            UartBmsAlarmStatus.ChgHighTempAlarm                           = 1; //充电时电芯过温告警
            cotdelay = 0;
        }
    }
    else if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] < CHG_BOT_WARNING_RE&&UartBmsAlarmStatus.ChgHighTempAlarm==1)
    {
        cotdelay ++;
        if(cotdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.ChgHighTempAlarm                           = 0; //充电时电芯过温告警解除
            cotdelay = 0; 
        }
    }
    else cotdelay = 0;   
    
    static u16 cutdelay;
    if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] < CHG_BUT_WARNING&&UartBmsAlarmStatus.ChgLowTempAlarm==0&&BatStatus.Bit.ChgIN)
    {
        cutdelay ++;
        if(cutdelay > WARNINGDELAY09)
        {
            UartBmsAlarmStatus.ChgLowTempAlarm                           = 1; //充电时电芯低温告警
            cutdelay = 0;
        }
    }
    else if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] > CHG_BUT_WARNING_RE&&UartBmsAlarmStatus.ChgLowTempAlarm==1)
    {
        cutdelay ++;
        if(cutdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.ChgLowTempAlarm                           = 0; //充电时电芯低温告警解除
            cutdelay = 0; 
        }
    }
    else cutdelay = 0;   
    
    #if 0
     static u16 docdelay;
    if(BmsData.DisChargeCurrent > DIS_OC_WARNING&&UartBmsAlarmStatus.DchCurrAlarm==0)
    {
        docdelay ++;
        if(docdelay > WARNINGDELAY80)
        {
            UartBmsAlarmStatus.DchCurrAlarm                           = 1; //放电过流告警
            docdelay = 0;
        }
    }
    else if(BmsData.DisChargeCurrent < DIS_OC_WARNING_RE&&UartBmsAlarmStatus.DchCurrAlarm==1)
    {
        docdelay ++;
        if(docdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.DchCurrAlarm                           = 0; //放电过流告警解除
            docdelay = 0; 
        }
    }
    else docdelay = 0;   
    #endif
    static u16 dotdelay;
    if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] > DIS_BOT_WARNING&&UartBmsAlarmStatus.DchHighTempAlarm==0)
    {
        dotdelay ++;
        if(dotdelay > WARNINGDELAY09)
        {
            UartBmsAlarmStatus.DchHighTempAlarm                           = 1; //放电时电芯过温告警
            dotdelay = 0;
        }
    }
    else if(BmsData.PackNtcK[BmsData.PackNtcMaxIndex] < DIS_BOT_WARNING_RE&&UartBmsAlarmStatus.DchHighTempAlarm==1)
    {
        dotdelay ++;
        if(dotdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.DchHighTempAlarm                           = 0; //放电时电芯过温告警解除
            dotdelay = 0; 
        }
    }
    else dotdelay = 0;   
    
    static u16 dutdelay;
    if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] < DIS_BUT_WARNING&&UartBmsAlarmStatus.DchLowTempAlarm==0)
    {
        dutdelay ++;
        if(dutdelay > WARNINGDELAY09)
        {
            UartBmsAlarmStatus.DchLowTempAlarm                           = 1; //放电时电芯低温告警
            dutdelay = 0;
        }
    }
    else if(BmsData.PackNtcK[BmsData.PackNtcMinIndex] > DIS_BUT_WARNING_RE&&UartBmsAlarmStatus.DchLowTempAlarm==1)
    {
        dutdelay ++;
        if(dutdelay > WARNINGCLRDELAY)
        {
            UartBmsAlarmStatus.DchLowTempAlarm                           = 0; //放电时电芯低温告警解除
            dutdelay = 0; 
        }
    }
    else dutdelay = 0; 

	CanApp_StatusUp();
}

void CanApp_StatusUp(void)
{
     UartBmsProtectStatus.CellLowVolProtect = BatStatus.Bit.DisUnderVol;
     UartBmsProtectStatus.CellHighVolProtect = BatStatus.Bit.ChgOverVol|BatStatus.Bit.ChgFull;
     //UartBmsProtectStatus.PackLowVolProtect = BatStatus.Bit.DisUnderVol;
     //UartBmsProtectStatus.PackHighVolProtect = BatStatus.Bit.ChgOverVol;
     if(DchOcFlag==3 && BatStatus.Bit.DisOverCur)
     {
        UartBmsProtectStatus.DchOcProtect2 = 1;
     }
     else if(DchOcFlag==2 && BatStatus.Bit.DisOverCur)
     {
        UartBmsProtectStatus.DchOcProtect2 = 1;
     }
     else if(DchOcFlag==1 && BatStatus.Bit.DisOverCur)
     {
        UartBmsProtectStatus.DchOcProtect1 = 1;
     }
	 else
	 {
	    UartBmsProtectStatus.DchOcProtect1 = 0;
		UartBmsProtectStatus.DchOcProtect2 = 0;
	 }
     UartBmsProtectStatus.DchShProtect = BatStatus.Bit.DisShort|BatStatus.Bit.PreDisShort;
	 
     if(ChgOcFlag==3 && BatStatus.Bit.ChgOverCur)
     {
        UartBmsProtectStatus.ChgOcProtect2 = 1;
     }
     else if(ChgOcFlag==2 && BatStatus.Bit.ChgOverCur)
     {
        UartBmsProtectStatus.ChgOcProtect2 = 1;
     }
     else if(ChgOcFlag==1 && BatStatus.Bit.ChgOverCur)
     {
        UartBmsProtectStatus.ChgOcProtect1 = 1;
     }
	 else
	 {
	    UartBmsProtectStatus.ChgOcProtect1 = 0;
		UartBmsProtectStatus.ChgOcProtect2 = 0;
	 }	 
	 UartBmsProtectStatus.DcgHighTempProtect = BatStatus.Bit.DisOverNtc|BatStatus.Bit.DisOverNtc0;
	 UartBmsProtectStatus.DcgLowTempProtect = BatStatus.Bit.DisUnderNtc;
	 UartBmsProtectStatus.ChgHighTempProtect = BatStatus.Bit.ChgOverNtc|BatStatus.Bit.ChgOverNtc0;
	 UartBmsProtectStatus.ChgLowTempProtect = BatStatus.Bit.ChgUnderNtc;
	 UartBmsProtectStatus.MosHighTempProtect = BatStatus.Bit.MosOverNtc;
	 
     UartBmsAlarmStatus.CurrDetectErrAlarm = BatStatus.Bit.ChgMosErr|BatStatus.Bit.DisMosErr;
	 UartBmsAlarmStatus.AfeErrAlarm = BatStatus.Bit.AfeFail;
	 UartBmsAlarmStatus.NtcErrAlarm = BatStatus.Bit.NtcFail|BatStatus.Bit.MosNtcFail;
	 UartBmsStatus.DchMos = BatStatus.Bit.Dmos;
	 UartBmsStatus.ChgMos = BatStatus.Bit.Cmos;
	 UartBmsStatus.PreDch = BatStatus.Bit.PDmos;
	 UartBmsStatus.PreChg = BatStatus.Bit.PCmos;
	 
	UartBmsStatus.Dching = MtBmsAllow.bit.DisMosAllow;			// RCV1
	 
	UartBmsStatus.Chging = MtBmsAllow.bit.ChgMosAllow;			// RCV2
	 
	UartBmsStatus.Dchenable = AfeDmos;							// RCV3
	 
	UartBmsStatus.Chgenable = AfeCmos;							// RCV4
	 
	 
#if 0	 
	 UartBmsStatus.Dching = 0;
	 if(BmsGetMode() == BMS_MODE_DSG)
	 	UartBmsStatus.Dching = 1;
	 UartBmsStatus.Chging = 0;
	 if(BmsGetMode() == BMS_MODE_CHG)
	 	UartBmsStatus.Chging = 1;	
	 	
#endif
	 	
	 	
	 	 
	 UartBmsStatus.Alarm = 0;
	 if(UartBmsAlarmStatus.Flag)
	 	UartBmsStatus.Alarm = 1;
	 UartBmsStatus.Protect = 0;
	 if(UartBmsProtectStatus.Flag)
	 	UartBmsStatus.Protect = 1;	
     UartBalanceStatus.Flag = qcgChip.cb_status;

}
void CanApp_LoadData(void)
{
  CanTxMessage *TxMsgPtr;
	uint16_t u16Value;
	uint32_t u32Value;
    int16_t i16V;
	static uint8_t LifeTime=0,LifeCnt=1;
    static uint8_t canStopNum = 0;
    uint8_t tempValue = 0;
	extern int16_t CaChg_MaxChgI_is; // 最大允许充电电流；
    extern int16_t CaChg_MaxDsgI_is; // 最大允许放电电流；
	
	if (true == BmsIsShutdown())/**延时保证对方收到**/
    {
        canStopNum++;
        if(canStopNum >= 5)
        {
           canStopNum =  5;
           return;
        } 
    }
    else
    {
       canStopNum = 0;
    }
	
	BMS_Can_Id = 1;
//	#ifdef MY_ADDR_ID_2
//	BMS_Can_Id = 2;
//	#endif 
     extern uint8_t  GetDetId(void);
    if(GetDetId() == 1)
    {
      BMS_Can_Id = 1;
    }
    if(GetDetId() == 2)
    {
      BMS_Can_Id = 2;
    }
	
	TxMsgPtr = &CanApp_TxMsg[1];
	
	if(CanApp_biTestMode == ON) //&& CanApp_Cnt[0] >= 5U)
	{
		TxMsgPtr = &CanApp_TxMsg[1];
		
		TxMsgPtr->StdId = 0x601U;				// 默认ID=1
//	#ifdef MY_ADDR_ID_2
//        TxMsgPtr->StdId = 0x602U;				// 默认ID=2
//	#endif   
     extern uint8_t  GetDetId(void);
    if(GetDetId() == 1)
    {
     TxMsgPtr->StdId = 0x601U;				// 默认ID=1
    }
    if(GetDetId() == 2)
    {
      TxMsgPtr->StdId = 0x602U;				// 默认ID=2
    }        

	//	if(parallel_logo&&BMS_Can_Id==2)
	//	TxMsgPtr->StdId = 0x602U;
		switch(CanApp_TestTxNum)
		{
			case 0U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = CELL_NUM;//电芯数量
				TxMsgPtr->Data[2] = PACK_NTC_NUM;//测温点数量
				TxMsgPtr->Data[3] = (uint8_t)(BOOT_VERSIOIN>>0);//BOOT_VERSIOIN
				TxMsgPtr->Data[4] = (uint8_t)(BOOT_VERSIOIN>>8);
				TxMsgPtr->Data[5] = (uint8_t)(BOOT_VERSIOIN>>16);
				TxMsgPtr->Data[6] = (uint8_t)(BOOT_VERSIOIN>>24);
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;
			case 1U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
            	u32Value = APP_VERSION;
//				if(QRData.QR_Code[8]>=0x30 && QRData.QR_Code[8]<=0x39 && QRData.QR_Code[7]>=0x30 && QRData.QR_Code[7]<=0x39)
//				   u32Value = u32Value+(QRData.QR_Code[7]-0x30)*100+(QRData.QR_Code[8]-0x30)*10;				
//				if(QRData.QR_Code[14]>=0x33&&QRData.QR_Code[14]<=0x39&&QRData.QR_Code[13]>=0x30&&QRData.QR_Code[13]<=0x39)
//				   u32Value = u32Value + (QRData.QR_Code[14]-0x33);//+(QRData.QR_Code[13]-0x30)*10;
				TxMsgPtr->Data[1] = (uint8_t)(u32Value>>0);//APP_VERSION
				TxMsgPtr->Data[2] = (uint8_t)(u32Value>>8);
				TxMsgPtr->Data[3] = (uint8_t)(u32Value>>16);
				TxMsgPtr->Data[4] = (uint8_t)(u32Value>>24);
				TxMsgPtr->Data[5] = 0U;
				TxMsgPtr->Data[6] = 0U;
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;
			case 2U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				u32Value = HARD_VERSION;
//				if(QRData.QR_Code[8]>=0x30 && QRData.QR_Code[8]<=0x39 && QRData.QR_Code[7]>=0x30 && QRData.QR_Code[7]<=0x39)
//				   u32Value = u32Value+(QRData.QR_Code[7]-0x30)*100+(QRData.QR_Code[8]-0x30)*10;				
//				if(QRData.QR_Code[14]>=0x33&&QRData.QR_Code[14]<=0x39&&QRData.QR_Code[13]>=0x30&&QRData.QR_Code[13]<=0x39)
//				   u32Value = u32Value + (QRData.QR_Code[14]-0x33);//+(QRData.QR_Code[13]-0x30)*10;
				TxMsgPtr->Data[1] = (uint8_t)(u32Value>>0);//HARD_VERSION
				TxMsgPtr->Data[2] = (uint8_t)(u32Value>>8);
				TxMsgPtr->Data[3] = (uint8_t)(u32Value>>16);
				TxMsgPtr->Data[4] = (uint8_t)(u32Value>>24);
				TxMsgPtr->Data[5] = 0;
				TxMsgPtr->Data[6] = 0;
				TxMsgPtr->Data[7] = 0;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;

			case 3U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(TotalRunTime>>0);//运行总时间
				TxMsgPtr->Data[2] = (uint8_t)(TotalRunTime>>8);//运行总时间
				TxMsgPtr->Data[3] = (uint8_t)(TotalRunTime>>16);//运行总时间
				TxMsgPtr->Data[4] = (uint8_t)(TotalRunTime>>24);//运行总时间
				TxMsgPtr->Data[5] = (uint8_t)(BmsData.BatteryVoltage>>0);//电池总压
				TxMsgPtr->Data[6] = (uint8_t)(BmsData.BatteryVoltage>>8);//电池总压
				TxMsgPtr->Data[7] = MCUBQERRTimer;
				break;


			case 4U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
//                            extern s32 BatOpaCurGet(void);
//            	TxMsgPtr->Data[1] = (uint8_t)(BatOpaCurGet()>>0);//电流
//				TxMsgPtr->Data[2] = (uint8_t)(BatOpaCurGet()>>8);//电流
//				TxMsgPtr->Data[3] = (uint8_t)(BatOpaCurGet()>>16);//电流
//				TxMsgPtr->Data[4] = (uint8_t)(BatOpaCurGet()>>24);//电流
				TxMsgPtr->Data[1] = (uint8_t)(BmsData.Current>>0);//电流
				TxMsgPtr->Data[2] = (uint8_t)(BmsData.Current>>8);//电流
				TxMsgPtr->Data[3] = (uint8_t)(BmsData.Current>>16);//电流
				TxMsgPtr->Data[4] = (uint8_t)(BmsData.Current>>24);//电流
				TxMsgPtr->Data[5] = 0U;
				TxMsgPtr->Data[6] = 0U;
				TxMsgPtr->Data[7] = 0U;
				break;
			
			case 5U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(INIT_CAP>>0);
				TxMsgPtr->Data[2] = (uint8_t)(INIT_CAP>>8);
				TxMsgPtr->Data[3] = (uint8_t)(INIT_CAP>>16);
				TxMsgPtr->Data[4] = (uint8_t)(INIT_CAP>>24);
				TxMsgPtr->Data[5] = 0U;
				TxMsgPtr->Data[6] = 0U;
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;
			
			case 6U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(SocDataStore.ActualCap>>0);
				TxMsgPtr->Data[2] = (uint8_t)(SocDataStore.ActualCap>>8);
				TxMsgPtr->Data[3] = (uint8_t)(SocDataStore.ActualCap>>16);
				TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.ActualCap>>24);
				TxMsgPtr->Data[5] = 0U;
				TxMsgPtr->Data[6] = 0U;
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;
			
			case 7U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;      //剩余容量 
				TxMsgPtr->Data[1] = (uint8_t)(SocDataStore.RemainCap>>0);
				TxMsgPtr->Data[2] = (uint8_t)(SocDataStore.RemainCap>>8);
				TxMsgPtr->Data[3] = (uint8_t)(SocDataStore.RemainCap>>16);
				TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.RemainCap>>24);
            
                i16V = BmsData.MosNtcK[1]; //
				i16V -= 2731;
				i16V /= 10;				
				TxMsgPtr->Data[5] = (uint8_t)(i16V>>0);
				TxMsgPtr->Data[6] = (uint8_t)(i16V>>8);
				TxMsgPtr->Data[7] = 0;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;
			
			case 8U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(SocAhCnt.SocDis>>0);
				TxMsgPtr->Data[2] = (uint8_t)(SocAhCnt.Soh>>0);//Soh
				TxMsgPtr->Data[3] = (uint8_t)(SocDataStore.BattCycleCnt>>0);
				TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.BattCycleCnt>>8);
				TxMsgPtr->Data[5] = (uint8_t)(BatStatus.Bit.AfeFail);
				TxMsgPtr->Data[6] = (uint8_t)(BmsData.PackVoltage>>0);
				TxMsgPtr->Data[7] = (uint8_t)(BmsData.PackVoltage>>8);
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;
			
			case 9U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(UartBmsProtectStatus.Flag>>0);
				TxMsgPtr->Data[2] = (uint8_t)(UartBmsProtectStatus.Flag>>8);
				TxMsgPtr->Data[3] = (uint8_t)(UartBmsAlarmStatus.Flag>>0);
				TxMsgPtr->Data[4] = (uint8_t)(UartBmsAlarmStatus.Flag>>8);
				TxMsgPtr->Data[5] = (uint8_t)(UartBmsStatus.Flag>>0);
				TxMsgPtr->Data[6] = (uint8_t)(UartBmsStatus.Flag>>8);
				tempValue = 0;
				if(BatStatus.Bit.HostChg == 1)
				{
					tempValue += 1;
				}
				TxMsgPtr->Data[7] = tempValue;
				break;
			
			case 10U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(UartBalanceStatus.Flag>>0); 
				TxMsgPtr->Data[2] = (uint8_t)(UartBalanceStatus.Flag>>8); 				 
				i16V = BmsData.PackNtcK[0];
				i16V -= 2731;
				i16V /= 10;
				TxMsgPtr->Data[3] = (uint8_t)(i16V>>0);
				TxMsgPtr->Data[4] = (uint8_t)(i16V>>8);
                extern s32 BatOpaCurGet(void);
				i16V = BmsData.PackNtcK[1];
				i16V -= 2731;
				i16V /= 10;				
				TxMsgPtr->Data[5] = (uint8_t)(i16V>>0);
				TxMsgPtr->Data[6] = (uint8_t)(i16V>>8);
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;

			case 11U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				i16V = BmsData.PackNtcK[2];
				i16V -= 2731;
				i16V /= 10;				
				TxMsgPtr->Data[1] = (uint8_t)(i16V>>0); 
				TxMsgPtr->Data[2] = (uint8_t)(i16V>>8); 
				i16V = BmsData.PackNtcK[3]; //
				i16V -= 2731;
				i16V /= 10;				
				TxMsgPtr->Data[3] = (uint8_t)(i16V>>0);
				TxMsgPtr->Data[4] = (uint8_t)(i16V>>8);
				extern s32 BatOpaCurGet(void);
				TxMsgPtr->Data[5] = (uint8_t)(BatOpaCurGet()>>0);
				TxMsgPtr->Data[6] = (uint8_t)(BatOpaCurGet()>>8);
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;

			case 12U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(BmsData.CellVoltage[0]>>0); 
				TxMsgPtr->Data[2] = (uint8_t)(BmsData.CellVoltage[0]>>8); 
				TxMsgPtr->Data[3] = (uint8_t)(BmsData.CellVoltage[1]>>0);
				TxMsgPtr->Data[4] = (uint8_t)(BmsData.CellVoltage[1]>>8);
				TxMsgPtr->Data[5] = (uint8_t)(BmsData.CellVoltage[2]>>0);
				TxMsgPtr->Data[6] = (uint8_t)(BmsData.CellVoltage[2]>>8);
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;

			case 13U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(BmsData.CellVoltage[3]>>0); 
				TxMsgPtr->Data[2] = (uint8_t)(BmsData.CellVoltage[3]>>8); 
				TxMsgPtr->Data[3] = (uint8_t)(BmsData.CellVoltage[4]>>0);
				TxMsgPtr->Data[4] = (uint8_t)(BmsData.CellVoltage[4]>>8);
				TxMsgPtr->Data[5] = (uint8_t)(BmsData.CellVoltage[5]>>0);
				TxMsgPtr->Data[6] = (uint8_t)(BmsData.CellVoltage[5]>>8);
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;

			case 14U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(BmsData.CellVoltage[6]>>0); 
				TxMsgPtr->Data[2] = (uint8_t)(BmsData.CellVoltage[6]>>8); 
				TxMsgPtr->Data[3] = (uint8_t)(BmsData.CellVoltage[7]>>0);
				TxMsgPtr->Data[4] = (uint8_t)(BmsData.CellVoltage[7]>>8);
				TxMsgPtr->Data[5] = (uint8_t)(StoreData.RestartCnt>>0);
				TxMsgPtr->Data[6] = (uint8_t)(StoreData.RestartCnt>>8);
				/*if(BmsData.Current > 0)
				{
					 TxMsgPtr->Data[7] = (uint16_t)60*(SocDataStore.ActualCap-SocDataStore.RemainCap)/BmsData.ChargeCurrent;//剩余充电时间
				}
				else
				{
				 	TxMsgPtr->Data[7] = 0xffU;
				}*/
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;


			case 15U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				if(BmsData.Current > 30)
				{
					 TxMsgPtr->Data[1] = (uint16_t)60*(SocDataStore.ActualCap-SocDataStore.RemainCap)/BmsData.ChargeCurrent;//剩余充电时间
				}
				else
				{
				 	TxMsgPtr->Data[1] = 0xffU;
				}

				if(BmsData.Current < -30)
				{
					TxMsgPtr->Data[2] = (uint16_t)60*SocDataStore.RemainCap/BmsData.DisChargeCurrent;//剩余放电时间
				}
				else
				{
					TxMsgPtr->Data[2] = 0xffU;
				}

				if(BmsData.Current < 0)//瞬时放电功率
				{
		            u16Value = (uint16_t)((uint32_t)BmsData.DisChargeCurrent*BmsData.BatteryVoltage/1000000);
				}
				else
				{
					u16Value = 0U;
				}
				TxMsgPtr->Data[3] = (uint8_t)(u16Value>>0); 
				TxMsgPtr->Data[4] = (uint8_t)(u16Value>>8);
				
				TxMsgPtr->Data[5] = StudyFlag;//容量学习状态
				TxMsgPtr->Data[6] = 0U;
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;


			case 16U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;//最后一次学习的实际容量
				TxMsgPtr->Data[1] = (uint8_t)(SocDataStore.ActualCap>>0);
				TxMsgPtr->Data[2] = (uint8_t)(SocDataStore.ActualCap>>8);
				TxMsgPtr->Data[3] = (uint8_t)(SocDataStore.ActualCap>>16);
				TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.ActualCap>>24);
				TxMsgPtr->Data[5] = (uint8_t)(SocDataStore.CapStudyCnt);//成功触发学习的次数
	            if(!BatStatus.Bit.Cmos)
				{
				   TxMsgPtr->Data[6] = 1U;
	            }
				else{
	               TxMsgPtr->Data[6] = 0U;
				}
				TxMsgPtr->Data[7] = 0U;
				//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
				//queue_push_back(AppTxQueue, &TxMsgPtr);
				//CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				break;
			case 17U:
//                UmultiCondition  MultiFlag;
				TxMsgPtr->Data[0] = CanApp_TestTxNum;//最大充电电流和放电电流
				TxMsgPtr->Data[1] = (uint8_t)( CaChg_MaxChgI_is>>0);  
				TxMsgPtr->Data[2] = (uint8_t)( CaChg_MaxChgI_is>>8);
				TxMsgPtr->Data[3] = (uint8_t)( CaChg_MaxDsgI_is>>0);
				TxMsgPtr->Data[4] = (uint8_t)( CaChg_MaxDsgI_is>>8);
				TxMsgPtr->Data[5] = (uint8_t)(multiCondition.condition>>0);
				TxMsgPtr->Data[6] = (uint8_t)(multiCondition.condition>>8);
				TxMsgPtr->Data[7] = (uint8_t)(multiCondition.condition>>16);
				break;
			case 18U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;//
                ParaData.max_charge_vol = BmsData.LmtChgVolt; 
				TxMsgPtr->Data[1] = (uint8_t)(ParaData.max_charge_vol>>0);
				TxMsgPtr->Data[2] = (uint8_t)(ParaData.max_charge_vol>>8);
				TxMsgPtr->Data[3] = (uint8_t)(ParaData.UartParaStatus.Flag>>0);
				TxMsgPtr->Data[4] = (uint8_t)(ParaData.UartParaStatus.Flag>>8);
				TxMsgPtr->Data[5] = (uint8_t)(BmsData.CellVoltage[BmsData.CellVoltageMinIndex]>>0); 
				TxMsgPtr->Data[6] = (uint8_t)(BmsData.CellVoltage[BmsData.CellVoltageMinIndex]>>8); 
				TxMsgPtr->Data[7] = 0U;
				break;
            case 19U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = (uint8_t)(LjhTest1>>0); // 8-9-10
				TxMsgPtr->Data[2] = (uint8_t)(0U>>8); 
				TxMsgPtr->Data[3] = (uint8_t)(LjhTest2>>0);
				TxMsgPtr->Data[4] = (uint8_t)(0U>>8);
				TxMsgPtr->Data[5] = (uint8_t)(LjhTest3>>0);
				TxMsgPtr->Data[6] = (uint8_t)(0U>>8);
				TxMsgPtr->Data[7] = LjhTest5;
				break;
              case 20U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
				TxMsgPtr->Data[1] = LjhTest4;//(uint8_t)(BmsData.CellVoltage[11]>>0); 
				TxMsgPtr->Data[2] = 0U;//(uint8_t)(BmsData.CellVoltage[11]>>8); 
				TxMsgPtr->Data[3] = 0U;//(uint8_t)(BmsData.CellVoltage[12]>>0);
				TxMsgPtr->Data[4] = 0U;//(uint8_t)(BmsData.CellVoltage[12]>>8);
				TxMsgPtr->Data[5] = 0U;//(uint8_t)(BmsData.CellVoltage[13]>>0);
				TxMsgPtr->Data[6] = 0U;//(uint8_t)(BmsData.CellVoltage[13]>>8);
				TxMsgPtr->Data[7] = 0U;
				break;
             case 21U:
				TxMsgPtr->Data[0] = CanApp_TestTxNum;
			    TxMsgPtr->Data[1] = (uint8_t)(0U>>0); 
				TxMsgPtr->Data[2] = (uint8_t)(0U>>8); 
				TxMsgPtr->Data[3] = (uint8_t)(0U>>0);
				TxMsgPtr->Data[4] = (uint8_t)(0U>>8);
				TxMsgPtr->Data[5] = (uint8_t)(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex]>>0); 
				TxMsgPtr->Data[6] = (uint8_t)(BmsData.CellVoltage[BmsData.CellVoltageMaxIndex]>>8); 
				TxMsgPtr->Data[7] = APP_USER_VERSION;    // 20节；
				break;
			default:break;
		}
        CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
		CanApp_TestTxNum++;
		//CanApp_TestTxNum%=19;//17u;
		if(CanApp_TestTxNum>=22)
		{
		   CanApp_biTestMode = OFF;
		   CanApp_TestTxNum = 0;
		}
	}
	else
	{
	    if((combined_batteries[BMS_Can_Id-1].pack_con_Sta & 0x10) == 0x00)//不关CAN通讯
	    {
			LifeTime++;
			if(LifeTime>=10)
			{
				LifeTime -=10;
				TxMsgPtr = &CanApp_TxMsg[2];
				TxMsgPtr->StdId = 0x184U;
//			#ifdef MY_ADDR_ID_2
//				TxMsgPtr->StdId = 0x189U;	
//			#endif	
                extern uint8_t  GetDetId(void);
                if(GetDetId() == 1)
                {
                  TxMsgPtr->StdId = 0x184U;
                }
                if(GetDetId() == 2)
                {
                  TxMsgPtr->StdId = 0x189U;	
                }
				TxMsgPtr->Data[0] = 0x2B;
				TxMsgPtr->Data[1] = LifeCnt;
				TxMsgPtr->Data[2] = 0U;
				TxMsgPtr->Data[3] = 0U;
				TxMsgPtr->Data[4] = 0U;	
				TxMsgPtr->Data[5] = 0U;
				TxMsgPtr->Data[6] = 0U;
				TxMsgPtr->Data[7] = 0U;			
				CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
				LifeCnt++;
				if(LifeCnt==0)
					LifeCnt=1;
	//			para_handle();
			}
	    }
	}
}


#if 0
static void CanApp_ReadLogInfo(void)
{
	volatile CanTxMessage *TxMsgPtr;
	vuint8 temp_log_count; 
	vuint8 time;
	
	TxMsgPtr = &CanApp_TxMsg[1];

	temp_log_count = DFErr_LogCnt;
	
	while(temp_log_count > 0U)
	{
		DFERR_UPDATE_LOG(temp_log_count-1);
		WDTE = 0xac;
		time = 0U;
		while(time < 30U)
		{
			if(Time10msMark)
			{
				Time10msMark = 0;
				time++;
				NOP();
			}
		}
		
		TxMsgPtr->Data[0] = 0U;
		TxMsgPtr->Data[1] = (uint8_t)(DFErr_Log_Ram.soc);
		TxMsgPtr->Data[2] = (uint8_t)(DFErr_Log_Ram.soc>>8);
		TxMsgPtr->Data[3] = DFErr_Log_Ram.sysmode;
		TxMsgPtr->Data[4] = DFErr_Log_Ram.ShutDownMode;
		TxMsgPtr->Data[5] = DFErr_Log_Ram.cellv[0]>>0;
		TxMsgPtr->Data[6] = DFErr_Log_Ram.cellv[0]>>8;
		TxMsgPtr->Data[7] = 0U;
		CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
		while(Time10msMark == 0U);
		Time10msMark = 0U;

		TxMsgPtr->Data[0] = 1U;
		TxMsgPtr->Data[1] = (uint8_t)(DFErr_Log_Ram.cellv[1]>>0);
		TxMsgPtr->Data[2] = (uint8_t)(DFErr_Log_Ram.cellv[1]>>8);
		TxMsgPtr->Data[3] = (uint8_t)(DFErr_Log_Ram.cellv[2]>>0);
		TxMsgPtr->Data[4] = (uint8_t)(DFErr_Log_Ram.cellv[2]>>8);
		TxMsgPtr->Data[5] = (uint8_t)(DFErr_Log_Ram.cellv[3]>>0);
		TxMsgPtr->Data[6] = (uint8_t)(DFErr_Log_Ram.cellv[3]>>8);
		TxMsgPtr->Data[7] = 0U;
		CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
		while(Time10msMark == 0U);
		Time10msMark = 0U;
		WDTE = 0xac;

		TxMsgPtr->Data[0] = 2U;
		TxMsgPtr->Data[1] = (uint8_t)(DFErr_Log_Ram.cellv[4]>>0);
		TxMsgPtr->Data[2] = (uint8_t)(DFErr_Log_Ram.cellv[4]>>8);
		TxMsgPtr->Data[3] = (uint8_t)(DFErr_Log_Ram.cellv[5]>>0);
		TxMsgPtr->Data[4] = (uint8_t)(DFErr_Log_Ram.cellv[5]>>8);
		TxMsgPtr->Data[5] = (uint8_t)(DFErr_Log_Ram.cellv[6]>>0);
		TxMsgPtr->Data[6] = (uint8_t)(DFErr_Log_Ram.cellv[6]>>8);
		TxMsgPtr->Data[7] = 0U;
		CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
		while(Time10msMark == 0U);
		Time10msMark = 0U;

		TxMsgPtr->Data[0] = 3U;
		TxMsgPtr->Data[1] = (uint8_t)(DFErr_Log_Ram.cellv[7]>>0);
		TxMsgPtr->Data[2] = (uint8_t)(DFErr_Log_Ram.cellv[7]>>8);
		TxMsgPtr->Data[3] = (uint8_t)(DFErr_Log_Ram.current>>0);
		TxMsgPtr->Data[4] = (uint8_t)(DFErr_Log_Ram.current>>8);
		TxMsgPtr->Data[5] = (uint8_t)(DFErr_Log_Ram.current>>16);
		TxMsgPtr->Data[6] = (uint8_t)(DFErr_Log_Ram.current>>24);
		TxMsgPtr->Data[7] = DFErr_Log_Ram.temp[0];
		CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
		while(Time10msMark == 0U);
		Time10msMark = 0U;

		TxMsgPtr->Data[0] = 4U;
		TxMsgPtr->Data[1] = DFErr_Log_Ram.temp[1];
		TxMsgPtr->Data[2] = DFErr_Log_Ram.temp[2];
		TxMsgPtr->Data[3] = DFErr_Log_Ram.temp[3];
		TxMsgPtr->Data[4] = DFErr_Log_Ram.temp[4];
		TxMsgPtr->Data[5] = DFErr_Log_Ram.temp[5];
		TxMsgPtr->Data[6] = 0U;
		TxMsgPtr->Data[7] = 0U;
		CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
		while(Time10msMark == 0U);
		Time10msMark = 0U;
				
		WDTE = 0xac;
		temp_log_count--;
	}
}


static void CanApp_GetRequest(CanTxMessage * RxMsgPtr)
{
	volatile CanTxMessage rx_msg; 
	
	if(CanIf_GetRxMsg(RxMsgPtr) == 0U)
	{
		CanApp_biRxMsg = ON;
	}

}
#endif

/************************ 历史故障 ******************************************************/
/* 1. 准备一个 64 字节的协议缓存区 */
static uint8_t LogCache[16 * 4];
/* 2. 打包宏：方便将数据按协议要求的 4 字节填充 */
#define PACK_U8(idx, off, val)      LogCache[(idx)*4 + (off)] = (uint8_t)(val)
static void PrepareLogCache(void)
{
    // 0x00: 历史故障码(2B) + 年 + 月
    PACK_U8(0x00, 0, (uint8_t)(EflashInfo.DataLog_Cause & 0xFF));
    PACK_U8(0x00, 1, EflashInfo.rtcTime.year);
    PACK_U8(0x00, 2, EflashInfo.rtcTime.month);

    // 0x01: 日 + 时 + 分 
    PACK_U8(0x01, 0, EflashInfo.rtcTime.day);
    PACK_U8(0x01, 1, EflashInfo.rtcTime.hour);
    PACK_U8(0x01, 2, EflashInfo.rtcTime.minute);

    // 0x02: 秒 + BMS状态1 + BMS状态2
    PACK_U8(0x02, 0, EflashInfo.rtcTime.second);
    PACK_U8(0x02, 1, (EflashInfo.batStatus.Byte.B0Chg >> 0) & 0xFF);
    PACK_U8(0x02, 2, (EflashInfo.batStatus.Byte.B1Dis >> 8) & 0xFF);

    // 0x03: BMS状态3, 4, 5
    PACK_U8(0x03, 0, (EflashInfo.batStatus.Byte.B2SysErr >> 8) & 0xFF);
    PACK_U8(0x03, 1, (EflashInfo.batStatus.Byte.B3MosSta >> 16) & 0xFF);
    PACK_U8(0x03, 2, (EflashInfo.batStatus.Byte.B4Ext2 >> 24) & 0xFF);

    // 0x04: 单体电压1 和 2
    PACK_U8(0x04, 0, (uint8_t)(EflashInfo.Vol[0] & 0xFF));
    PACK_U8(0x04, 1, (uint8_t)(EflashInfo.Vol[0] >> 8));
    PACK_U8(0x04, 2, (uint8_t)(EflashInfo.Vol[1] & 0xFF));

    // 0x05: 单体电压2 和 3
    PACK_U8(0x05, 0, (uint8_t)(EflashInfo.Vol[1] >> 8));
    PACK_U8(0x05, 1, (uint8_t)(EflashInfo.Vol[2] & 0xFF));
    PACK_U8(0x05, 2, (uint8_t)(EflashInfo.Vol[2] >> 8));

    // 0x06: 单体电压4 和 5
    PACK_U8(0x06, 0, (uint8_t)(EflashInfo.Vol[3] & 0xFF));
    PACK_U8(0x06, 1, (uint8_t)(EflashInfo.Vol[3] >> 8));
    PACK_U8(0x06, 2, (uint8_t)(EflashInfo.Vol[4] & 0xFF));

    // 0x07: 单体电压5 和 6
    PACK_U8(0x07, 0, (uint8_t)(EflashInfo.Vol[4] >> 8));
    PACK_U8(0x07, 1, (uint8_t)(EflashInfo.Vol[5] & 0xFF));
    PACK_U8(0x07, 2, (uint8_t)(EflashInfo.Vol[5] >> 8));

    // 0x08: 单体电压7 和 8
    PACK_U8(0x08, 0, (uint8_t)(EflashInfo.Vol[6] & 0xFF));
    PACK_U8(0x08, 1, (uint8_t)(EflashInfo.Vol[6] >> 8));
    PACK_U8(0x08, 2, (uint8_t)(EflashInfo.Vol[7] & 0xFF));

    // 0x09: 电压8 + 温度1 + 温度2 
    PACK_U8(0x09, 0, (uint8_t)(EflashInfo.Vol[7] >> 8));
    PACK_U8(0x09, 1, (EflashInfo.CellNtcK[0]-2731)/10 + 24); // 大了24摄氏度，上位机需要减掉；
    PACK_U8(0x09, 2, (EflashInfo.CellNtcK[1]-2731)/10 + 24);

    // 0x0A: 温度3 + 温度4 + 总电压低2字节
    PACK_U8(0x0A, 0, (EflashInfo.MosNtcK[0]-2731)/10 + 24); // // 大了24摄氏度，上位机需要减掉；
    PACK_U8(0x0A, 1, (EflashInfo.MosNtcK[1]-2731)/10 + 24); 
    PACK_U8(0x0A, 2, (uint8_t)(EflashInfo.VolTotal & 0xFF));

    // 0x0B: 总电压高(2B) + 放电电流 
    PACK_U8(0x0B, 0, (uint8_t)(EflashInfo.VolTotal >> 8));
    PACK_U8(0x0B, 1, (uint8_t)((EflashInfo.DisCurAvg/10) & 0xFF));
    PACK_U8(0x0B, 2, (uint8_t)((EflashInfo.DisCurAvg/10) >> 8));

    // 0x0C: 充电电流(2B)10mA + SOC(2B)
    PACK_U8(0x0C, 0, (uint8_t)((EflashInfo.ChgCurAvg/10) & 0xFF));
    PACK_U8(0x0C, 1, (uint8_t)((EflashInfo.ChgCurAvg/10) >> 8));
    PACK_U8(0x0C, 2, (uint8_t)(EflashInfo.SOCS & 0xFF));

    // 0x0D: SOH(2B) + 循环次数(2B)
    PACK_U8(0x0D, 0, (uint8_t)(EflashInfo.SOH & 0xFF));
    PACK_U8(0x0D, 1, (uint8_t)(EflashInfo.BatCycle & 0xFF));
    PACK_U8(0x0D, 2, (uint8_t)(EflashInfo.BatCycle >> 8));

    // 0x0E: 剩余容量(2B) + 运行模式
    PACK_U8(0x0E, 0, (uint8_t)(EflashInfo.BatRemainCap & 0xFF));
    PACK_U8(0x0E, 1, (uint8_t)(EflashInfo.BatRemainCap >> 8));
    PACK_U8(0x0E, 2, (uint8_t)(EflashInfo.BmsMode & 0xFF));
}
void CanApp_UserProtocal(CanRxMessage * RxMsgPtr)
{
	uint8_t i,canapp_id;
	int16_t i16Value[7],i16V;
	uint16_t u16Value;
	uint32_t u32Value;
	uint8_t logNum = 0; 
	static uint8_t logCurentFrameNum = 0; 
//    static bool IsRevHistoryFlag = false;
	CanTxMessage *TxMsgPtr = &CanApp_TxMsg[0];
    extern int16_t CaChg_MaxChgI_is; // 最大允许充电电流；
    extern int16_t CaChg_MaxDsgI_is; // 最大允许放电电流；
	
  if (RxMsgPtr == NULL && TxMsgPtr == NULL) 
  {	
	  return;
	}
	
	canapp_id = CANAPP_NODE_ID;				// 4U
//#ifdef MY_ADDR_ID_2
//	canapp_id = CANAPP_NODE_PRAR_ID;		// 9U	
//#endif
    extern uint8_t  GetDetId(void);
    if(GetDetId() == 1)
    {
      canapp_id = CANAPP_NODE_ID;				// 4U
    }
    if(GetDetId() == 2)
    {
      canapp_id = CANAPP_NODE_PRAR_ID;				// 9U	
    }
    
	//1.CANopen protocal
	if( (RxMsgPtr->StdId == (CANAPP_FUNC_REQ|canapp_id)) &&  (CanApp_biSdoRxSuccess==OFF) )
	{
		//CanApp_SdoCmdSpec = RxMsgPtr->Data[0];
		CanApp_SdoIndex = ((uint16_t)RxMsgPtr->Data[2]<<8U)|RxMsgPtr->Data[1];
		CanApp_SdoSubIndex = RxMsgPtr->Data[3];
		CanApp_biSdoRxSuccess = OFF;
		CanApp_ReqMsgNum = 0U;
//        if((CanApp_SdoIndex ==  CANAPP_INDEX_HISTORY)&&(CanApp_SdoSubIndex == 0xFF))
//        {
//           IsRevHistoryFlag = false;
//        }
//        else
//        {
            CanApp_CurMsgNum = 0U;
//        }
        mcu_can_rx_eor_cnt = 0;

		for(i = 0U; i < (sizeof(CAN_DATA)/sizeof(CAN_DATA[0])); i++)
		{
			if((CAN_DATA[i].Index == CanApp_SdoIndex) &&
			   (CAN_DATA[i].SubIndex == CanApp_SdoSubIndex))
			{
				CanApp_Id = i;
				CanApp_biSdoRxSuccess = ON;//接收命令成功
				TxMsgPtr->Data[4] = 0x00U;
				TxMsgPtr->Data[5] = 0x00U;
				TxMsgPtr->Data[6] = 0x00U;
				TxMsgPtr->Data[7] = 0x00U;
				
			}
		}
		if(CanApp_SdoIndex == CANAPP_INDEX_SHUTDON)
		{
		    BmsSetShutdown(true);
			parashutdown = 1;
		}
		else if(CanApp_SdoIndex == CANAPP_INDEX_SET_DAY)
		{
			_RTC_TIME_T setTime;
			u16Value = ((uint16_t)RxMsgPtr->Data[5]<<8)+RxMsgPtr->Data[4];
			if(u16Value>=2000)
				u16Value -= 2000;
			setTime.year  = u16Value;
            setTime.month  = RxMsgPtr->Data[6];
			setTime.day = RxMsgPtr->Data[7];
			setTime.second  = SystemRtcTime.second;
            setTime.minute  = SystemRtcTime.minute;
			setTime.hour = SystemRtcTime.hour;		
			if(RtcCheckDateTime(&setTime) == false)
			{
				SystemRtcTime.day = setTime.day;
				SystemRtcTime.month = setTime.month;
				SystemRtcTime.year = setTime.year;
			}		
		}
		else if(CanApp_SdoIndex == CANAPP_INDEX_SET_TIME)
		{
			_RTC_TIME_T setTime;
			setTime.hour  = RxMsgPtr->Data[4];
            setTime.minute  = RxMsgPtr->Data[5];
			setTime.second = RxMsgPtr->Data[6];
			setTime.day	= SystemRtcTime.day;
			setTime.month =	SystemRtcTime.month;
			setTime.year =	SystemRtcTime.year;
			if(RtcCheckDateTime(&setTime) == false)
			{
				SystemRtcTime.second = setTime.second;
				SystemRtcTime.minute = setTime.minute;
				SystemRtcTime.hour = setTime.hour;
			}		
		}
 #if (INSERT_ENABLE == 1)       
        else if(CanApp_SdoIndex == CANAPP_INDEX_INSERT)
		{
			if(RxMsgPtr->Data[3] == 0x01)
			{
				AcCanAPP_insertMode = 1;
			}	
            else
            {
                AcCanAPP_insertMode = 0;
            }      
		}
         else if(CanApp_SdoIndex == CANAPP_INDEX_INSERT_MY_VTI01)
		{
			 Insert_Vpack = (uint16_t)(RxMsgPtr->Data[3]>>0); 
             Insert_Vpack |= (uint16_t)(RxMsgPtr->Data[4]<<8); 
             Insert_I = (uint16_t)(RxMsgPtr->Data[5]>>0); 
             Insert_I |= (uint16_t)(RxMsgPtr->Data[6]<<8); 
            MyBmsDataInset.iR = (uint8_t)(RxMsgPtr->Data[7]>>0);  // 用不着  
            AcCanAPP_insertMode += 0x02;
		}
         else if(CanApp_SdoIndex == CANAPP_INDEX_INSERT_MY_VTI02)
		{
			  MyBmsDataInset.MTBmsStatus.byte[0] = (uint8_t)(RxMsgPtr->Data[3]>>0); 
             MyBmsDataInset.MTBmsStatus.byte[1] = (uint8_t)(RxMsgPtr->Data[4]>>0); 
             MyBmsDataInset.MTBmsStatus.byte[2] = (uint8_t)(RxMsgPtr->Data[5]>>0); 
             AcCanAPP_insertMode += 0x04;
		}
         else if(CanApp_SdoIndex == CANAPP_INDEX_INSERT_OTHER_VTI01)
		{
			 MtBmsDataInsert[0].packVol = (uint16_t)(RxMsgPtr->Data[3]>>0); 
             MtBmsDataInsert[0].packVol |= (uint16_t)(RxMsgPtr->Data[4]<<8); 
             MtBmsDataInsert[0].cur = (uint16_t)(RxMsgPtr->Data[5]>>0); 
             MtBmsDataInsert[0].cur |= (uint16_t)(RxMsgPtr->Data[6]<<8); 
             MtBmsDataInsert[0].iR = (uint8_t)(RxMsgPtr->Data[7]>>0); 
            AcCanAPP_insertMode += 0x10;
		}
         else if(CanApp_SdoIndex == CANAPP_INDEX_INSERT_OTHER_VTI02)
		{
			 MtBmsDataInsert[0].MTBmsStatus.byte[0] = (uint8_t)(RxMsgPtr->Data[3]>>0); 
             MtBmsDataInsert[0].MTBmsStatus.byte[1] = (uint8_t)(RxMsgPtr->Data[4]>>0); 
             MtBmsDataInsert[0].MTBmsStatus.byte[2] = (uint8_t)(RxMsgPtr->Data[5]>>0); 
            AcCanAPP_insertMode += 0x20;
		}
		else if(CanApp_SdoIndex == CANAPP_INDEX_INSERT_MY_VTI03)
		{
			 if(RxMsgPtr->Data[3]==1)
                 {
                    BatStatus.Bit.HostChg = 0;
                 }
                 else
                 {
                    BatStatus.Bit.HostChg = 1;
                 }

            //  MtBmsDataInsert[0].MTBmsStatus.byte[1] = (uint8_t)(RxMsgPtr->Data[4]>>0); 
            //  MtBmsDataInsert[0].MTBmsStatus.byte[2] = (uint8_t)(RxMsgPtr->Data[5]>>0); 
            // AcCanAPP_insertMode += 0x20;
		}
 #endif       
		/*else if(CanApp_SdoIndex == CANAPP_INDEX_MCURESET)
		{
		    // 读取存储boot页的信息
			//DataFlashSystemRead();
		    SocDataTimingSave();
			
		    DataFlashSystemWrite();
			DataFlashStoreWrite();
		    
			Delay1ms(20);

			HwMcuReset();       // 软件复位
			// Trap the CPU
			while(1);		   
		}*/
		
	}
    
	//1. CANopen Protocal
	if((CanApp_biSdoRxSuccess == ON) || (CanApp_CurMsgNum <CanApp_ReqMsgNum))
	{
		switch(CanApp_SdoIndex)
		{
			case CANAPP_INDEX_BAT_NUM: //电芯数量
				 TxMsgPtr->Data[4] = CELL_NUM;
				 break;
 
			case CANAPP_INDEX_TEMP_NUM: //测温点数量
				 TxMsgPtr->Data[4] = PACK_NTC_NUM;
				 break;
			
			case CANAPP_INDEX_BOOT_VERSION: //BOOT软件版本号
				 TxMsgPtr->Data[4] = (uint8_t)(BOOT_VERSIOIN>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(BOOT_VERSIOIN>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(BOOT_VERSIOIN>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(BOOT_VERSIOIN>>24);				 
				 break;
			
			case CANAPP_INDEX_APP_VERSION: //应用软件版本号
                u32Value = APP_VERSION;
//				if(QRData.QR_Code[8]>=0x30 && QRData.QR_Code[8]<=0x39 && QRData.QR_Code[7]>=0x30 && QRData.QR_Code[7]<=0x39)
//				   u32Value = u32Value+(QRData.QR_Code[7]-0x30)*100+(QRData.QR_Code[8]-0x30)*10;				
//				if(QRData.QR_Code[14]>=0x33&&QRData.QR_Code[14]<=0x39&&QRData.QR_Code[13]>=0x30&&QRData.QR_Code[13]<=0x39)
//				   u32Value = u32Value + (QRData.QR_Code[14]-0x33);//+(QRData.QR_Code[13]-0x30)*10;		
				 TxMsgPtr->Data[4] = (uint8_t)(u32Value>>0);//APP_VERSION;
				 TxMsgPtr->Data[5] = (uint8_t)(u32Value>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(u32Value>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(u32Value>>24);					 
				 break;
			
			case CANAPP_INDEX_HARD_VERSION: //硬件版本号
				u32Value = HARD_VERSION;
//				if(QRData.QR_Code[8]>=0x30 && QRData.QR_Code[8]<=0x39 && QRData.QR_Code[7]>=0x30 && QRData.QR_Code[7]<=0x39)
//				   u32Value = u32Value+(QRData.QR_Code[7]-0x30)*100+(QRData.QR_Code[8]-0x30)*10;				
//				if(QRData.QR_Code[14]>=0x33&&QRData.QR_Code[14]<=0x39&&QRData.QR_Code[13]>=0x30&&QRData.QR_Code[13]<=0x39)
//				   u32Value = u32Value + (QRData.QR_Code[14]-0x33);//+(QRData.QR_Code[13]-0x30)*10;			
				 TxMsgPtr->Data[4] = (uint8_t)(u32Value>>0);//APP_VERSION;
				 TxMsgPtr->Data[5] = (uint8_t)(u32Value>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(u32Value>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(u32Value>>24);					 
				 break;

			case CANAPP_INDEX_RUN_TIME:
				 TxMsgPtr->Data[4] = (uint8_t)(TotalRunTime>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(TotalRunTime>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(TotalRunTime>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(TotalRunTime>>24);
				 break;
				 
			case CANAPP_INDEX_VBAT://电池总压
				 TxMsgPtr->Data[4] = (uint8_t)(BmsData.BatteryVoltage>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(BmsData.BatteryVoltage>>8);				 
				 break;
				 
			case CANAPP_INDEX_CURRENT://电流
				 TxMsgPtr->Data[4] = (uint8_t)(BmsData.Current>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(BmsData.Current>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(BmsData.Current>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(BmsData.Current>>24);
				 break;

			case CANAPP_INDEX_FULL_DIS://额定容量
				 TxMsgPtr->Data[4] = (uint8_t)(INIT_CAP>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(INIT_CAP>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(INIT_CAP>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(INIT_CAP>>24);
				 break;

			case CANAPP_INDEX_FCC://满充容量
				 TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.ActualCap>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(SocDataStore.ActualCap>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(SocDataStore.ActualCap>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(SocDataStore.ActualCap>>24);
				 break;

			case CANAPP_INDEX_RC://剩余容量 
				 TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.RemainCap>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(SocDataStore.RemainCap>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(SocDataStore.RemainCap>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(SocDataStore.RemainCap>>24);
				 break;


			case CANAPP_INDEX_RSOC://SOC
				 TxMsgPtr->Data[4] = (uint8_t)(SocAhCnt.SocDis>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(SocAhCnt.SocDis>>8);
				 break;
				 
			case CANAPP_INDEX_SOH://SOH
				 TxMsgPtr->Data[4] = (uint8_t)(SocAhCnt.Soh>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(SocAhCnt.Soh>>8);
				 break;
				 
			case CANAPP_INDEX_CYCLE://循环周期
				 TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.BattCycleCnt>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(SocDataStore.BattCycleCnt>>8);
				 break;
				 
			case CANAPP_INDEX_PROTECT_STATUS:
				 TxMsgPtr->Data[4] = (uint8_t)(UartBmsProtectStatus.Flag>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(UartBmsProtectStatus.Flag>>8);
				 break;
				 
			case CANAPP_INDEX_ALARM_STATUS:
				 TxMsgPtr->Data[4] = (uint8_t)(UartBmsAlarmStatus.Flag>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(UartBmsAlarmStatus.Flag>>8);
				 break;
				 
			case CANAPP_INDEX_BMS_STATUS://BMS状态
			     if(CanApp_SdoSubIndex==0)
			     {
				 TxMsgPtr->Data[4] = (uint8_t)(UartBmsStatus.Flag>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(UartBmsStatus.Flag>>8);
			     }
				 else 
				 {
					 TxMsgPtr->Data[4] = (uint8_t)(BatStatus.Bit.AfeFail);
					 TxMsgPtr->Data[5] = (uint8_t)(MCUBQERRTimer>>0);				    
				 }
				 break;
			case CANAPP_INDEX_BALANCE_STATUS:
				 TxMsgPtr->Data[4] = (uint8_t)(UartBalanceStatus.Flag>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(UartBalanceStatus.Flag>>8);
				 break;

			//温度
			case CANAPP_INDEX_CELL_TEMP:
		        for(i = 0U; i < PACK_NTC_NUM; i++)
				{				 
					i16V = BmsData.PackNtcK[i];
					i16V -= 2731;
					i16V /= 10;
					i16Value[i] = i16V;
				}
				 //i16Value[0] = BmsData.PackNtcK[0];  //电芯温度1
				 //i16Value[1] = BmsData.PackNtcK[1];  //电芯温度2
				 //i16Value[2] = BmsData.PackNtcK[2];  //电芯温度3
				 //i16Value[3] = BmsData.PackNtcK[3];  //电芯温度4
				i16V = BmsData.MosNtcK[0];
				i16V -= 2731;
				i16V /= 10;				 
				i16Value[4] = i16V;
				i16V = BmsData.MosNtcK[1];
				i16V -= 2731;
				i16V /= 10;				
				i16Value[5] = i16V; 	
				i16V = BmsData.PreRNtcK;
				i16V -= 2731;
				i16V /= 10;					
				i16Value[6] = i16V; 
				
				 if(CanApp_SdoSubIndex < 0x07U)
				 {
				 	if(CanApp_SdoSubIndex <PACK_NTC_NUM+3)
				 	{
				 		 TxMsgPtr->Data[3] = CanApp_SdoSubIndex;
						 TxMsgPtr->Data[4] = (uint8_t)(i16Value[CanApp_SdoSubIndex]>>0);
						 TxMsgPtr->Data[5] = (uint8_t)(i16Value[CanApp_SdoSubIndex]>>8);
						 TxMsgPtr->Data[6] = 0U;
						 TxMsgPtr->Data[7] = 0U;
					}
				 }
				 else if(CanApp_SdoSubIndex == 0xffU)
				 {
				 	if(CanApp_biSdoRxSuccess == ON)//接收到命令时
				 	{
						CanApp_ReqMsgNum = PACK_NTC_NUM;
					}
					else
					{}

					if(CanApp_CurMsgNum < CanApp_ReqMsgNum)
					{
						TxMsgPtr->Data[3] = CanApp_CurMsgNum;
						TxMsgPtr->Data[4] = (uint8_t)(i16Value[CanApp_CurMsgNum]>>0);
						TxMsgPtr->Data[5] = (uint8_t)(i16Value[CanApp_CurMsgNum]>>8);
						TxMsgPtr->Data[6] = 0U;
						TxMsgPtr->Data[7] = 0U;
					}
					else
					{
						CanApp_ReqMsgNum = 0U;
					}
				 }	
				 else
				 {}
				 break;

			//电芯电压
			case CANAPP_INDEX_CELL_VOLT:
				 if(CanApp_SdoSubIndex <= 15U)
				 {
				 	 if(CanApp_SdoSubIndex < CELL_NUM)
				 	 {
				 	 	 TxMsgPtr->Data[3] = CanApp_SdoSubIndex;
						 TxMsgPtr->Data[4] = (uint8_t)(BmsData.CellVoltage[CanApp_SdoSubIndex]>>0);
						 TxMsgPtr->Data[5] = (uint8_t)(BmsData.CellVoltage[CanApp_SdoSubIndex]>>8);
						 TxMsgPtr->Data[6] = 0U;
						 TxMsgPtr->Data[7] = 0U;
					 }					 
				 }
				 else if(CanApp_SdoSubIndex == 0xffU)
				 {
				 	if(CanApp_biSdoRxSuccess == ON)
				 	{
						CanApp_ReqMsgNum = CELL_NUM;
					}
					else
					{}

					if(CanApp_CurMsgNum < CanApp_ReqMsgNum)
					{
						if(CanApp_CurMsgNum < CELL_NUM)
						{
							TxMsgPtr->Data[3] = CanApp_CurMsgNum;
							TxMsgPtr->Data[4] = (uint8_t)(BmsData.CellVoltage[CanApp_CurMsgNum]>>0);
							TxMsgPtr->Data[5] = (uint8_t)(BmsData.CellVoltage[CanApp_CurMsgNum]>>8);
							TxMsgPtr->Data[6] = 0U;
							TxMsgPtr->Data[7] = 0U;
						}
						else
						{
							CanApp_ReqMsgNum = 0U;
						}
					}
					else
					{
						CanApp_ReqMsgNum = 0U;
					}
				 }
				 else
				 {}
				 break;

			case CANAPP_INDEX_RESTART_CNT://重启次数
				 TxMsgPtr->Data[4] = (uint8_t)(StoreData.RestartCnt>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(StoreData.RestartCnt>>8);
				 break;
				 
			case CANAPP_INDEX_REMAIN_CHG_TIME://剩余充电时间
				 if(BmsData.Current > 0)
				 {
	                 u16Value = (uint16_t)60*(SocDataStore.ActualCap-SocDataStore.RemainCap)/BmsData.ChargeCurrent;
				 }
				 else
				 {
	                 u16Value = 0xffU;
				 }
				 TxMsgPtr->Data[4] = ((uint8_t)u16Value);
				 break;
				 
			case CANAPP_INDEX_REMAIN_DIS_TIME://剩余放电时间
				 if(BmsData.Current < 0)
				 {
	                 u16Value = (uint16_t)60*SocDataStore.RemainCap/BmsData.DisChargeCurrent;
				 }
				 else
				 {
	                 u16Value = 0xffU;
				 }
				 TxMsgPtr->Data[4] = ((uint8_t)u16Value);
				 break;
				 
			case CANAPP_INDEX_DIS_POWER://瞬时放电功率

				 if(BmsData.Current < 0)
				 {
	                 u16Value = (uint16_t)((uint32_t)BmsData.DisChargeCurrent*BmsData.BatteryVoltage/1000000);
				 }
				 else
				 {
					 u16Value = 0U;
				 }
				 TxMsgPtr->Data[4] = (uint8_t)(u16Value>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(u16Value>>8);
				 break;
				 
			case CANAPP_INDEX_LEARN_CAP_STATUS://容量学习状态
                 TxMsgPtr->Data[4] = StudyFlag;
				 break;
				 
			case CANAPP_INDEX_LEARN_CAP://最后一次学习的实际容量
				 TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.ActualCap>>0);
				 TxMsgPtr->Data[5] = (uint8_t)(SocDataStore.ActualCap>>8);
				 TxMsgPtr->Data[6] = (uint8_t)(SocDataStore.ActualCap>>16);
				 TxMsgPtr->Data[7] = (uint8_t)(SocDataStore.ActualCap>>24);
				 break;
				 
			case CANAPP_INDEX_LEARN_CAP_CNT://成功触发学习的次数
				 TxMsgPtr->Data[4] = (uint8_t)(SocDataStore.BattCycleCnt>>0);
				 break;
				 
			case CANAPP_INDEX_CHGMOS_CTRL://充电MOS控制指令
			     if(RxMsgPtr->Data[4]==1)
			     {
			        BatStatus.Bit.HostChg = 0;
			     }
				 else
				 {
				    BatStatus.Bit.HostChg = 1;
				 }
				 if(!BatStatus.Bit.Cmos)
				 {
				    TxMsgPtr->Data[4] = 1;
				 }
				 else
				 {
				    TxMsgPtr->Data[4] = 0;
				 }
				 break;
		/*		 
		 case CANAPP_INDEX_CURRENT_ID_CTRL:      //电流原始数据上报控制 ，为1时开启此功能，为0时关闭次功能?
			  if(RxMsgPtr->Data[4]==1)
			  {
				 BatStatus.Bit.CurrId = 1;
			  }
			  else
			  {
				 BatStatus.Bit.CurrId = 0;
			  }
			  TxMsgPtr->Data[4] = BatStatus.Bit.CurrId;
			  break;*/
		  case CANAPP_INDEX_MAX_CHGDIS_CURRENT:	  //最大充电/放电电流
			  TxMsgPtr->Data[4] = (uint8_t)(CaChg_MaxChgI_is>>0);
			  TxMsgPtr->Data[5] = (uint8_t)(CaChg_MaxChgI_is>>8);
			  TxMsgPtr->Data[6] = (uint8_t)(CaChg_MaxDsgI_is>>0);
			  TxMsgPtr->Data[7] = (uint8_t)(CaChg_MaxDsgI_is>>8);
			   break;
		   case CANAPP_INDEX_MAX_CHG_VOL:   //允许最大充电电压
               ParaData.max_charge_vol = BmsData.LmtChgVolt; 
			   TxMsgPtr->Data[4] = (uint8_t)(ParaData.max_charge_vol>>0);
			   TxMsgPtr->Data[5] = (uint8_t)(ParaData.max_charge_vol>>8);
				break;
			case CANAPP_INDEX_PARA_STATUS:	 //并包告警/故障状态
				
				ParaData.UartParaStatus.Para = ReadMtWorkState();
				
				TxMsgPtr->Data[4] = (uint8_t)(ParaData.UartParaStatus.Flag>>0);
				TxMsgPtr->Data[5] = (uint8_t)(ParaData.UartParaStatus.Flag>>8);
				 break;
			case CANAPP_INDEX_HISTORY:	 
			{
				// 先清空发送缓冲区，防止脏数据
				for(i=0; i<4; i++) TxMsgPtr->Data[i] = 0;
				if (CanApp_SdoSubIndex <= 0x0E) // 读取单条历史故障（0x00~0x0E）
				{
					// 先读取对应索引的历史数据到 EflashInfo
					if (DataLogStoreRead(1) == SUCCESS)
					{
						PrepareLogCache(); // 转换成协议 4 字节格式
						TxMsgPtr->Data[0] = 1;      // 单条读取时，报文条数为 1
						TxMsgPtr->Data[1] = LogCache[1 * 4 + 0];
						TxMsgPtr->Data[2] = LogCache[1 * 4 + 1];
						TxMsgPtr->Data[3] = LogCache[1 * 4 + 2];
						TxMsgPtr->Data[4] = 0U;
						TxMsgPtr->Data[5] = 0U;
						TxMsgPtr->Data[6] = 0U;
						TxMsgPtr->Data[7] = 0U;
					}
					else
					{
						TxMsgPtr->Data[0] = 1;      // 条数
						TxMsgPtr->Data[1] = 0xEE;   // 错误标志（自定义）
					}
					 logCurentFrameNum = 0U;
				}
				else if (CanApp_SdoSubIndex == 0xFF) // 请求读取所有历史记录（最多 50 条）
				{
					
					logNum = EflashIndex.eFlashLogNum; 
					if (EflashIndex.eFlashLogNum > 50) logNum = 50; // 限制最大发送 50 条，防止 CAN 阻塞
					if(CanApp_biSdoRxSuccess == ON)
				 	{
						CanApp_ReqMsgNum = 50;
					}
					else
					{}
					if(CanApp_HistoryCurMsgNum < CanApp_ReqMsgNum)
					{
						if(CanApp_HistoryCurMsgNum < logNum)
						{
							if (DataLogStoreRead(CanApp_HistoryCurMsgNum) == SUCCESS)
							{
								PrepareLogCache(); // 打包当前这条历史

								// 按协议要求连续发送 0x00~0x0E 的 16 个数据包
								if(logCurentFrameNum <= 0x0E)
								{
									TxMsgPtr->Data[0] = CanApp_HistoryCurMsgNum;      // 第一个字节固定为当前报文条数 (1~50)
									TxMsgPtr->Data[1] = LogCache[logCurentFrameNum * 4 + 0];
									TxMsgPtr->Data[2] = LogCache[logCurentFrameNum * 4 + 1];
									TxMsgPtr->Data[3] = LogCache[logCurentFrameNum * 4 + 2];
									TxMsgPtr->Data[4] = 0U;
									TxMsgPtr->Data[5] = 0U;
									TxMsgPtr->Data[6] = 0U;
							        TxMsgPtr->Data[7] = 0U;
									logCurentFrameNum++;
								}
								else
								{
									logCurentFrameNum = 0U;
								}
							}
                            else
                            {
                                CanApp_HistoryCurMsgNum++;  // 索引00 读取失败，累加继续；
                            }
						}
						else
						{
							CanApp_ReqMsgNum = 0U; logCurentFrameNum = 0U;
						}
					}
					else
					{
						CanApp_ReqMsgNum = 0U; logCurentFrameNum = 0U;
					}
				}
				break;
			}
			default:
				CanApp_biSdoRxSuccess = OFF;
				CanApp_ReqMsgNum = 0U;
				break;
		}

        if((CanApp_SdoIndex ==  CANAPP_INDEX_HISTORY)&&(CanApp_SdoSubIndex == 0xFF))
		{
			if((CanApp_biSdoRxSuccess == ON) || (CanApp_HistoryCurMsgNum <CanApp_ReqMsgNum))
            {   
				CanApp_biSdoRxSuccess = OFF;
                if(logCurentFrameNum == 0x0F) // 共 0x0E帧
				{
					CanApp_HistoryCurMsgNum++;
					logCurentFrameNum = 0U;
				}
			}
			TxMsgPtr->StdId = (CANAPP_FUNC_RES|CANAPP_NODE_ID);
             extern uint8_t  GetDetId(void);
            if(GetDetId() == 1)
            {
              TxMsgPtr->StdId = (CANAPP_FUNC_RES|CANAPP_NODE_ID);
            }
            if(GetDetId() == 2)
            {
              TxMsgPtr->StdId = (CANAPP_FUNC_RES|CANAPP_NODE_PRAR_ID);
            }
            TxMsgPtr->IDE = CAN_ID_STD;
	        TxMsgPtr->DLC = 8U;
	        TxMsgPtr->RTR     = CAN_RTRQ_DATA;
			CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
		}
		else if((CanApp_biSdoRxSuccess == ON) || (CanApp_CurMsgNum <CanApp_ReqMsgNum))
		{
			CanApp_biSdoRxSuccess = OFF;
			CanApp_CurMsgNum++;
			TxMsgPtr->StdId = (CANAPP_FUNC_RES|CANAPP_NODE_ID);
//		#ifdef MY_ADDR_ID_2
//			TxMsgPtr->StdId = (CANAPP_FUNC_RES|CANAPP_NODE_PRAR_ID);
//		#endif
             extern uint8_t  GetDetId(void);
            if(GetDetId() == 1)
            {
              TxMsgPtr->StdId = (CANAPP_FUNC_RES|CANAPP_NODE_ID);
            }
            if(GetDetId() == 2)
            {
              TxMsgPtr->StdId = (CANAPP_FUNC_RES|CANAPP_NODE_PRAR_ID);
            }
            TxMsgPtr->IDE = CAN_ID_STD;
	        TxMsgPtr->DLC = 8U;
	        TxMsgPtr->RTR     = CAN_RTRQ_DATA;
			
			i = CAN_DATA[CanApp_Id].len;
            TxMsgPtr->Data[0] = ((i<=4&&i>0)?(CMD_SPEC[i-1]):(CMD_SPEC[0]));
            TxMsgPtr->Data[1] = (uint8_t)(CanApp_SdoIndex);
            TxMsgPtr->Data[2] = (uint8_t)(CanApp_SdoIndex>>8);
            TxMsgPtr->Data[3] = CanApp_SdoSubIndex;
//			queue_push_back(AppTxQueue, TxMsgPtr);
			CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
		}
		else//接收索引未找到
		{
			CanApp_ReqMsgNum = 0U;
		}
	}
}


void CanApp_SelfProtocal(CanRxMessage * RxMsgPtr)
{
	uint8_t i,data0;
	CanTxMessage *TxMsgPtr = &CanApp_TxMsg[1];
	
   if (RxMsgPtr == NULL && TxMsgPtr == NULL) 
   {	
	  return;
   }
	data0 = 0x60U;
//#ifdef MY_ADDR_ID_2
//	data0 = 0x62U;	
//#endif
        extern uint8_t  GetDetId(void);
        if(GetDetId() == 1)
        {
          data0 = 0x60U;
        }
        if(GetDetId() == 2)
        {
          data0 = 0x62U;	
        }
		if(RxMsgPtr->StdId == 0x600U && RxMsgPtr->Data[0] == data0)
		{	
			for(i=0;i<8;i++)
			{
				TxMsgPtr->Data[i] = RxMsgPtr->Data[i];
			}
            mcu_can_rx_eor_cnt = 0;
			
			switch(RxMsgPtr->Data[1])
			{
				/*case 0x10U://2.self-define protocal--CAN->485
					if(RxMsgPtr->Data[2] == 0x04U && RxMsgPtr->Data[3] == 0x12U &&
					   RxMsgPtr->Data[4] == 0x34U && RxMsgPtr->Data[5] == 0x56U && 
					   RxMsgPtr->Data[6] == 0x78U && RxMsgPtr->Data[7] == 0x88U)
					{				
						//Mode_SetFET(FET_OFF);
						//AFE_ClosePreChgDsg();
						StoreData.f_can_use = ON;
						DataFlashStoreWrite();
						//DFApp_ForceWrite();
						
						//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
						//queue_push_back(AppTxQueue, &TxMsgPtr);
//						while(CanIf_ReadTxStatus(0) == CAN_TX_PENDING);
//						MCU_SW_RESET();
					}

					break;
*/
					case 0x11U://test mode.
					if(RxMsgPtr->Data[4] == 0x55U && RxMsgPtr->Data[5] == 0xAAU && 
					   RxMsgPtr->Data[6] == 0x55U )
					{
						CanApp_biTestMode = (RxMsgPtr->Data[7] > 0U)?(ON):(OFF);
						//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
						//queue_push_back(AppTxQueue, &TxMsgPtr);
					}

					break;

					/*case 0x08U://read log Data
					if(RxMsgPtr->Data[2] == 0x04U && RxMsgPtr->Data[3] == 0x00U && 
					   RxMsgPtr->Data[4] == 0x00U && RxMsgPtr->Data[5] == 0x00U &&
					   RxMsgPtr->Data[6] == 0x00U && RxMsgPtr->Data[7] == 0x01U)
					{
						CanApp_biRdLogData = ON;
						CanApp_biTestMode = OFF;
						//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
						//queue_push_back(AppTxQueue, &TxMsgPtr);
					}
					else if(RxMsgPtr->Data[2] == 0x04U && RxMsgPtr->Data[3] == 0x00U && 
					   RxMsgPtr->Data[4] == 0x00U && RxMsgPtr->Data[5] == 0x00U &&
					   RxMsgPtr->Data[6] == 0x00U && RxMsgPtr->Data[7] == 0x02U)
					{
//						DFErr_EraseAll();//erase log dataflash.
                        EraseAllDatalog();
						//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
						//queue_push_back(AppTxQueue, &TxMsgPtr);

					}
					else if(RxMsgPtr->Data[2] == 0x04U && RxMsgPtr->Data[3] == 0x00U && 
					   RxMsgPtr->Data[4] == 0x00U && RxMsgPtr->Data[5] == 0x00U &&
					   RxMsgPtr->Data[6] == 0x00U && RxMsgPtr->Data[7] == 0x03U)
					{
//						DFApp_EraseAll();//erase app dataflash.
                        EraseAllDatalog();
						//CanIf_StartSend((const CanTxMessage*)TxMsgPtr);
						//queue_push_back(AppTxQueue, &TxMsgPtr);
//						while(CanIf_ReadTxStatus(0) == CAN_TX_PENDING);
//						MCU_SW_RESET();
					}
				
					break;*/

			}
			CAN_TransmitMessage(SW_CAN_DEV, TxMsgPtr);
		}

	
	/*if(CanApp_biTestMode == ON)
	{
		if(CanApp_Cnt[0] >= 5U)
		{
			//CanApp_Cnt[0] = 0U;
			//CanApp_LoadData();
		}
	}*/
#if 0
	if(CanApp_biRdLogData == ON)
	{
		if(CanApp_Cnt[0] >= 5U)
		{
			CanApp_Cnt[0] = 0U;
			CanApp_ReadLogInfo();
			CanApp_biRdLogData = OFF;
		}
	}
#endif

}


void CanApp_CountCbk(void)
{
    (CanApp_Cnt[0] < 0xfff0U) ? (CanApp_Cnt[0]++) : (CanApp_Cnt[0] = 0xfff0U);	
    (CanApp_Cnt[1] < 0xfff0U) ? (CanApp_Cnt[1]++) : (CanApp_Cnt[1] = 0xfff0U);
    (CanApp_Cnt[2] < 0xfff0U) ? (CanApp_Cnt[2]++) : (CanApp_Cnt[2] = 0xfff0U);
}

void CanApp_Init(void)
{
	volatile uint8_t i;
	
	//CanApp_biTestMode = OFF;

	CanApp_Id = 0U;
	CanApp_TxMsg[0].StdId = (CANAPP_FUNC_RES|CANAPP_NODE_ID);
	CanApp_TxMsg[0].IDE = CAN_ID_STD;
	CanApp_TxMsg[0].DLC = 8U;
	CanApp_TxMsg[0].RTR     = CAN_RTRQ_DATA;


	CanApp_TxMsg[1].StdId = 0x601U;
	CanApp_TxMsg[2].StdId = 0x184U;
	for(i = 1U; i < CANAPP_TX_MSG_NUM; i++)
	{
		CanApp_TxMsg[i].IDE = CAN_ID_STD;
		CanApp_TxMsg[i].DLC = 8U;
		CanApp_TxMsg[i].RTR     = CAN_RTRQ_DATA;
		CanApp_TxMsg[i].Data[0] = 0U;
		CanApp_TxMsg[i].Data[1] = 0U;
		CanApp_TxMsg[i].Data[2] = 0U;
		CanApp_TxMsg[i].Data[3] = 0U;
		CanApp_TxMsg[i].Data[4] = 0U;
		CanApp_TxMsg[i].Data[5] = 0U;
		CanApp_TxMsg[i].Data[6] = 0U;
		CanApp_TxMsg[i].Data[7] = 0U;
	}
	//queue_push_back(AppTxQueue, &CanApp_TxMsg[1]);
	//CAN_TransmitMessage(SW_CAN_DEV, &CanApp_TxMsg[2]);
}

#if 0
void CanApp_Main(void)
{
	volatile CanTxMessage RxMsg;
	
	if(StoreData.f_can_use == ON)
	{
		CanApp_ConverDataFormat();//数据格式转换
			
		CanApp_GetRequest(&RxMsg);//获取接收报文

		CanApp_UserProtocal(&RxMsg);//CANopen协议

		CanApp_SelfProtocal(&RxMsg);//内部测试协议
	}
}
#endif

