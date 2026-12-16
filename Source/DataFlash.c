
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "AdcConvert.h"
#include "DataFlash.h"
#include "Calib.h" 
#include "DataLog.h"
#include "Event.h"
#include "BmsCtrl.h"
#include "gotoboot.h"
#include "CanApp.h"
#include "SW_CAN_Protocol.h"

/*******************************************************************************/
#define DF_PAGE_SIZE		2048
#define DF_QR_ADDR			(0x08000000 + 120*1024)
//#define DF_SOC_ADDR     (0x08000000 + 122*1024)//在soc模块定义
#define DF_SYS_ADDR			(0x08000000 + 124*1024)
#define DF_STORE_ADDR		(0x08000000 + 126*1024)

#define DF_STORE_LEN		(sizeof(_STORE_DATA_T)+8)	//10// Must be >= sizeof(_STORE_DATA_T)
#define DF_STORE_NUM		(DF_PAGE_SIZE / DF_STORE_LEN)

#define DF_CONFIG_ID		0xA55A4E59
#define DF_CONFIG_ID_MARK	0xA55A4E00

#define DF_BOOT_WORD		0xAA55F813
#define DF_BOOT_CLEAR		0xFFFFFFFF

#define QR_CONFIG_ID		0xA55A5AA5

/*******************************************************************************/
#define MDK_YEAR	((((__DATE__[7] - '0')*10 + __DATE__[8] - '0')*10 \
						+(__DATE__[9] - '0'))*10+(__DATE__[10] - '0'))
#define MDK_MONTH	MDK_GetMonth()
#define MDK_DAY		((__DATE__[4]==' ' ? 0 : __DATE__[4]-'0')*10 \
						+(__DATE__[5] - '0'))
#define MDK_HOUR	((__TIME__[0]-'0')*10 + __TIME__[1]-'0')
#define MDK_MIN		((__TIME__[3]-'0')*10 + __TIME__[4]-'0')
#define MDK_SEC		((__TIME__[6]-'0')*10 + __TIME__[7]-'0')

#if(MUL_BAG_ENABLE == 1)
StrDataFlashAtOnceSave  DataFlashAtOnceSave;         //立即调用保存的数据
StrDataFlashPowerDownSave DataFlashPowerDownSave;    //掉电时保存的数据
#endif

//从宏定义__DATE__中获取月份
uint8_t MDK_GetMonth(void)
{
	uint8_t value;

	switch(__DATE__[2])
	{
		case 'n':
			if(__DATE__[1] == 'a')
			{
				value = 1;
			}
			else
			{
				value = 6;
			}

			break;

		case 'b':
			value = 2;
			break;

		case 'r':
			if(__DATE__[1] == 'a')
			{
				value = 3;
			}
			else
			{
				value = 4;
			}

			break;

		case 'y':
			value = 5;
			break;

		case 'l':
			value = 7;
			break;

		case 'g':
			value = 8;
			break;

		case 'p':
			value = 9;
			break;

		case 't':
			value = 10;
			break;

		case 'v':
			value = 11;
			break;

		case 'c':
			value = 12;
			break;

		default:
			value = 0;
			break;
	}

	return value;
}

/*******************************************************************************/
void DataFlashRead(uint32_t ReadAddr, uint8_t *pBuffer, uint16_t NumByteToRead)
{
	uint16_t i;

	for(i = 0; i < NumByteToRead; i++)
	{
		pBuffer[i] = (*(volatile uint8_t *)(ReadAddr + i));
	}
}

ErrorStatus DataFlashWrite(uint32_t WriteAddr, uint32_t *pBuffer, u16 NumWordToWrite)
{
	uint16_t i;
	uint8_t retryCount;
	uint8_t result;

	/* Erase */
	if((WriteAddr % DF_PAGE_SIZE) == 0)
	{
		if(FLASH_COMPL != FLASH_EraseOnePage(WriteAddr))
		{
			return ERROR;
		}
	}

	/* Program */
	for(i = 0; i < NumWordToWrite; i++)
	{
		retryCount = 0;

		do
		{
			result = FLASH_ProgramWord(WriteAddr + i * 4, pBuffer[i]);
			__NOP();
			__NOP();
			__NOP();
			__NOP();
			/* Verify */
			if(*(volatile uint32_t *)(WriteAddr + i * 4) != pBuffer[i])
			{
				result = FLASH_ERR_EV;
			}
		}
		while((result != FLASH_COMPL) && (retryCount++ < 5));

		if(result != FLASH_COMPL)
		{
			return ERROR;
		}
	}

	return SUCCESS;
}

/*******************************************************************************/
uint16_t DataFlashCheckValue(uint8_t *pBuf, uint32_t length)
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
void DataFlashSystemInit(void)
{
	SystemData.bootMark        = DF_BOOT_CLEAR;
	SystemData.UartNum        = DF_BOOT_CLEAR;

	if((SystemData.id & 0xFFFFFF00) != DF_CONFIG_ID_MARK)
	{
		CalibInfoDefault((_CALIB_INFO_T *)&SystemData.calibInfo);
	}

	SystemData.id = DF_CONFIG_ID;
//	DataFlashConfigInit();

}

/*******************************************************************************/
ErrorStatus DataFlashSystemWrite(void)
{
	uint16_t checkValue;
	ErrorStatus result;

	SystemData.id = DF_CONFIG_ID;
	checkValue = DataFlashCheckValue((uint8_t *)&SystemData, sizeof(_SYSTEM_DATA_T) - sizeof(uint16_t));
	SystemData.checksum = checkValue;

	HwDataUnlock();
	result = DataFlashWrite(DF_SYS_ADDR, (uint32_t *)&SystemData, sizeof(_SYSTEM_DATA_T)/sizeof(uint32_t));
	HwDataLock();

	return result;
}

/*******************************************************************************/
void DataFlashSystemRead(void)
{
	uint16_t checkValue;
	static u8 oneflag = 0;
#ifdef BOOTGWOTA		
  CanTxMessage TxMsgPtr;
	TxMsgPtr.StdId = 0x704U;
	TxMsgPtr.DLC = 1U;
	TxMsgPtr.IDE = CAN_ID_STD;
	TxMsgPtr.RTR     = CAN_RTRQ_DATA;
	TxMsgPtr.Data[0] = 0U;	
#endif	
	DataFlashRead(DF_SYS_ADDR, (uint8_t *)&SystemData, sizeof(_SYSTEM_DATA_T));
	checkValue = DataFlashCheckValue((uint8_t *)&SystemData, sizeof(_SYSTEM_DATA_T) - sizeof(uint16_t));
	Check_QR = checkValue;
	
	//if(checkValue != SystemData.checksum)
	if((!oneflag) || checkValue != SystemData.checksum)
	{
		if(SystemData.bootMark == FLASH_BOOT_BWUART||SystemData.bootMark == FLASH_BOOT_OTACAN
			||SystemData.bootMark == FLASH_BOOT_BWCAN ||SystemData.bootMark == EX_FLASH_BOOT_BWK)//
		{
#ifdef BOOTGWOTA			
        #ifdef EX_FLASH_OTA_FUNC
			if(SystemData.bootMark == EX_FLASH_BOOT_BWK)
	    #else
            if(SystemData.bootMark == FLASH_BOOT_BWCAN)
	    #endif            
		    {
		       CAN_TransmitMessage(SW_CAN_DEV, &TxMsgPtr); 
		    }
#endif				
			SystemData.bootMark = 0xffffffff;
			SystemData.UpgradeLen = 0xffffffff;
			SystemData.UpgradeCrc = 0xffffffff;
			SystemData.UartNum = 0xffffffff;
	    	DataFlashSystemWrite();
	        if(!BatStatus.Bit.KeyOn)
			{
			   BatStatus.Bit.KeyOn = 1;
				BmsSetShutdown(false);
				parashutdown = 0;
			   BatStatus.Bit.bootflag = 1;	
//			   EventNormal();
	        }	
		}	
		oneflag = 1;
		DataFlashSystemInit();
	}
}

/*******************************************************************************/
void DataFlashStoreInit(void)
{
	StoreData.id = DF_CONFIG_ID;
	StoreData.timeInfo.year   = (uint8_t)(MDK_YEAR - 2000);
	StoreData.timeInfo.month  = MDK_MONTH;
	StoreData.timeInfo.day    = MDK_DAY;
	StoreData.timeInfo.hour   = MDK_HOUR;
	StoreData.timeInfo.minute = MDK_MIN;
	StoreData.timeInfo.second = MDK_SEC;
    StoreData.eFlashLogNum = 0;
    StoreData.lockStateInfo.us = 0;
	StoreData.writeCount = 0;
	StoreData.checksum = 0xFFFF;
}

ErrorStatus DataFlashStoreWrite(void)
{
	uint8_t index;
	uint16_t checkValue;
	uint32_t writeAddr;
	_LONG_2_CHAR_T tempValue;
	ErrorStatus result;

	tempValue.ul = 0xFFFFFFFF;
	writeAddr = DF_STORE_ADDR;
	for(index = 0; index < DF_STORE_NUM; index++)
	{
		DataFlashRead(writeAddr, tempValue.uc, sizeof(uint32_t));
		if(tempValue.ul == 0xFFFFFFFF)		// DataFlash is Empty ?
		{
			break;
		}
		writeAddr += DF_STORE_LEN;
	}

	if( index >= DF_STORE_NUM )
	{
		index = 0;
		writeAddr = DF_STORE_ADDR;
	}

	if(writeAddr == DF_STORE_ADDR)
	{
		StoreData.writeCount += 1;
	}

	result = SUCCESS;
	StoreData.id = DF_CONFIG_ID;
	checkValue = DataFlashCheckValue((uint8_t *)&StoreData, sizeof(_STORE_DATA_T) - sizeof(uint16_t));
	if(StoreData.checksum != checkValue)
	{
		StoreData.checksum = checkValue;
		HwDataUnlock();
		result = DataFlashWrite(writeAddr, (uint32_t *)&StoreData, sizeof(_STORE_DATA_T)/sizeof(uint32_t));
		HwDataLock();
	}

	return result;
}

void DataFlashStoreRead(void)
{
	uint8_t index;
	uint8_t result;
	uint16_t checkValue;
	uint32_t readAddr;
	_STORE_DATA_T tempValue;

	/* Check the parameters */
	assert_param(sizeof(_SYSTEM_DATA_T)%sizeof(uint32_t) == 0);
	assert_param(sizeof(_STORE_DATA_T)%sizeof(uint32_t) == 0);

	result = ERROR;
	readAddr = DF_STORE_ADDR + (DF_STORE_NUM - 1) * DF_STORE_LEN;
	for(index = 0; index < DF_STORE_NUM; index++)
	{
		DataFlashRead(readAddr, (uint8_t *)&tempValue, sizeof(_STORE_DATA_T));
		if(tempValue.id != 0xFFFFFFFF)
		{
			checkValue = DataFlashCheckValue((uint8_t *)&tempValue, sizeof(_STORE_DATA_T) - sizeof(uint16_t));
			if(tempValue.id == DF_CONFIG_ID && tempValue.checksum == checkValue)	// DataFlash is actived ?
			{
				result = SUCCESS;
			}
			break;
		}
		readAddr -= DF_STORE_LEN;
	}

	if(result == SUCCESS)
	{
		memcpy((uint8_t *)&StoreData, (uint8_t *)&tempValue, sizeof(_STORE_DATA_T));
	}
	else
	{
		DataFlashStoreInit();
	}
}

//读QR
ErrorStatus DFReadQR(void)
{
	uint16_t checkValue;
	_QR_DATA_T tempValue;
	ErrorStatus result;
	
	result = ERROR;

	DataFlashRead(DF_QR_ADDR, (uint8_t *)&tempValue, sizeof(_QR_DATA_T));
	
	if(tempValue.id != 0xFFFFFFFF)
	{
		checkValue = DataFlashCheckValue((uint8_t *)&tempValue, sizeof(_QR_DATA_T) - sizeof(uint16_t));
		if(tempValue.id == QR_CONFIG_ID && tempValue.checksum == checkValue)
		{
			memcpy((uint8_t *)&QRData, (uint8_t *)&tempValue, sizeof(_QR_DATA_T));
			result = SUCCESS;
		}
	}
	return result;
}

//写QR
ErrorStatus DFWriteQR(void)
{
	uint16_t checkValue;
	ErrorStatus result;

	QRData.id = QR_CONFIG_ID;
	checkValue = DataFlashCheckValue((uint8_t *)&QRData, sizeof(_QR_DATA_T) - sizeof(uint16_t));
	QRData.checksum = checkValue;

	HwDataUnlock();
	result = DataFlashWrite(DF_QR_ADDR, (uint32_t *)&QRData, sizeof(_QR_DATA_T)/sizeof(uint32_t));
	HwDataLock();

	return result;
}

ErrorStatus DataFlashStoreErase(void)
{
	FLASH_STS result;

	HwDataUnlock();
	result = FLASH_EraseOnePage(DF_STORE_ADDR);
	HwDataLock();

	if(result != FLASH_COMPL)
	{
		return ERROR;
	}

	return SUCCESS;
}
#if 0
ErrorStatus DataFlashBootWrite(void)
{
	ErrorStatus result;

	SystemData.bootMark = DF_BOOT_WORD;
	result = DataFlashSystemWrite();

	return result;
}

void DataFlashConfigInit(void)
{
/*****************************************************************************/
/* 备注: 上位机限定保护参数 */	
	SystemData.ProtectData.chgOverVol = CHG_OVER_VOL;
	SystemData.ProtectData.chgOverVolAlarm= CHG_OVER_VOL_ALARM;
	SystemData.ProtectData.chgOverVolTime = CHG_OVER_VOL_DELAY;
    
	SystemData.ProtectData.chgOverVolRe = CHG_OVER_VOL_RE;
	SystemData.ProtectData.chgOverVolAlarmRe = CHG_OVER_VOL_ALARM_RE;
	SystemData.ProtectData.chgOverVolTimeRe = CHG_OVER_VOL_RE_DELAY;

/*****************************************************************************/
	SystemData.ProtectData.disUnderVolAlarm= DIS_UNDER_VOL_ALARM;
	SystemData.ProtectData.disUnderVol = DIS_UNDER_VOL;
	SystemData.ProtectData.disUnderVolTime = DIS_UNDER_VOL_DELAY;

	SystemData.ProtectData.disUnderVolAlarmRe= DIS_UNDER_VOL_RE;
	SystemData.ProtectData.disUnderVolRe = DIS_UNDER_VOL_RE;
	SystemData.ProtectData.disUnderVolTimeRe = DIS_RE_UV_DELAY;

	SystemData.ProtectData.disDeepUnderVol = DIS_UNDER_VOL-200;
	SystemData.ProtectData.disDeepUnderVolTime = DIS_UNDER_VOL_DELAY;
	SystemData.ProtectData.disDeepUnderVolRe = DIS_UNDER_VOL_RE;
	SystemData.ProtectData.disDeepUnderVolTimeRE = DIS_RE_UV_DELAY;

/*****************************************************************************/
	SystemData.ProtectData.chgPackOverVolAlarm= CHG_OVER_VOL_TOTAL_ALARM;
	SystemData.ProtectData.chgPackOverVol = CHG_OVER_VOL_TOTAL;
	SystemData.ProtectData.chgPackOverVolTime = CHG_OVER_VOL_TOTAL_DELAY;
    
	SystemData.ProtectData.chgPackOverVolAlarmRe= CHG_OVER_VOL_TOTAL_RE;
	SystemData.ProtectData.chgPackOverVolRe = CHG_OVER_VOL_TOTAL_RE;
	SystemData.ProtectData.chgPackOverVolTimeRe = CHG_OVER_VOL_TOTAL_RE_DELAY;
/*****************************************************************************/
	SystemData.ProtectData.disPackUnderVolAlarm= DIS_UNDER_VOL_TOTAL_ALARM;
	SystemData.ProtectData.disPackUnderVol = DIS_UNDER_VOL_TOTAL;
	SystemData.ProtectData.disPackUnderVolTime = DIS_UNDER_VOL_TOTAL_DELAY;
    
	SystemData.ProtectData.disPackUnderVolAlarmRe= DIS_UNDER_VOL_TOTAL_RE;
	SystemData.ProtectData.disPackUnderVolRe = DIS_UNDER_VOL_TOTAL_RE;
	SystemData.ProtectData.disPackUnderVolTimeRe = DIS_UNDER_VOL_TOTAL_RE_DELAY;

/*****************************************************************************/
	SystemData.ProtectData.chgOverCurAlarm= CHG_OVER_CUR_ALARM;
	SystemData.ProtectData.chgOverCur = CHG_OVER_CUR1;
	SystemData.ProtectData.chgOverCurAlarmRe= CHG_OVER_CUR_ALARM_RE;
	SystemData.ProtectData.chgOverCurTime = CHG_OVER_CUR_DELAY1;

/*****************************************************************************/	
	SystemData.ProtectData.chgOCAtouReTime = CHG_OC_ATOU_RE_TIME;
    SystemData.ProtectData.chgOCLockCnt = CHG_OC_LOCK_CNT;
	SystemData.ProtectData.prechgOCLockCnt = PRE_CHG_OC_LOCK_CNT;
	SystemData.ProtectData.DisCurReleaseCOC= CHG_OC_DCUR_RE;
	SystemData.ProtectData.chgOverVolSocRe = CHG_OV_SOC_RE;

/*****************************************************************************/	
	SystemData.ProtectData.disOverCurrent1Alarm= DIS_OVER_CUR1_ALARM;
	SystemData.ProtectData.disOverCurrent1 = DIS_OVER_CUR1;
	SystemData.ProtectData.disOverCurrent1Time = DIS_OVER_CUR1_DELAY;
	SystemData.ProtectData.disOverCurrent1AlarmRe = DIS_OVER_CUR1_ALARM_RE;

	SystemData.ProtectData.disOverCurrent2 = DIS_OVER_CUR2;
	SystemData.ProtectData.disOverCurrent2Time = DIS_OVER_CUR2_ALARM_DELAY;
/*****************************************************************************/	
	SystemData.ProtectData.disOCLockCnt = DIS_OC_LOCK_CNT;
	SystemData.ProtectData.disSCLockCnt = DIS_SHORT_LOCK_TIME;
	SystemData.ProtectData.PredisSCLockCnt = PRE_DIS_SHORT_LOCK_TIME;
    
	SystemData.ProtectData.disOCAtouReTime= DOC_ATOU_RE_TIME;
	SystemData.ProtectData.chgCurReleaseDOC= CHG_CUR_RE_DOC;

/*****************************************************************************/	
	SystemData.ProtectData.disMosFailTempHigh = NTC_MOS_FAIL_155C;
	SystemData.ProtectData.disMosFailTempLow = NTC_MOS_FAIL_N40C;
	SystemData.ProtectData.disMosFailTempTime = NTC_MOS_FAIL_DELAY;
    
	SystemData.ProtectData.disMosOverTempAlarm= NTC_MOS_HIGH_ALARM;
	SystemData.ProtectData.disMosOverTemp = NTC_MOS_HIGH;
	SystemData.ProtectData.disMosOverTempTime = NTC_MOS_OT_DELAY;
    
	SystemData.ProtectData.disMosOverTempAlarmRe= NTC_MOS_HIGH_RE;
	SystemData.ProtectData.disMosOverTempRe = NTC_MOS_HIGH_RE;
	SystemData.ProtectData.disMosOverTempTimeRe = NTC_MOS_OT_DELAY;

/*****************************************************************************/	
	SystemData.ProtectData.chgPackOverTempAlarm= NTC_CHG_HIGH_ALARM;
	SystemData.ProtectData.chgPackOverTemp = NTC_CHG_HIGH;
	SystemData.ProtectData.chgPackOverTempTime = CHG_OVER_NTC_DELAY;
    
	SystemData.ProtectData.chgPackOverTempAlarmRe= NTC_CHG_HIGH_RE;
	SystemData.ProtectData.chgPackOverTempRe = NTC_CHG_HIGH_RE;
	SystemData.ProtectData.chgPackOverTempTimeRe = CHG_OVER_NTC_RE_DELAY;
    
	SystemData.ProtectData.chgPackUnderTempAlarm= NTC_CHG_LOW_ALARM;
	SystemData.ProtectData.chgPackUnderTemp = NTC_CHG_LOW;
	SystemData.ProtectData.chgPackUnderTempTime = CHG_OVER_NTC_DELAY;
	SystemData.ProtectData.chgPackUnderTempAlarmRe= NTC_CHG_LOW_RE;
	SystemData.ProtectData.chgPackUnderTempRe = NTC_CHG_LOW_RE;
	SystemData.ProtectData.chgPackUnderTempTimeRe = CHG_OVER_NTC_RE_DELAY;
    
	SystemData.ProtectData.disPackFailTempLow = NTC_FAIL_LOW;
	SystemData.ProtectData.disPackFailTempHigh = NTC_FAIL_HIGH;
	SystemData.ProtectData.disPackFailTempTime = NTC_FAIL_DELAY;
    
	SystemData.ProtectData.disPackOverTempAlarm= NTC_DIS_HIGH_ALARM;
	SystemData.ProtectData.disPackOverTemp = NTC_DIS_HIGH;
	SystemData.ProtectData.disPackOverTempTime = DSG_OVER_NTC_DELAY;
    
	SystemData.ProtectData.disPackOverTempAlarmRe= NTC_DIS_HIGH_RE;
	SystemData.ProtectData.disPackOverTempRe = NTC_DIS_HIGH_RE;
	SystemData.ProtectData.disPackOverTempTimeRe = DSG_OVER_NTC_RE_DELAY;
    
	SystemData.ProtectData.disPackUnderTempAlarm= NTC_DIS_LOW_ALARM;
	SystemData.ProtectData.disPackUnderTemp = NTC_DIS_LOW;
	SystemData.ProtectData.disPackUnderTempTime = DSG_OVER_NTC_DELAY;
	SystemData.ProtectData.disPackUnderTempAlarmRe= NTC_DIS_LOW_RE;
	SystemData.ProtectData.disPackUnderTempRe = NTC_DIS_LOW_RE;
	SystemData.ProtectData.disPackUnderTempTimeRe = DSG_OVER_NTC_RE_DELAY;
/*****************************************************************************/	

    SystemData.ProtectData.ChgBalanceStartVol = CHG_BALANCE_VOL;
	SystemData.ProtectData.ChgBalanceEndVol = CHG_BALANCE_VOL_M;
	SystemData.ProtectData.ChgBalanceVolRe = CHG_BALANCE_VOL_W_RE;
	SystemData.ProtectData.ChgBalanceVol = CHG_BALANCE_VOL_W;
	SystemData.ProtectData.ChgBalanceTime = CHG_BALANCE_DELAY;
/*****************************************************************************/	
	SystemData.ProtectData.batValidVolMin = BAT_MIN_VALUE;
	SystemData.ProtectData.batValidVolMax = BAT_MAX_VALUE;
	SystemData.ProtectData.batValidVolTime = BAT_ERROR1_DELAY;
	
	SystemData.ProtectData.batValidStartVol = BAT_VALID_VOL;
	SystemData.ProtectData.batValidDevVol = BAT_ERROR_VALUE;
	SystemData.ProtectData.batValidDevVolTime = BAT_ERROR2_DELAY;
/*****************************************************************************/	
	
	SystemData.ProtectData.chgFullCur = CHG_FULL_CUR;
	SystemData.ProtectData.chgFullVol = CHG_FULL_VOL;
	SystemData.ProtectData.chgFullTime = CHG_FULL_VOL_DELAY;
	
	SystemData.ProtectData.chgFullVolRe = CHG_FULL_VOL_RE;
	SystemData.ProtectData.chgFullVolTimeRe = CHG_FULL_VOL_RE_DELAY;
    
/*****************************************************************************/	
    
	SystemData.ProtectData.preDisShortVol = PRE_DIS_SHORT_VOL;
	SystemData.ProtectData.preDisShortVolTime = PRE_DIS_SHORT_DELAY;
	
	
	SystemData.ProtectData.disMosFailCur = DSG_MOS_FAIL_CUR;
	SystemData.ProtectData.disMosFailCurTime = DSG_MOS_FAIL_TIME;

	SystemData.ProtectData.chgMosFailCur = CHG_MOS_ERR_CUR;
	SystemData.ProtectData.chgMosFailCurTime = CHG_MOS_FAIL_TIME;
	
}
#endif

#if (MUL_BAG_ENABLE == 1)

void BmsLogReset(void)
{
	memset((u8 *)&WarnLog, 0, sizeof(WarnLog));
}
u16 CRC16_XMODEM(u8 *pBuf, u16 length)  
{  
    u16 crc_init = 0x0000;  
    u16 crc_poly = 0x1021;  
    u8 crc_byte;
    u8 i;

    while (length--)     
    {  
        crc_byte = *pBuf++;  
        crc_init ^= (crc_byte << 8);  
        for(i = 0; i < 8; i++)  
        {  
            if(crc_init & 0x8000)  
                crc_init = (crc_init << 1) ^ crc_poly;  
            else  
                crc_init = crc_init << 1;  
        }  
    }  
    return (crc_init) ;  
} 
//log数据读取：
u8 BmsLogRead(u8 Index, u8*log)
{
	BMS_DATA_LOG Bmslog;
	
	if(Index >= MAX_WARN_LOG_NUM)		// 防止溢出, 发送临时数据
	{
		Index = MAX_WARN_LOG_NUM -1;
		Bmslog.Mark = 0;				// 设置log无效标识

		Bmslog.Crc = CRC16_XMODEM(&Bmslog.Mark, sizeof(BMS_DATA_LOG) - 2);
		memcpy(log, (u8 *)(&Bmslog.Mark), sizeof(BMS_DATA_LOG));
		return 0;
	}
	
	WarnLog.Data[Index].Crc = CRC16_XMODEM(&WarnLog.Data[Index].Mark, sizeof(BMS_DATA_LOG) - 2);
	memcpy(log, (u8 *)(&WarnLog.Data[Index].Mark), sizeof(BMS_DATA_LOG));
	
	return 0;
}
#endif

