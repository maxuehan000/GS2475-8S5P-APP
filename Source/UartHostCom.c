/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : UartHostCom.c
  Version       : Initial Draft
  Author        : 2615E
  Created       : 2023/2/18
  Last Modified :
  Description   : 电池包之间485通讯接口
  Function List :
  History       :
  1.Date        : 2023/2/18
    Author      : 2615E
    Modification: Created file

*******************************************************************************/
#include <string.h>

#include "n32l40x.h"
#include "SystemDefs.h"
#include "DataFlash.h"
#include "UartHostCom.h"
#include "Board.h"
#include "UartDebug.h"
#include "SocCalc.h"
#include "SleepCtrl.h"
#include "BmsCtrl.h"
#include "gotoboot.h"
#include "Event.h"
#include "PCF85063A.h"
#include "kc61304h.h"
#include "Discharge.h"
#include "UartDebug.h"
#include "CanApp.h"

#ifdef UARTGS_MODEULE
str_GS_Data	GS_Data;
str_GS_Data2	GS_Data2;

u8 TB_ActFlag = 0;
u8 TB_RxTimer = 0;
u8 TB_RxLen = 0;
u8 TB_RxBuf[TB_RX_LEN];
u8 TB_TxBuf[TB_TX_LEN];
#define GW_SW_VER   "V1.0"
#define GW_FACTORY   "Blueway"
extern t_KC61304H_CHIP qcgChip;
/*--------------------------------------
名	称:	GS_DataUpdate

功	能:	更新跟主控通讯数据

参	数:	void

返回值:	void
--------------------------------------*/
void GS_DataUpdate(void)
{
    u8 i = 0;
	s16 CellNtcK;
	GS_Data.CurAvg = (BmsData.Current&0xff000000)>>24;
	GS_Data.CurAvg |= (BmsData.Current&0x00ff0000)>>8;
	GS_Data.CurAvg |= (BmsData.Current&0x0000ff00)<<8;
	GS_Data.CurAvg |= (BmsData.Current&0x000000ff)<<24;
	GS_Data.BatActualCap = (SocDataStore.ActualCap&0xff000000)>>24;
	GS_Data.BatActualCap |= (SocDataStore.ActualCap&0x00ff0000)>>8;
	GS_Data.BatActualCap |= (SocDataStore.ActualCap&0x0000ff00)<<8;
	GS_Data.BatActualCap |= (SocDataStore.ActualCap&0x000000ff)<<24;	
	GS_Data.BatActualCap2 = (SocDataStore.ActualCap&0xff000000)>>24;
	GS_Data.BatActualCap2 |= (SocDataStore.ActualCap&0x00ff0000)>>8;
	GS_Data.BatActualCap2 |= (SocDataStore.ActualCap&0x0000ff00)<<8;
	GS_Data.BatActualCap2 |= (SocDataStore.ActualCap&0x000000ff)<<24;	
	GS_Data.BatRemainCap = (SocDataStore.RemainCap&0xff000000)>>24;
	GS_Data.BatRemainCap |= (SocDataStore.RemainCap&0x00ff0000)>>8;
	GS_Data.BatRemainCap |= (SocDataStore.RemainCap&0x0000ff00)<<8;
	GS_Data.BatRemainCap |= (SocDataStore.RemainCap&0x000000ff)<<24;	
	GS_Data.VolTotal = (BmsData.BatteryVoltage&0xff00)>>8;
	GS_Data.VolTotal |= (BmsData.BatteryVoltage&0x00ff)<<8;
	GS_Data.SOCS = (SocAhCnt.SocDis&0xff00)>>8;
	GS_Data.SOCS |= (SocAhCnt.SocDis&0x00ff)<<8;
    GS_Data.BatCycle = (SocDataStore.BattCycleCnt&0xff00)>>8;
	GS_Data.BatCycle |= (SocDataStore.BattCycleCnt&0x00ff)<<8;

	GS_Data.ProtectStatus = (UartBmsProtectStatus.Flag&0xff00)>>8;
	GS_Data.ProtectStatus |= (UartBmsProtectStatus.Flag&0x00ff)<<8;
    GS_Data.AlarmStatus = (UartBmsAlarmStatus.Flag&0xff00)>>8;
	GS_Data.AlarmStatus |= (UartBmsAlarmStatus.Flag&0x00ff)<<8;
    GS_Data.BmsStatus = (UartBmsStatus.Flag&0xff00)>>8;
	GS_Data.BmsStatus |= (UartBmsStatus.Flag&0x00ff)<<8;
    GS_Data.BalCell = (qcgChip.cb_status&0xff00)>>8; 
	GS_Data.BalCell |= (qcgChip.cb_status&0x00ff)<<8;
    for (i = 0; i < PACK_NTC_NUM; i++)
    {
        CellNtcK = BmsData.PackNtcK[i];
		CellNtcK -= 2731;
		CellNtcK /= 10;
		GS_Data.CellNtcK[i] = (CellNtcK&0xff00)>>8;
		GS_Data.CellNtcK[i] |= (CellNtcK&0x00ff)<<8;
    }
    CellNtcK = BmsData.PreRNtcK;
	CellNtcK -= 2731;
	CellNtcK /= 10;
	GS_Data.PreRNtcK = (CellNtcK&0xff00)>>8;
	GS_Data.PreRNtcK|= (CellNtcK&0x00ff)<<8;	
    for (i = 0; i < MOS_NTC_NUM; i++)
    {
        CellNtcK = BmsData.MosNtcK[i];
		CellNtcK -= 2731;
		CellNtcK /= 10;	
		GS_Data.MosNtcK[i] = (CellNtcK&0xff00)>>8;
		GS_Data.MosNtcK[i] |= (CellNtcK&0x00ff)<<8;		
    }
    for (i = 0; i < CELL_NUM; i++)
    {
        GS_Data.Vol[i] = (BmsData.CellVoltage[i]&0xff00)>>8;
		GS_Data.Vol[i] |= (BmsData.CellVoltage[i]&0x00ff)<<8;
    }   
    //GS_Data2.BatRemainCap[0] = (SocDataStore.RemainCap&0x000000ff)>>0;
	//GS_Data2.BatRemainCap[1] = (SocDataStore.RemainCap&0x0000ff00)>>8;
    GS_Data2.BatActualCap[0] = (SocDataStore.ActualCap&0xff000000)>>24;
	GS_Data2.BatActualCap[1] = (SocDataStore.ActualCap&0x00ff0000)>>16;
    GS_Data2.BatActualCap[2] = (SocDataStore.ActualCap&0x0000ff00)>>8;
	GS_Data2.BatActualCap[3] = (SocDataStore.ActualCap&0x000000ff)>>0;		
		memcpy((uint8_t *)&GS_Data2.Sw_Ver[0], GW_SW_VER, 4);
		memcpy((uint8_t *)&GS_Data2.Factory[0], GW_FACTORY, 7);	
    for (i = 0; i < 12; i++)
    {	
	   GS_Data2.Sn[i] = QRData.QR_Code[i];
    }
}

/*--------------------------------------
名	称:	CrcCalcPtr

功	能:	CRC校验

参	数:	u8* ptr, u16 len

返回值:	CRC16
--------------------------------------*/
u16 CrcCalcPtr(u8 *ptr, u16 len)
{
    u16 j = 0;
    u16 reg_crc = 0xFFFF;

    while (len--)
    {
        reg_crc ^= *ptr++;

        for (j = 0; j < 8; j++)
        {
            if (reg_crc & 0x01)
            {
                reg_crc = (reg_crc >> 1) ^ 0xA001;
            }
            else
            {
                reg_crc = (reg_crc >> 1);
            }
        }
    }
    return reg_crc;
}

/*--------------------------------------
名	称:	GS_RxData

功	能:	与主机通讯串口接收数据

参	数:	data

返回值:	void
--------------------------------------*/
void GS_RxData(u8 data)
{
    if (TB_ActFlag)/*- 数据解析状态不接受数据 -*/
    {
        return;
    }

    TB_RxBuf[TB_RxLen] = data;

    TB_RxTimer = 0;

    if (TB_RxBuf[0] != BCM_SYN0)/*- 帧头不对 -*/
    {
        TB_RxLen = 0;
        TB_RxTimer = 0;
        return;
    }
    /*else if (TB_RxBuf[2] != BCM_SYN1)//- 帧头不对 -//
    {
        TB_RxLen = 0;
        TB_RxTimer = 0;
        return;
    }*/	
	else if(true == BmsIsShutdown())
	{
		if((TB_RxBuf[0] == BCM_SYN0)&&(TB_RxBuf[2] == BCM_SYN1||TB_RxBuf[2] == 0x17))
		{
			BmsSetShutdown(false);
			parashutdown = 0;
		}
	}

    if (TB_RxLen < (TB_RX_LEN - 1))
    {
        TB_RxLen++;
    }
    else
    {
        TB_RxLen = 0;
    }
}
/*--------------------------------------
名	称:	GS_UartCtrl

功	能:	校验接收的数据是否有效

参	数:	void

返回值:	void
--------------------------------------*/
void GS_UartCtrl(void)
{
    //u8 i;
    u16 checksum0, checksum1, checksum2, CMD_LEN,DataLen;
    u16 TX_Legth = 0,Start_Add;
	
	
    if (TB_RxLen)
        TB_RxTimer++;

    if (TB_RxTimer >= 10)
    {
        if (TB_RxLen < 5)
        {
            TB_RxLen = 0;
            TB_RxTimer = 0;
            return;
        }

        if (TB_RxBuf[1] != 6 && TB_RxBuf[1] != 3)
        {
            TB_RxLen = 0;
            TB_RxTimer = 0;
            return;
        }
        if (TB_RxBuf[5] > TB_TX_LEN/2)
        {
            TB_RxLen = 0;
            TB_RxTimer = 0;
            return;
        }
        Start_Add = 0;//(u16)256 * TB_RxBuf[3] + TB_RxBuf[CMD_LEN + 3+1];
        /*if (Start_Add > 0x0031)
        {
            TB_RxLen = 0;
            TB_RxTimer = 0;
            return;
        }*/
			
        TB_ActFlag = 1;

        EnterSleepDelay = 0;

        checksum1 = CrcCalcPtr((u8 *)&TB_RxBuf[0], TB_RxLen - 2);

		if(TB_RxBuf[1] == 6)
		{
	        CMD_LEN = TB_RxBuf[1];
	        DataLen = 76;//TB_RxBuf[5]*2;
		}
		else
		{
	        CMD_LEN = 3;
	        DataLen = 27;		   
		}
		checksum2 = (u16)256 * TB_RxBuf[CMD_LEN + 1] + TB_RxBuf[CMD_LEN];

        if (checksum1 == checksum2)
        {
	  		if(TB_RxBuf[1] == 6)
			{
				/*- 应答帧头 -*/
	            TB_TxBuf[0] = BMS_SYN0;
	            TB_TxBuf[2] = BMS_SYN1;

	            if (TB_RxBuf[2] == BMS_SYN1) /*- 读数据 -*/
	            {
	                TB_TxBuf[1] = (u8)DataLen+1+2;

	                /*- 数据内容 -*/
	                memcpy((u8 *)(&TB_TxBuf[3]), (u8 *)(&GS_Data) + Start_Add, DataLen);

	                /*- 计算CRC -*/
	                checksum0 = CrcCalcPtr((u8 *)&TB_TxBuf[0], DataLen+2+1);

	                TB_TxBuf[DataLen+2+1] = (u8)checksum0;
	                TB_TxBuf[DataLen+2+1+1] = (u8)(checksum0 >> 8);

	                TX_Legth = DataLen+2+1+2;
	            }
	  		}
			else
			{
				/*- 应答帧头 -*/
	            TB_TxBuf[0] = BMS_SYN0;
	            TB_TxBuf[1] = 0x1E;
				TB_TxBuf[2] = 0x17;
                /*- 数据内容 -*/
                memcpy((u8 *)(&TB_TxBuf[3]), (u8 *)(&GS_Data2) + Start_Add, DataLen);

                /*- 计算CRC -*/
                checksum0 = CrcCalcPtr((u8 *)&TB_TxBuf[0], DataLen+2+1);

                TB_TxBuf[DataLen+2+1] = (u8)checksum0;
                TB_TxBuf[DataLen+2+1+1] = (u8)(checksum0 >> 8);

                TX_Legth = DataLen+2+1+2;				
			}
            Delay1ms(3);
            UartLPStartSend((u8 *)TB_TxBuf, TX_Legth);
            HostOnlineSet(true);
            TBUartTimer = TBUART_TIMEOUT;
            TB_RxLen = 0;
            TB_RxTimer = 0;
            TB_ActFlag = 0;

            memset(TB_RxBuf, 0, TB_RX_LEN);
        }
        else
        {
            TB_RxLen = 0;
            TB_RxTimer = 0;
            TB_ActFlag = 0;
            memset(TB_RxBuf, 0, TB_RX_LEN);
            memset(TB_TxBuf, 0, TB_TX_LEN);
        }
    }
	/*else
	{
	   static u8 cnt;
	   cnt++;
	   if(cnt>=200)
	   {
	      cnt =0;
		  for(u8 i =0;i<20;i++)
		  {
		     TB_TxBuf[i] = 0xaa;
		  }	 
	      UartLPStartSend((u8 *)TB_TxBuf, 20);
	   }
	}*/
}
#endif
