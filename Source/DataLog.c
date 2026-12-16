/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : UartLcdCom.c
  Version       : Initial Draft
  Author        : 2615E
  Created       : 2023/2/18
  Last Modified :
  Description   : lcd通讯接口
  Function List :
  History       :
  1.Date        : 2023/2/18
    Author      : 2615E
    Modification: Created file

*******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "n32l40x.h"
#include "SystemDefs.h"
#include "DataFlash.h"
#include "DataLog.h"
#include "Board.h"
#include "AfeFunctional.h"
//#include "UartBmsCom.h"
#include "BmsCtrl.h"
#include "W25X40.h"
#include "McuHal_N32L40X.h"
#include "kc61304h.h"
#include "SocCalc.h"
//#include "UartHostCom.h"


#define EFLASH_INDEX_PAGE_SIZE   ((uint32_t)4*1024)     // 4K-byte

#define EFLASH_PAGESIZE     ((uint32_t)256)         // 256-byte per page > sizeof(_EFLASH_INFO_T)
#define EFLASH_RAM_SIZE     ((uint32_t)512*1024)    // 512K-byte

#define EFLASH_INDEX_NUM    (EFLASH_INDEX_PAGE_SIZE/sizeof(_EFLASH_INDEX_T))
#define LOG_STORE_NUM		((EFLASH_RAM_SIZE-EFLASH_INDEX_PAGE_SIZE) / EFLASH_PAGESIZE)

#define LOG_STORE_ID        (0x2615E)
#define EXT_FLASH_ID        (0xA2615E)


_EFLASH_INFO_T EflashInfo;
_EFLASH_INDEX_T EflashIndex;
volatile uint8_t DataLogIsUpData;

_EFLASH_INFO_T EflashInfoT[3];
volatile uint8_t EflashNum;
/*******************************************************************************/
uint16_t DataLogCheckValue(uint8_t *pBuf, uint32_t length)
{
	uint32_t i;
	uint8_t j;
	uint16_t result;

	/* CRC-16 / XMODEM / x16 + x12 + x5 + 1 */
	result = 0;
    for (i = 0; i < length; i++)
    {
        result ^= (uint16_t)(pBuf[i] << 8);
        for (j = 0; j < 8; j++)
        {
            if ((result & 0x8000) > 0)
            {
                result = (uint16_t)((result << 1) ^ 0x1021);
            }
            else
            {
                result <<= 1;
            }
        }
    }

	return result;
}
/*******************************************************************************/
void DataLogInit(void)
{
    w25x40_flash_unlock();
    DataLogIsUpData = false;
    memset((uint8_t *)&EflashInfo, 0, (sizeof(_EFLASH_INFO_T)));
    EflashIndexInit();
}
#if 0
/*******************************************************************************
 ** @ function name : DataLogUpdata
 ** @ Description   : 更新datalog信息进行存储
 ** @ Input param   : void
 ** @ Return Value  :
*******************************************************************************/
void DataLogUpdata(_DATALOG_CAUSE DataLog_Cause)
{
    u8 i;
	
    EflashInfo.id = LOG_STORE_ID;
	EflashInfo.LogNum = StoreData.eFlashLogNum;
	EflashInfo.DataLog_Cause = DataLog_Cause;//
	EflashInfo.rtcTime = SystemRtcTime;
  EflashInfo.batStatus = BatStatus;
	
	for (i=0; i<CELL_NUM; i++)
	{
		if(i < FAKE_BAT_IDL)
		{
			EflashInfo.Vol[i] = BmsData.CellVoltage[i];				
		}
		else if((i > FAKE_BAT_IDL))
		{
			EflashInfo.Vol[i-1] = BmsData.CellVoltage[i];				
		}
	}
			
	for (i=0; i<PACK_NTC_NUM; i++)
	{
		EflashInfo.CellNtcK[i] = BmsData.PackNtcK[i];				
	}
	
	for (i=0; i<MOS_NTC_NUM; i++)
	{
		EflashInfo.MosNtcK[i] = BmsData.MosNtcK[i];				
	}
	EflashInfo.MosNtcK[2] = BmsData.PreRNtcK;
	EflashInfo.PcbNtcK[0] = 0;//TMP_0C_01K;
	EflashInfo.PcbNtcK[1] = 0;//TMP_0C_01K;
	EflashInfo.PcbNtcK[2] = 0;//TMP_0C_01K;
	EflashInfo.PcbNtcK[3] = 0;//TMP_0C_01K;
//	EflashInfo.BalState = BqData.Cell_Balance_Cell;
	EflashInfo.VolTotal = BmsData.BatteryVoltage;						
	EflashInfo.VolPack = BmsData.PackVoltage;
	EflashInfo.DisCurAvg = BmsData.DisChargeCurrent;                      
	EflashInfo.ChgCurAvg = BmsData.ChargeCurrent;   
	
	EflashInfo.MaxCellVolt = BmsData.CellVoltage[BmsData.CellVoltageMaxIndex];						
	EflashInfo.MinCellVolt = BmsData.CellVoltage[BmsData.CellVoltageMinIndex];
	EflashInfo.MaxCellNtcK = BmsData.PackNtcK[BmsData.PackNtcMaxIndex];                      
	EflashInfo.MinCellNtcK = BmsData.PackNtcK[BmsData.PackNtcMinIndex]; 
	EflashInfo.SOCS = SocAhCnt.SocDis;
	EflashInfo.SOH = SocAhCnt.Soh;	
	EflashInfo.BatCycle = SocDataStore.BattCycleCnt;	
	EflashInfo.BatActualCap = SocDataStore.ActualCap;
	EflashInfo.BatRemainCap = SocDataStore.RemainCap;
	EflashInfo.BmsMode = BmsGetMode(); 
	EflashInfo.reseave1 = 0;
	EflashInfo.reseave2 = 0;
//	EflashInfo.reseave3 = 0;
//	EflashInfo.reseave4 = 0;

#if 0	
	EflashInfo.sysID = SystemID;
    EflashInfo.alarmStatus = BatAlarmStates;
#ifdef  AFE_MODEULE  	
    EflashInfo.afeState = BqStatus.Safety_Status_A.Byte_Value | BqStatus.Safety_Status_B.Byte_Value<<8;//AfeInfo.AfeSafetyState.us;
#endif
#ifdef UARTBMS_MODEULE	
    EflashInfo.protocolMode = GetProtocolMode();	
    EflashInfo.psysVolMax = GetPSysVolMax();
#endif	
    
    EflashInfo.enChgRate = EnChgRate;
    EflashInfo.currentRate = CurrentRate;
    EflashInfo.currentDuty= CurrentDuty;
#endif    
    DataLogIsUpData = true;
    
    EflashIndex.eFlashLogNum += 1;
    EflashIndex.eFlashLogNum = EflashIndex.eFlashLogNum%LOG_STORE_NUM;
    EflashInfo.LogNum = EflashIndex.eFlashLogNum;
    StoreData.eFlashLogNum = EflashIndex.eFlashLogNum;
}
#endif
void DataLogUpdata(_DATALOG_CAUSE DataLog_Cause)
{
    u8 i;
	
	if(EflashNum>=3)
		EflashNum =0;
	
    EflashInfoT[EflashNum].id = LOG_STORE_ID;
	//EflashInfoT[EflashNum].LogNum = StoreData.eFlashLogNum;
	EflashInfoT[EflashNum].DataLog_Cause = DataLog_Cause;//
	EflashInfoT[EflashNum].rtcTime = SystemRtcTime;
  EflashInfoT[EflashNum].batStatus = BatStatus;
	
	for (i=0; i<CELL_NUM; i++)
	{
		if(i < FAKE_BAT_IDL)
		{
			EflashInfoT[EflashNum].Vol[i] = BmsData.CellVoltage[i];				
		}
		else if((i > FAKE_BAT_IDL))
		{
			EflashInfoT[EflashNum].Vol[i-1] = BmsData.CellVoltage[i];				
		}
	}
			
	for (i=0; i<PACK_NTC_NUM; i++)
	{
		EflashInfoT[EflashNum].CellNtcK[i] = BmsData.PackNtcK[i];				
	}
	
	for (i=0; i<MOS_NTC_NUM; i++)
	{
		EflashInfoT[EflashNum].MosNtcK[i] = BmsData.MosNtcK[i];				
	}
	EflashInfoT[EflashNum].MosNtcK[2] = BmsData.PreRNtcK;
	EflashInfoT[EflashNum].PcbNtcK[0] = 0;//TMP_0C_01K;
	EflashInfoT[EflashNum].PcbNtcK[1] = 0;//TMP_0C_01K;
	EflashInfoT[EflashNum].PcbNtcK[2] = 0;//TMP_0C_01K;
	EflashInfoT[EflashNum].PcbNtcK[3] = 0;//TMP_0C_01K;
	EflashInfoT[EflashNum].BalState = 0;/////////BqData.Cell_Balance_Cell;
	EflashInfoT[EflashNum].VolTotal = BmsData.BatteryVoltage;						
	EflashInfoT[EflashNum].VolPack = BmsData.PackVoltage;
	EflashInfoT[EflashNum].DisCurAvg = BmsData.DisChargeCurrent;                      
	EflashInfoT[EflashNum].ChgCurAvg = BmsData.ChargeCurrent;   
	
	EflashInfoT[EflashNum].MaxCellVolt = BmsData.CellVoltage[BmsData.CellVoltageMaxIndex];						
	EflashInfoT[EflashNum].MinCellVolt = BmsData.CellVoltage[BmsData.CellVoltageMinIndex];
	EflashInfoT[EflashNum].MaxCellNtcK = BmsData.PackNtcK[BmsData.PackNtcMaxIndex];                      
	EflashInfoT[EflashNum].MinCellNtcK = BmsData.PackNtcK[BmsData.PackNtcMinIndex]; 
	EflashInfoT[EflashNum].SOCS = SocAhCnt.SocDis;
	EflashInfoT[EflashNum].SOH = SocAhCnt.Soh;	
	EflashInfoT[EflashNum].BatCycle = SocDataStore.BattCycleCnt;	
	EflashInfoT[EflashNum].BatActualCap = SocDataStore.ActualCap;
	extern uint16_t DisStopRet_reason;
	EflashInfoT[EflashNum].BatRemainCap = DisStopRet_reason; //SocDataStore.RemainCap;
	EflashInfoT[EflashNum].BmsMode = BmsGetMode(); 
	EflashInfoT[EflashNum].reseave1 = 0;
	EflashInfoT[EflashNum].reseave2 = 0;
   
    /*DataLogIsUpData = true;
    
    EflashIndex.eFlashLogNum += 1;
    EflashIndex.eFlashLogNum = EflashIndex.eFlashLogNum%LOG_STORE_NUM;
    EflashInfoT[EflashNum].LogNum = EflashIndex.eFlashLogNum;
    StoreData.eFlashLogNum = EflashIndex.eFlashLogNum;*/
	EflashNum++;
	if(EflashNum>3) 
		EflashNum =0;
}

/*******************************************************************************/
ErrorStatus DatalogStoreWrite(uint32_t writePageNum)
{
    uint32_t writeAddr;
    ErrorStatus result;

    w25x40_flash_unlock();

    writePageNum = writePageNum%LOG_STORE_NUM;
    writeAddr = writePageNum*EFLASH_PAGESIZE + EFLASH_INDEX_PAGE_SIZE;

    result = SUCCESS;
    EflashInfo.id = LOG_STORE_ID;
    EflashInfo.checksum = DataLogCheckValue((uint8_t *)&EflashInfo, sizeof(_EFLASH_INFO_T) - sizeof(uint16_t));

    w25x40_flash_write(writeAddr,(uint8_t *)&EflashInfo,sizeof(_EFLASH_INFO_T));

    return result;
}

ErrorStatus DataLogStoreRead(uint32_t readPageNum)
{
    ErrorStatus result = ERROR;
    uint16_t checkValue;
    uint32_t readAddr;
    _EFLASH_INFO_T tempValue;
    uint8_t retry;

    readPageNum = readPageNum % LOG_STORE_NUM;
    readAddr = readPageNum * EFLASH_PAGESIZE + EFLASH_INDEX_PAGE_SIZE;

    for (retry = 0; retry < 3; retry++)
    {
        // 从Flash读取数据
        w25x40_flash_read(readAddr, (uint8_t *)&tempValue, sizeof(_EFLASH_INFO_T));
        // 计算校验值（排除checksum字段本身）
        checkValue = DataLogCheckValue((uint8_t *)&tempValue, sizeof(_EFLASH_INFO_T) - sizeof(uint16_t));
        // 验证ID和校验和
        if (tempValue.id == LOG_STORE_ID && tempValue.checksum == checkValue)
        {
            // 验证通过，复制到全局变量并返回成功
            memcpy((uint8_t *)&EflashInfo, (uint8_t *)&tempValue, sizeof(_EFLASH_INFO_T));
            result = SUCCESS;
            break;
        }
        __NOP(); __NOP();__NOP();__NOP();__NOP();__NOP();
    }

    return result;
}
void DataLogSchedule(void)
{
    static uint8_t ret = 0;
    static uint8_t retry_num = 0;
    uint8_t i;
    if(EflashNum>0 && ret == 0)
	{
	    DataLogIsUpData = true;	
		memcpy((uint8_t *)&EflashInfo, (uint8_t *)&EflashInfoT[0], sizeof(_EFLASH_INFO_T));
	    EflashIndex.eFlashLogNum += 1;
	    EflashIndex.eFlashLogNum = EflashIndex.eFlashLogNum%LOG_STORE_NUM;
	    EflashInfo.LogNum = EflashIndex.eFlashLogNum;
	    StoreData.eFlashLogNum = EflashIndex.eFlashLogNum;		
		EflashNum--;
		if(EflashNum)
		{
		   for(i=0;i<EflashNum;i++)
		   {
		       memcpy((uint8_t *)&EflashInfoT[i], (uint8_t *)&EflashInfoT[i+1], sizeof(_EFLASH_INFO_T));
		   }
		}
		
    }
    if(DataLogIsUpData == false)
    {
        return;
    }		
    switch(ret)
    {
        case 0:
        {
            if(EflashIndexWrite()==SUCCESS)
            {
                ret += 1;
                 retry_num = 0;
            }
            else
            {
                retry_num++;
                if(retry_num >= 10)
                {
                   retry_num = 0;
                   ret += 1;
                }
            }
        }
        break;
        
        case 1:
        {
            if( DatalogStoreWrite(EflashIndex.eFlashLogNum)==SUCCESS)
            {
                if((DataLogStoreRead(EflashIndex.eFlashLogNum) == SUCCESS))
                {
                    DataLogIsUpData = false;
                    ret = 0;
                    retry_num = 0;
                }
                else
                {
                    retry_num++;
                    if(retry_num >= 15)
                    {
                       retry_num = 0;
                       DataLogIsUpData = false;
                        ret = 0;
                    }
                }
            }
            else
            {
                retry_num++;
                if(retry_num >= 10)
                {
                   retry_num = 0;
                   DataLogIsUpData = false;
                    ret = 0;
                }
            }
        }
        break;
		default:
		{
		    // Debug Error
            EraseAllDatalog();
            ret = 0;
		}
        break;
    }

}

void EraseAllDatalog(void)
{
   // w25x40_flash_chip_erase();
//      w25x40_flash_page_erase(0x0000);
//        w25x40_flash_page_erase(0x1000);
//        w25x40_flash_page_erase(0x2000);
//        w25x40_flash_page_erase(0x3000);
//        w25x40_flash_page_erase(0x4000);
//        w25x40_flash_page_erase(0x5000);
//        w25x40_flash_page_erase(0x6000);
//        w25x40_flash_page_erase(0x7000);
    DataLogInit();
}

/*******************************************************************************
 ** @ function name : EflashIndexInit
 ** @ Description   : 读取ExtFlash存储数据的索引值:当储存的索引表超出4K空间
                      后，擦除4K索引表，覆盖储存
 ** @ Input param   : void
 ** @ Return Value  : false/true
*******************************************************************************/
void  EflashIndexInit(void)
{
    uint16_t checkValue;
    uint32_t readAddr;
    _EFLASH_INDEX_T tempValue;
    uint16_t i;
    uint8_t ret = false;

    for(i = 0; i < EFLASH_INDEX_NUM; i++)
    {
        readAddr = i*sizeof(_EFLASH_INDEX_T);
        w25x40_flash_read(readAddr,(uint8_t *)&tempValue,sizeof(_EFLASH_INDEX_T));
        checkValue = DataLogCheckValue((uint8_t *)&tempValue, sizeof(_EFLASH_INDEX_T) - sizeof(uint16_t));
        if(tempValue.id == EXT_FLASH_ID && tempValue.checksum == checkValue)	// Flash is actived ?
        {
            memcpy((uint8_t *)&EflashIndex, (uint8_t *)&tempValue, sizeof(_EFLASH_INDEX_T));
            ret = true;
        }
    }
    
    /* 没有读取到外部Flash的索引值:默认flash已经被被使用过,擦除首页4k数据重新储存 */
    if(ret == false)
    {
//        w25x40_flash_page_erase(0x0000);
        EflashIndex.id = EXT_FLASH_ID;
        EflashIndex.eFlashLogNum = 0;
    }
}

ErrorStatus EflashIndexWrite(void)
{
    uint32_t writeAddr;
    ErrorStatus result;
    _EFLASH_INDEX_T tempValue;
    uint16_t checkValue;
    w25x40_flash_unlock();

    writeAddr = EflashIndex.eFlashLogNum%EFLASH_INDEX_NUM;
    writeAddr = writeAddr*sizeof(_EFLASH_INDEX_T);

//    if(writeAddr == 0)
//    {
//        w25x40_flash_page_erase(0);
//    }

    result = SUCCESS;
    EflashIndex.id = EXT_FLASH_ID;
    EflashIndex.checksum = DataLogCheckValue((uint8_t *)&EflashIndex, sizeof(_EFLASH_INDEX_T) - sizeof(uint16_t));
    result = w25x40_flash_write(writeAddr,(uint8_t *)&EflashIndex,sizeof(_EFLASH_INDEX_T));

    w25x40_flash_read(writeAddr,(uint8_t *)&tempValue,sizeof(_EFLASH_INDEX_T));
    checkValue = DataLogCheckValue((uint8_t *)&tempValue, sizeof(_EFLASH_INDEX_T) - sizeof(uint16_t));
    if(tempValue.id == EXT_FLASH_ID && tempValue.checksum == checkValue
            && EflashIndex.checksum == tempValue.checksum
            && EflashIndex.eFlashLogNum == tempValue.eFlashLogNum)	// Flash is actived ?
    {
        result = SUCCESS;
    }
    else
    {
        result = ERROR;
    }


    return result;
}

/************************ (C) Blueway Electronics Co. *****END OF FILE*********/

