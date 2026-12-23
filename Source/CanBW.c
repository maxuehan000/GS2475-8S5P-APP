/******************************************************************************

                  版权所有 (C), 2001-2016, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : Uart.c
  版 本 号   : 初稿
  作    者   : HuangBingQuan
  生成日期   : 2016年11月30日 星期三
  最近修改   :
  功能描述   : Uart通信
  函数列表   :
  修改历史   :
  1.日    期   : 2016年11月30日 星期三
    作    者   : HuangBingQuan
    修改内容   : 创建文件

******************************************************************************/
#include "n32l40x.h"
#include <stdio.h>
#include <string.h>
#include "SystemDefs.h"
#include "BmsCtrl.h"
#include "SleepCtrl.h"
#include <stdlib.h>
#include <string.h>
#include "CanBW.h"
//#include "user.h"
#include "dataflash.h"
#include "Key.h"
#include "SocCalc.h"
#include "BatterCheck.h"
#include "Calib.h"
#ifdef RTC_PCF85063A
#include "PCF85063A.h"
#endif
#ifdef AFE_MODEULE
#include "AfeFunctional.h"
#include "CanApp.h"
#endif


#define FLASH_CRC_READ

#define BW_PAYLOAD_LEN					6
typedef enum
{
	BW_ACK_OK = 0,
	BW_ACK_FAIL = 1,
	BW_ACK_ERR = 2,
}BW_ACK_E;

queue  BwTxQueue;
static CanRxMessage	RxMsgNow;
static CanTxMessage	TxMsgNow;
static u8 FunCode;
static u8 CmdCode;
static u8 WriteFlag;
static u8 MultiMsg;



/*****************************************************************************
 函 数 名  : BwMemset
 功能描述  : memset函数的自封装
 输入参数  : u8 *pDest
             u8 nC
             u16 nSize
 返 回 值  :
*****************************************************************************/
__attribute__((unused)) static void BwMemset(u8 *pDest, u8 nC, u16 Size)
{
    u16 i;

    for(i = 0; i < Size; i++)
    {
        *(pDest + i) = nC;
    }
}

/*****************************************************************************
 函 数 名  : ReadFlashOneByte
 功能描述  : Flash 数据读取1Byte
 输入参数  :
 返 回 值  :
*****************************************************************************/
u8 ReadFlashOneByte(u16 u16_addr)
{
    u8 Dat;

    Dat = *(u8 *)(u16_addr);
    return Dat;
}

#ifdef FLASH_CRC_READ
/*****************************************************************************
 Prototype    : Crc16Calc
 Description  : 1
 Input        : u8 *data_arr
                u8 data_len
 Output       : None
 Return Value :
 Calls        :
 Called By    :
 CRC16-X-MODEM 是CRC16 的欧版标准，其多项式为：x16 + x12 + x5 + 1简记为0x1021，
 CRC16-X-MODEM 校验算法如下：
  History        :
  1.Date         : 2019/2/16
    Author       : Geek+
    Modification : Created function

*****************************************************************************/
u16 Crc16Calc(u8 data_In, u16 PreCheckSum)
{
	u16 crc16;

	crc16 = PreCheckSum;
	crc16= (u16)((crc16>> 8) | (crc16<< 8));
	crc16^= data_In;
	crc16^= (u16)((crc16& 0xFF) >> 4);
	crc16^= (u16)((crc16<< 8) << 4);
	crc16^= (u16)(((crc16& 0xFF) << 4) << 1);

	return crc16;
}
#endif

/*****************************************************************************
 函 数 名  : CanFuncProduce
 功能描述  : Uart读写生产信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void CanFuncProduce(void)
{
	u8 i, Ack;
	
    switch(CmdCode)                                              // 指令码
    {
        // 读取软件版本号
        case COMM_VERSION:
        {
        	if ((MultiMsg==0) && (RxMsgNow.Data[2]==0))
        	{
        		TxMsgNow.Data[0] = FunCode|(0<<1);
    			memcpy((u8 *)&TxMsgNow.Data[2], SW_VERSION, BW_PAYLOAD_LEN);
    			TxMsgNow.DLC = 8;   
    			queue_push_back(BwTxQueue, &TxMsgNow);
        	}
        }
        break;

        /* 读取硬件版本号 */
		case COMM_HW_VER:
		{
			if ((MultiMsg==0) && (RxMsgNow.Data[2]==0))
        	{
        		{	/* build "0.15.xx", xx from PCB QR code last 2 digits */
            		u8 hwstr[8];
            		hwstr[0] = (u8)('0' + HARD_MAIN_VERSION);
            		hwstr[1] = '.';
            		hwstr[2] = (u8)('0' + (HARD_SUB_VERSION/10));
            		hwstr[3] = (u8)('0' + (HARD_SUB_VERSION%10));
            		hwstr[4] = '.';
            		if(QRData.QR_Code[30]>=0x30 && QRData.QR_Code[30]<=0x39 && QRData.QR_Code[31]>=0x30 && QRData.QR_Code[31]<=0x39)
            		{
            			hwstr[5] = QRData.QR_Code[30];
            			hwstr[6] = QRData.QR_Code[31];
            		}
            		else
            		{
            			hwstr[5] = '0';
            			hwstr[6] = '0';
            		}
        			TxMsgNow.Data[0] = FunCode|(0<<1);
    				memcpy((u8 *)&TxMsgNow.Data[2], hwstr, BW_PAYLOAD_LEN);
    				TxMsgNow.DLC = 8;
    				queue_push_back(BwTxQueue, &TxMsgNow);

        			TxMsgNow.Data[0] = FunCode|(1<<1);
        			TxMsgNow.Data[2] = hwstr[6];
        			TxMsgNow.DLC = 3;
        			queue_push_back(BwTxQueue, &TxMsgNow);
        		}
        	}
		}
		break ;

        //读取PCM二维码
        case COMM_TD_CODE:
        {
            if (WriteFlag == 1)
            {
            	Ack = BW_ACK_OK;
            	
                if (MultiMsg < 32/BW_PAYLOAD_LEN)
                {
                	i = RxMsgNow.DLC - 2;
                	if (i > BW_PAYLOAD_LEN)
                	{
                		i = BW_PAYLOAD_LEN;
                	}
                    memcpy((uint8_t *)QRData.QR_Code+MultiMsg*6, (u8 *)&RxMsgNow.Data[2], i);  
                }
                else if (MultiMsg == 32/BW_PAYLOAD_LEN)
                {
                	QRData.QR_Code[30] = RxMsgNow.Data[2];
                	QRData.QR_Code[31] = RxMsgNow.Data[3];
                }
                else
                {
                	Ack = BW_ACK_ERR;
                }
                if (Ack == BW_ACK_OK)
                {
                	DataFlashSystemWrite();
                    DataFlashSystemRead();
                    TxMsgNow.Data[2] = BW_ACK_OK;
                    TxMsgNow.DLC = 3;
        			queue_push_back(BwTxQueue, &TxMsgNow);
                }
            }
            else if ((MultiMsg==0) && (RxMsgNow.Data[2]==0))
        	{
        		DataFlashSystemRead();

        		for (i=0; i<32/BW_PAYLOAD_LEN; i++)
        		{        		
        			TxMsgNow.Data[0] = FunCode|(i<<1);
    				memcpy((u8 *)&TxMsgNow.Data[2], (uint8_t *)QRData.QR_Code+i*6, BW_PAYLOAD_LEN);
    				TxMsgNow.DLC = 8;   
    				queue_push_back(BwTxQueue, &TxMsgNow);
    			}
    			TxMsgNow.Data[0] = FunCode|(5<<1);
        		TxMsgNow.Data[2] = QRData.QR_Code[30];
                TxMsgNow.Data[3] = QRData.QR_Code[31];
        		TxMsgNow.DLC = 4;
        		queue_push_back(BwTxQueue, &TxMsgNow);
        	}            
        }
        break;

 #if 0       		
		//读取PACK二维码
		case COMM_SN:
		{
			if (WriteFlag == 1)
			{
				Ack = BW_ACK_OK;
				
				if (MultiMsg < 32/BW_PAYLOAD_LEN)
				{
					i = RxMsgNow.DLC - 2;
                	if (i > BW_PAYLOAD_LEN)
                	{
                		i = BW_PAYLOAD_LEN;
                	}
					memcpy(DataFlashAtOnceSave.SNCode+MultiMsg*6, (u8 *)&RxMsgNow.Data[2], i);  
				}
				else if (MultiMsg == 32/BW_PAYLOAD_LEN)
				{
					DataFlashAtOnceSave.SNCode[30] = RxMsgNow.Data[2];
					DataFlashAtOnceSave.SNCode[31] = RxMsgNow.Data[3];
				}
				else
				{
					Ack = BW_ACK_ERR;
				}
				if (Ack == BW_ACK_OK)
				{
					AtOnceSaveDataWrite();
					AtOnceSaveDataRead();
					TxMsgNow.Data[2] = BW_ACK_OK;
					TxMsgNow.DLC = 3;
					queue_push_back(BwTxQueue, &TxMsgNow);
				}
			}
			else if ((MultiMsg==0) && (RxMsgNow.Data[2]==0))
			{
				AtOnceSaveDataRead();

				for (i=0; i<32/BW_PAYLOAD_LEN; i++)
				{				
					TxMsgNow.Data[0] = FunCode|(i<<1);
					memcpy((u8 *)&TxMsgNow.Data[2], DataFlashAtOnceSave.SNCode+i*6, BW_PAYLOAD_LEN);
					TxMsgNow.DLC = 8;	
					queue_push_back(BwTxQueue, &TxMsgNow);
				}
				TxMsgNow.Data[0] = FunCode|(5<<1);
				TxMsgNow.Data[2] = DataFlashAtOnceSave.SNCode[30];
				TxMsgNow.Data[3] = DataFlashAtOnceSave.SNCode[31];
				TxMsgNow.DLC = 4;
				queue_push_back(BwTxQueue, &TxMsgNow);
			}			 
		}
		break;
#endif
        default:
            break;
    }
}

/*****************************************************************************
 函 数 名  : CanFuncVoltage
 功能描述  : Uart读取电压信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void CanFuncVoltage(void)
{
    u8 i;
//    u16 temp;

    switch(CmdCode)
    {
        // 读取总电芯电压值
      	case COMM_TOTAL_VOL:
        {            
#include "n32l40x.h"                    // Device header
            TxMsgNow.Data[2] = (u8)(BmsData.BatteryVoltage>>24);
            TxMsgNow.Data[3] = (u8)(BmsData.BatteryVoltage>>16);
            TxMsgNow.Data[4] = (u8)(BmsData.BatteryVoltage>>8);
            TxMsgNow.Data[5] = (u8)BmsData.BatteryVoltage;
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;
#if 0
        // 读取单节电芯电压值
        case COMM_SINGLE_VOL:
        {
            i = UartBuf[6];                                         // 待查询单节电芯Number
            UartBuf[5] = 2;                                         // 数据长度 2个
            UartBuf[6] = (u8)(BatData.Bat[i - 1].Vol >> 8);         // 数据1# 单节电芯电压高位
            UartBuf[7] = (u8)BatData.Bat[i - 1].Vol;                // 数据2# 单节电芯电压低位
        }
        break;
#endif

        // 读取全部各节电芯电压值
        case COMM_ALL_VOL:
        {
			// 计算所需 CAN 帧数（向上取整）
			uint8_t frame_cnt = (CELL_NUM*2 + BW_PAYLOAD_LEN - 1) / BW_PAYLOAD_LEN;

            for (i=0; i<frame_cnt; i++)
    		{ 
				// 当前帧起始电芯索引
    			uint8_t base = i * 3;
				 // 当前帧实际电芯个数（最后一帧可能不足 3 个）
    			uint8_t cnt = (CELL_NUM - base) > 3 ? 3 : (CELL_NUM - base);

    			TxMsgNow.Data[0] = FunCode|(i<<1);
				// 填充第 1 个电芯（必定存在）
				TxMsgNow.Data[2] = (u8)(BmsData.CellVoltage[base] >> 8);
                TxMsgNow.Data[3] = (u8)BmsData.CellVoltage[base];    
				// 填充第 2 个电芯（如果存在）
				if(cnt > 1)   
				{
					TxMsgNow.Data[4] = (u8)(BmsData.CellVoltage[base+1] >> 8);
					TxMsgNow.Data[5] = (u8)BmsData.CellVoltage[base+1];       
				}
				// 填充第 3 个电芯（如果存在）
				if(cnt > 2)
				{
					TxMsgNow.Data[6] = (u8)(BmsData.CellVoltage[base+2] >> 8);
					TxMsgNow.Data[7] = (u8)BmsData.CellVoltage[base+2];       
				}
				TxMsgNow.DLC = 2+cnt*2;   
				queue_push_back(BwTxQueue, &TxMsgNow);
			}
        }
        break;

        // 读取充电器电压值
        case COMM_CHG_VOL:
        {            
            TxMsgNow.Data[2] = (u8)(BmsData.ChargerVoltage>>24);
            TxMsgNow.Data[3] = (u8)(BmsData.ChargerVoltage>>16);
            TxMsgNow.Data[4] = (u8)(BmsData.ChargerVoltage>>8);
            TxMsgNow.Data[5] = (u8)BmsData.ChargerVoltage;
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

	#ifdef MCU_VDD_CHECK
        case COMM_VDD_VOL:
		{
			temp = BatReadVref2Vdd();
            UartBuf[5] = 2;                                         // 数据长度 2个
            UartBuf[6] = (u8)(temp>>8);                                         //
            UartBuf[7] = (u8)(temp>>0);                                         //
        }
        break;
    #endif    
        default:
            break;
    }
}

/*****************************************************************************
 函 数 名  : CanFuncCurrent
 功能描述  : Uart读取电流信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void CanFuncCurrent(void)
{
    switch(CmdCode)
    {
        // 读取充电电流值
        case COMM_CHG_CUR:
        {       
            TxMsgNow.Data[2] = (u8)(BmsData.ChargeCurrent>>24);
            TxMsgNow.Data[3] = (u8)(BmsData.ChargeCurrent>>16);
            TxMsgNow.Data[4] = (u8)(BmsData.ChargeCurrent>>8);
            TxMsgNow.Data[5] = (u8)BmsData.ChargeCurrent;
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        // 读取放电的电流值
        case COMM_DISCHG_CUR1:
        {            
            TxMsgNow.Data[2] = (u8)(BmsData.DisChargeCurrent>>24);
            TxMsgNow.Data[3] = (u8)(BmsData.DisChargeCurrent>>16);
            TxMsgNow.Data[4] = (u8)(BmsData.DisChargeCurrent>>8);
            TxMsgNow.Data[5] = (u8)BmsData.DisChargeCurrent;
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

	#ifdef AFE_MODEULE
        case COMM_AFE_BIAS:
        {            
            TxMsgNow.Data[2] = (u8)(SystemData.calibInfo.ZeroCurBias>>24);
            TxMsgNow.Data[3] = (u8)(SystemData.calibInfo.ZeroCurBias>>16);
            TxMsgNow.Data[4] = (u8)(SystemData.calibInfo.ZeroCurBias>>8);
            TxMsgNow.Data[5] = (u8)SystemData.calibInfo.ZeroCurBias;
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;
	#endif
	
        default:
            break;
    }
}

#if 0
#define TABLE_MAX		6

/* NTC阻值转化为AD值，须调整对应AD分辨率及分压阻值 */
#define NTC_AD(R)		(u16)((u32)R*(u32)ADBIT/(u32)(R+4700))

/* K氏温度表，单位0.1K，摄氏温度 T = TempK - 2731。分别对应80、60、40、20、0、-20℃的K氏温度 */
const u16 TempKTable[TABLE_MAX] = 
{
	(80*10 + 2731),	(60*10 + 2731),	(40*10 + 2731),	(20*10 + 2731),	(0*10 + 2731),	(-20*10 + 2731),
};

/* NTC对应阻值表，输入不同温度点下对应的阻值。分别对应80、60、40、20、0、-20℃的NTC阻值 */
const u16 AdcNtcTable[TABLE_MAX] = 
{
	NTC_AD(1251),	NTC_AD(2477),	NTC_AD(5310),	NTC_AD(12499),	NTC_AD(31813),	NTC_AD(92983),
};
/*****************************************************************************
 函 数 名  : AdcNtcToTempK
 功能描述  : NTC温度换算函数，查表法
 输入参数  : 
 			u16 AdcNtc: NTC的AD值 
 返 回 值  : 
 			u16，K氏温度返回值，0.1K
*****************************************************************************/
u16 AdcNtcToTempK(u16 AdcNtc)
{
	u8 i;
	u16 ad_diff, temp_dif, temp_k;

	if (AdcNtc <= AdcNtcTable[0])
		temp_k = TempKTable[0];	
	else
	{
		for (i = 1; i < TABLE_MAX; i++)
		{
			if(AdcNtc <= AdcNtcTable[i])
				break;
		}

		if (i == TABLE_MAX)
			temp_k = TempKTable[TABLE_MAX-1];
		else
		{
			ad_diff = AdcNtc - AdcNtcTable[i-1];
			temp_dif = (u16)((u32)ad_diff*(u32)(TempKTable[i-1] - TempKTable[i])/(u32)(AdcNtcTable[i] - AdcNtcTable[i-1]));
			temp_k = (TempKTable[i-1] - temp_dif);
		}
	}
	return temp_k;
}
#endif

/*****************************************************************************
 函 数 名  : CanFuncNtc
 功能描述  : Uart读取NTC信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void CanFuncNtc(void)
{
    switch(CmdCode)
    {
        // 读取PCM温度值
    #if 0
        case COMM_PCM_NTC:
        {
            UartBuf[5] = 2;                                         // 数据长度 2个
            UartBuf[6] = (u8)(NtcAvg >> 8);                         // 数据1# PCM温度值高位
            UartBuf[7] = (u8)NtcAvg;                                // 数据2# PCM温度值低位
        }
        break;
	#endif
	
		case COMM_PCM_NTC_K:
		{            
            TxMsgNow.Data[2] = (u8)(BmsData.PackNtcK[0]/10-(273-50));
            TxMsgNow.Data[3] = (u8)(BmsData.PackNtcK[1]/10-(273-50));
            TxMsgNow.Data[4] = (u8)(BmsData.PackNtcK[2]/10-(273-50));
            TxMsgNow.Data[5] = (u8)(BmsData.PackNtcK[3]/10-(273-50));
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
		break;

		case COMM_MOS_NTC_K:
		{            
            TxMsgNow.Data[2] = (u8)(BmsData.MosNtcK[0]/10-(273-50));
            TxMsgNow.Data[3] = (u8)(BmsData.MosNtcK[1]/10-(273-50));
            TxMsgNow.DLC = 4;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
		break;

		case COMM_PRE_NTC_K:
		{            
            TxMsgNow.Data[2] = (u8)(BmsData.PreRNtcK/10-(273-50));
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
		break;

        default:
            break;
    }
}

/*****************************************************************************
 函 数 名  : CanFuncStatus
 功能描述  : Uart读取状态信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void CanFuncStatus(void)
{
//	u16 Data16;
    switch(CmdCode)
    {
        // 读取系统当前的状态信息
        case COMM_STATUS:
        {
            TxMsgNow.Data[2] = BatStatus.Byte.B0Chg;
            TxMsgNow.Data[3] = BatStatus.Byte.B1Dis;
            TxMsgNow.Data[4] = BatStatus.Byte.B2SysErr;
            TxMsgNow.Data[5] = BatStatus.Byte.B3MosSta;
            TxMsgNow.Data[6] = BatStatus.Byte.B4Ext2;
            TxMsgNow.Data[7] = BatStatus.Byte.B5Ext2;
            TxMsgNow.DLC = 8;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        // 读取BMS额定容量
        case COMM_SET_CAP:
        {
            TxMsgNow.Data[2] = (u8)(SocDataStore.ActualCap >> 24);
            TxMsgNow.Data[3] = (u8)(SocDataStore.ActualCap >> 16);					
            TxMsgNow.Data[4] = (u8)(SocDataStore.ActualCap >> 8);
            TxMsgNow.Data[5] = (u8)SocDataStore.ActualCap;
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        /* 读取BMS剩余容量 */
        case COMM_NOW_CAP:
        {
            TxMsgNow.Data[2] = (u8)(SocDataStore.RemainCap >> 24);
            TxMsgNow.Data[3] = (u8)(SocDataStore.RemainCap >> 16);					
            TxMsgNow.Data[4] = (u8)(SocDataStore.RemainCap >> 8);
            TxMsgNow.Data[5] = (u8)SocDataStore.RemainCap;
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        /* 读取总放电次数 */
        case COMM_DIS_CNT:
        {
            TxMsgNow.Data[2] = (u8)(SocDataStore.BattCycleCnt >> 24);
            TxMsgNow.Data[3] = (u8)(SocDataStore.BattCycleCnt >> 16);					
            TxMsgNow.Data[4] = (u8)(SocDataStore.BattCycleCnt >> 8);
            TxMsgNow.Data[5] = (u8)SocDataStore.BattCycleCnt;
            TxMsgNow.DLC = 6;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        /* 读取SOC */
        case COMM_RATE_SOC:
        {
            TxMsgNow.Data[2] = (u8)(SocAhCnt.SocDis>>8);
					  TxMsgNow.Data[3] = (u8)SocAhCnt.SocDis;
            TxMsgNow.DLC = 4;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;
#if 0
        /* 读取按键状态 */
        case COMM_KEY_PRESS:
        {
            TxMsgNow.Data[2] = BatStatus.Bits.RtcFail;		// RTC state
            TxMsgNow.Data[2] <<= 1;
            TxMsgNow.Data[2] |= BatStatus.Bits.ExFLFail;	// Flash state
            TxMsgNow.Data[2] <<= 1;
            TxMsgNow.Data[2] |= CHG_IN();		// CHI state
            TxMsgNow.Data[2] <<= 1;
            TxMsgNow.Data[2] |= KEY_LED_PRESS();
            TxMsgNow.Data[2] <<= 1;
            TxMsgNow.Data[2] |= DET_IN();
            TxMsgNow.Data[2] <<= 1;
            TxMsgNow.Data[2] |= VLOCK_IN();
            TxMsgNow.Data[2] <<= 1;
            TxMsgNow.Data[2] |= BatStatus.Bits.UsbFail;
            TxMsgNow.Data[3] = TYPEC_SDA_LEVEL();
            TxMsgNow.Data[3] <<= 1;
            TxMsgNow.Data[3] |= TYPEC_SCL_LEVEL();
            TxMsgNow.DLC = 4;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        /* 读取总放电次数 */
        case COMM_TYPEC_INFO:
        {
            TxMsgNow.Data[2] = USBGetVersion();
            Data16 = USBGetTemper();
            TxMsgNow.Data[3] = (u8)(Data16>>8);
            TxMsgNow.Data[4] = (u8)(Data16>>0);
            Data16 = USBGetCurrent();
            TxMsgNow.Data[5] = (u8)(Data16>>8);
            TxMsgNow.Data[6] = (u8)(Data16>>0);
            TxMsgNow.Data[7] = BatStatus.Bits.UsbFail;
            TxMsgNow.Data[7] <<= 1;
            TxMsgNow.Data[7] |= BatStatus.Bits.UsbOT;
            TxMsgNow.Data[7] <<= 1;
            TxMsgNow.Data[7] |= BatStatus.Bits.DsgUsb;
            TxMsgNow.DLC = 8;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;
#endif
        default:
            break;
    }
}

/*****************************************************************************
 函 数 名  : CanFuncCtrl
 功能描述  : Uart读取控制信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void CanFuncCtrl(void)
{
    switch(CmdCode)
    {
        // 开充电MOS(预充MOS)
        case COMM_CHG_MOS_ON:
        {
            if (BmsIsFactoryTest())
            {
                AfeSetMosfet(ON_CHG);
                TxMsgNow.Data[2] = BW_ACK_OK;
            }
            else
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;
            }
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        // 关充电MOS(预充MOS)
        case COMM_CHG_MOS_OFF:
        {
            if (BmsIsFactoryTest())
            {
                AfeSetMosfet(OFF_CHG);
                TxMsgNow.Data[2] = BW_ACK_OK;
            }
            else
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;
            }
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        // 开放电MOS(预放MOS)
        case COMM_DIS_MOS_ON:
        {
            if (BmsIsFactoryTest())
            {
                AfeSetMosfet(ON_DSG);
                TxMsgNow.Data[2] = BW_ACK_OK;
            }
            else
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;
            }
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        // 关放电MOS(预放MOS)
        case COMM_DISD_MOS_OFF:
        {
            if (BmsIsFactoryTest())
            {
                AfeSetMosfet(OFF_DSG);
                TxMsgNow.Data[2] = BW_ACK_OK;
            }
            else
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;
            }
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        // 充电均衡控制: Data[2]=均衡通道bit掩码, Data[3]=1开/0关
        case COMM_SET_BLANCE:
        {
            if (BmsIsFactoryTest())
            {
                if (RxMsgNow.Data[3] == 0x01)
                {
                    kc61304h_cb_set((uint16_t)RxMsgNow.Data[2]);
                    kc61304h_swcb_enable();
                }
                else
                {
                    kc61304h_cb_set(0);
                    kc61304h_swcb_disable();
                }
                TxMsgNow.Data[2] = BW_ACK_OK;
            }
            else
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;
            }
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        // 强制进入生产测试模式
        case COMM_SET_TEST_MODE:
        {
        	if ((RxMsgNow.Data[2]==0xA5) && (RxMsgNow.Data[3]==0x5A))
        	{
        		BmsSetFactoryTest(true);
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else if ((RxMsgNow.Data[2]==0xA6) && (RxMsgNow.Data[3]==0x6A))
        	{
        		BmsSetFactoryTest(false);
                Bat_DetId_ByCAN = 0;
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
            else if ((RxMsgNow.Data[2]==0xA7) && (RxMsgNow.Data[3]==0x7A))
        	{
                Bat_DetId_ByCAN = 1;
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
//            else if ((RxMsgNow.Data[2]==0xA8) && (RxMsgNow.Data[3]==0x8A))
//        	{
//                Bat_DetId_ByCAN = 2;
//        		TxMsgNow.Data[2] = BW_ACK_OK;
//        	}
        	else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);            
        }
        break;

        // 控制系统恢复出厂设置
        case COMM_RESET_FACTORY:
        {
            if ((RxMsgNow.Data[2]==0xA4) && (RxMsgNow.Data[3]==0x4A))
        	{
						ErrorStatus status;

						status = ERROR;
						//if(BmsIsFactoryTest())
						{
							status = DataFlashStoreErase();
							DataFlashStoreInit();
							status |=DataFlashStoreWrite();
							SOC_DataReset();
							SOC_Init();
//							DataFlashConfigInit();
							status |= DataFlashSystemWrite();
			      }
            	
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        case COMM_CLEAR_STATUS:
        {
            if ((RxMsgNow.Data[2]==0xA3) && (RxMsgNow.Data[3]==0x3A))
        	{
						BatStatus.Byte.B0Chg = 0;
						BatStatus.Byte.B1Dis = 0;
						BatStatus.Byte.B2SysErr = 0;
						BatStatus.Byte.B3MosSta = 0;
						BatStatus.Byte.B4Ext2 = 0;
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        case COMM_RESET_SOC:
        {       	
        	if ((RxMsgNow.Data[2]==0xA2) && (RxMsgNow.Data[3]==0x2A))
        	{
        		SOC_Init();//SocOcvReset = 1;
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

	#ifdef AFE_MODEULE
        case COMM_AFEBIAS_RESET:
        {        	
            if ((RxMsgNow.Data[2]==0xA1) && (RxMsgNow.Data[3]==0x1A))
        	{
        		SystemData.calibInfo.ZeroCurBias = 0;
        		SystemData.calibInfo.DisCur = 0;
        		DataFlashSystemWrite();
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;
	#endif
	
        case COMM_SET_RESET:
        {
        	if ((RxMsgNow.Data[2]==0xA0) && (RxMsgNow.Data[3]==0x0A))
        	{
        		HwMcuReset();
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        // 控制系统关机
        case COMM_SET_POWER_OFF:
        {
        /*    if(BatStatus.Bits.ChgPlugin)                        // 充电器在时不执行关机
            {
                break;
            }	*/

            if ((RxMsgNow.Data[2]==0xB0) && (RxMsgNow.Data[3]==0x0B))
        	{
        		BmsSetShutdown(true);
						parashutdown = 1;
						MainCtrl_SD = 0x5A;
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;
#if 0
        // 控制LED全亮
        case COMM_SET_LED_ON:
        {
        	if (BmsIsFactoryTest())
        	{
	            LedTestSet = RxMsgNow.Data[2];
	            LedTestSet <<= 8;
	            LedTestSet |= RxMsgNow.Data[3];
	            TxMsgNow.Data[2] = BW_ACK_OK;
	        }
	        else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        case COMM_ENTER_SLEEP:
        {
            SleepStateSet(true);		// 延迟100ms进入休眠
        }
        break;

        case COMM_DCCHG_SET:
        {
        	if ((RxMsgNow.Data[2]==0xC1) && (RxMsgNow.Data[3]==0x1C))
        	{
        		if (!IS_DC_CHG_ACTIVED())
        		{
        			DC_CHG_ENABLE();
        			PowerDownSaveDataWrite();
        		}        		
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else if ((RxMsgNow.Data[2]==0xC0) && (RxMsgNow.Data[3]==0x0C))
        	{
        		DC_CHG_DISABLE();
        		TxMsgNow.Data[2] = BW_ACK_OK;
        	}
        	else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        case COMM_ACTIVE_DATE:
        {
        	if (BmsIsFactoryTest())
        	{
	            BMS_ACTIVE_TIME = RxMsgNow.Data[2];
	            BMS_ACTIVE_TIME <<= 8;
	            BMS_ACTIVE_TIME |= RxMsgNow.Data[3];
	            TxMsgNow.Data[2] = BW_ACK_OK;
	        }
	        else
        	{
        		TxMsgNow.Data[2] = BW_ACK_FAIL;
        	}
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        case COMM_SET_BLANCE:
		{
			if (BmsIsFactoryTest())
			{			
				FactoryBalanceSelect = 0;
				FactoryBalanceEnable = 0;
			}
			else
			{
			}
		}
		break;
#endif
#if 0
        // 查询Flash地址[Start_Addr -> End_Addr]内容对应的CheckSum(CRC16-X-MODEM)
        // 示例：[F1 08 01 61 5A 04 00 20 00 B0 98 F2]  ==> Start_Addr:0x0020  End_Addr:0x00B0
        // 即：读取0x0020~0x00AF地址之间Flash数据的CheckSum(CRC16-X-MODEM)
        case COMM_READ_FLASH_CRC:                                   // 0x5A
        {
            u8 Temp_H, Temp_L, FlashReadData;
            u16 ReadAddr, StartAddr, EndAddr;
            u16 CrcCheckSum = 0;                                    // CRC16-X-MODEM

            Temp_H = RxMsgNow.Data[2];
            Temp_L = RxMsgNow.Data[3];
            StartAddr = BYTES_TO_INT(Temp_H, Temp_L);

            Temp_H = RxMsgNow.Data[4];
            Temp_L = RxMsgNow.Data[5];
            EndAddr = BYTES_TO_INT(Temp_H, Temp_L);

            for(ReadAddr = StartAddr; ReadAddr < EndAddr; ReadAddr++)
            {
                HwClrWdt();
                FlashReadData = ReadFlashOneByte(ReadAddr);
                CrcCheckSum = Crc16Calc(FlashReadData, CrcCheckSum);
            }

            TxMsgNow.Data[2] = (u8)(CrcCheckSum>> 8);
            TxMsgNow.Data[3] = (u8)CrcCheckSum;
            TxMsgNow.DLC = 4;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;
#endif

        default:
            break;
    }
}

/*****************************************************************************
 函 数 名  : CanFuncCalib(u8 RW_Flag)
 功能描述  : Uart读取/写入校准信息类指令
 输入参数  : 
 返 回 值  :
*****************************************************************************/
void CanFuncCalib(void)
{
//    u8 i;
//	u16 Temp_K;
//  u32 Temp_Cur;
	_RTC_TIME_T CalibTime;

    switch(CmdCode)
    {
        case COMM_CALIB_TOTAL_VOL:
        {
            uint8_t ret = 0;
            ret = CalibTotalVol((u8 *)(&RxMsgNow.Data[2]));
            if (ret == 1)
            {
                ret = DataFlashSystemWrite();
                if (ERROR == ret)
                {
                    TxMsgNow.Data[2] = BW_ACK_FAIL;
                }
                else
                {
                    TxMsgNow.Data[2] = BW_ACK_OK;
                }
            }
            else
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;
            }
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

    #ifndef AFE_MODEULE
        case COMM_CALIB_CELL_VOL:
        {        	
            UartBuf[6] = CalibBat(); 				// 校准成功/失败Flag 1：校准成功，0：校准失败    	
            UartBuf[6] &= CalibInit();
        #ifdef MCU_VDD_CHECK
            if (UartBuf[6] == 1)					// 电压校准成功则执行VDD校准
            {            
            	BatVddCalib();            
        		UartBuf[6] &= BatVddVerify();        	
            }
        #endif
            
            UartBuf[5] = 1;
        }
        break;
	#endif
	
        case COMM_CALIB_CHG_CURRENT:
        {
					 uint8_t ret = 0;
        	//CalibChgCur((u8 *)(&RxMsgNow.Data[2]));
					 SystemData.calibInfo.ChgCur= (u16)((u32)RxMsgNow.Data[2]*SystemData.calibInfo.ChgCur/BmsData.ChargeCurrent);			// ??????1000??
            /* ?????:??????? */
           SystemData.calibInfo.DisCur= SystemData.calibInfo.ChgCur;

           TxMsgNow.Data[2] = BW_ACK_OK;                 
            
					  if(SystemData.calibInfo.ChgCur > 11000 || SystemData.calibInfo.ChgCur < 9000)			//
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;								//
            }
            else
            {
                ret = DataFlashSystemWrite();
            }
            if(ERROR == ret)
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;										//
            }          
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);  
        }
        break;

        case COMM_CALIB_DIS_CURRENT:
        {
					 uint8_t ret = 0;
            SystemData.calibInfo.DisCur = (u16)((u32)RxMsgNow.Data[2]*SystemData.calibInfo.DisCur/BmsData.DisChargeCurrent);			// ??????1000??

            /* ?????:??????? */
            SystemData.calibInfo.ChgCur= SystemData.calibInfo.DisCur;

           TxMsgNow.Data[2] = BW_ACK_OK;                 
            
					if(SystemData.calibInfo.DisCur > 11000 || SystemData.calibInfo.DisCur < 9000)			// ??1.1??0.9?
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;									//
            }
            else
            {
                ret = DataFlashSystemWrite();
            }
            if(ERROR == ret)
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;										//
            }
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);        
        }
        break;

        case COMM_CALIB_ZERO_CURRENT:
        {
						uint8_t ret = true;
						uint16_t current = RxMsgNow.Data[2];
						current = current << 8;
						current += RxMsgNow.Data[3];
                
                /* ????????????? */
						if(current == 0)
						{
								TxMsgNow.Data[2] = BW_ACK_OK; 	//
								
							  ret = CalibZeroCurrent((_CALIB_INFO_T *)&SystemData.calibInfo);
								if(true == ret)
								{
									 ret = DataFlashSystemWrite();
										if(ERROR == ret)
										{
												TxMsgNow.Data[2] = BW_ACK_FAIL;	
										}
								}
								else
								{
										TxMsgNow.Data[2] = BW_ACK_FAIL;	
								}
						}
						else
						{
								TxMsgNow.Data[2] = BW_ACK_FAIL;	
						}					

            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        case COMM_CALIB_CHARGER_VOL:
        {
        //	CalibChargerVol((u8 *)(&UartBuf[6]));
        }
        break;

        case COMM_CALIB_VPACK_VOL:
        {
            uint8_t ret = 0;
            ret = CalibPackVol((u8 *)(&RxMsgNow.Data[2]));
            if (ret == 1)
            {
                ret = DataFlashSystemWrite();
                if (ERROR == ret)
                {
                    TxMsgNow.Data[2] = BW_ACK_FAIL;
                }
                else
                {
                    TxMsgNow.Data[2] = BW_ACK_OK;
                }
            }
            else
            {
                TxMsgNow.Data[2] = BW_ACK_FAIL;
            }
            TxMsgNow.DLC = 3;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

	#ifndef AFE_MODEULE
        case COMM_K_CELL_VOL:                                       // No Use
        {
            if(RW_Flag == 0)                                        // 读/写操作:  '0'-写 '1'-读
            {
                for(i = 0; i < CELL_NUM; i++)
                {
                    DataFlashAtOnceSave.BAT_K[i] = ((UartBuf[6 + i * 2] << 8) | UartBuf[7 + i * 2]);
                }

                AtOnceSaveDataWrite();
            }

            AtOnceSaveDataRead();
            UartBuf[5] = 2 * CELL_NUM;

            for(i = 0; i < CELL_NUM; i++)
            {
                UartBuf[6 + i * 2] = (u8)(DataFlashAtOnceSave.BAT_K[i] >> 8);
                UartBuf[7 + i * 2] = (u8)(DataFlashAtOnceSave.BAT_K[i] & 0x00FF);

            }
        }
        break;
    #endif

        case COMM_K_CHG_CURRENT:                                    // No Use
        {
            TxMsgNow.Data[2] = (u8)(SystemData.calibInfo.ChgCur>> 8);
            TxMsgNow.Data[3] = (u8)SystemData.calibInfo.ChgCur;
            TxMsgNow.DLC = 4;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;

        case COMM_K_DIS_CURRENT:                                    // No Use
        {
            TxMsgNow.Data[2] = (u8)(SystemData.calibInfo.DisCur>> 8);
            TxMsgNow.Data[3] = (u8)SystemData.calibInfo.DisCur;
            TxMsgNow.DLC = 4;
            queue_push_back(BwTxQueue, &TxMsgNow);
        }
        break;
#ifdef RTC_PCF85063A
     	case COMM_CALIB_RTC:
        {
        	if (WriteFlag == 1)
        	{
	        	TxMsgNow.Data[2] = BW_ACK_FAIL;
	            if ((RxMsgNow.Data[2]>23) && (RxMsgNow.Data[2]<43))
	            {
	            	CalibTime.year = RxMsgNow.Data[2];
	            	CalibTime.month = RxMsgNow.Data[3];
	            	CalibTime.day = RxMsgNow.Data[4];
	            	CalibTime.hour = RxMsgNow.Data[5];
	            	CalibTime.minute = RxMsgNow.Data[6];
	            	CalibTime.second = RxMsgNow.Data[7];
	            	
	            	RtcSetTime(CalibTime);
	            	{
	            		TxMsgNow.Data[2] = BW_ACK_OK;
	            	}
	            }
	            TxMsgNow.DLC = 3;
	        }
	        else
	        {
						RtcGetTime();
	        	TxMsgNow.Data[2] = CalibTime.year;
	        	TxMsgNow.Data[3] = CalibTime.month;
	        	TxMsgNow.Data[4] = CalibTime.day;
	        	TxMsgNow.Data[5] = CalibTime.hour;
	        	TxMsgNow.Data[6] = CalibTime.minute;
	        	TxMsgNow.Data[7] = CalibTime.second;
	        	TxMsgNow.DLC = 8;
	        }
            queue_push_back(BwTxQueue, &TxMsgNow);        
        }
        break;
 #endif       
	#ifdef MCU_VDD_CHECK
        case COMM_CALIB_PCB_VDD:  
		{
			if(RW_Flag == 0)
			{
	 			BatVddCalib();
	        	UartBuf[6] = BatVddVerify();
	            UartBuf[5] = 1;
	        }
	        else
	        {
	        	UartBuf[5] = 4;
	        	UartBuf[6] = (u8)(VDD_CALIB_DATA>>8);
	        	UartBuf[7] = (u8)(VDD_CALIB_DATA>>0);
	        	UartBuf[8] = (u8)(VDD_VERIFY_DATA>>8);
	        	UartBuf[9] = (u8)(VDD_VERIFY_DATA>>0);
	        }
		}
		break;
	#endif
	
        default:
            break;
    }
}

/*****************************************************************************
 函 数 名  : CanFuncSetting
 功能描述  : Uart读取配置信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void CanFuncSetting(void)
{
    switch(CmdCode)
    {

        default:
            break;
    }
}

#if 0
typedef struct
{
	u8 Qr;
	u8 SoftVer;
	u8 HardVer;
	u8 Vol;
	u8 DisCur;
	u8 ChgCur;
	u8 Ntc;
	u8 Status;
	u16 All;
}GENERAL_INFO_LEN_T;

GENERAL_INFO_LEN_T AteGeneralInfoLenth;


void UartAteGeneral_Len()
{	
//	u8 i = 0;
	AteGeneralInfoLenth.Qr = 32;	
	AteGeneralInfoLenth.SoftVer = sizeof(SW_VERSION);	
	AteGeneralInfoLenth.HardVer = sizeof(HW_VERSION);	
	AteGeneralInfoLenth.Vol = 8+2*CELL_NUM;			// PackVol/10,ChargerVol/10,CellVol	
	AteGeneralInfoLenth.DisCur = 2;					// DisMotor1CurAvg/10	
	AteGeneralInfoLenth.ChgCur = 2+4;					// ChgCurAvg/10	
	AteGeneralInfoLenth.Ntc = 8;						// CELL_NTC
	AteGeneralInfoLenth.Status = 6+6+5;					// BatStatus,AFEStatus,KEYStatus,
	
	AteGeneralInfoLenth.All = 8;
	AteGeneralInfoLenth.All += AteGeneralInfoLenth.Qr;
	AteGeneralInfoLenth.All += AteGeneralInfoLenth.SoftVer;
	AteGeneralInfoLenth.All += AteGeneralInfoLenth.HardVer;
	AteGeneralInfoLenth.All += AteGeneralInfoLenth.Vol;
	AteGeneralInfoLenth.All += AteGeneralInfoLenth.DisCur;
	AteGeneralInfoLenth.All += AteGeneralInfoLenth.ChgCur;
	AteGeneralInfoLenth.All += AteGeneralInfoLenth.Ntc;
	AteGeneralInfoLenth.All += AteGeneralInfoLenth.Status;
}

void FuncATE(u8 rwFlag)
{
	u8 i = 0;
	u8 j = 0;

	#define ATE_FORCE_CTRL_DELAY		500
	switch (UartBuf[4])
	{
		// 写入MOS,LED控制
		case COMM_ATE_MOS_LED_CTRL:
		{
			UartBuf[5] = 1;											// 数据长度 1个
			
			if (BmsIsFactoryTest())
			{
				// 测试模式下,临时控制MOS持续5S,5S后解除强制控制
				// UartBuf[6]=放电MOS控制; =1为开启 =0为关闭
				// UartBuf[7]=充电MOS控制; =1为开启 =0为关闭
				// UartBuf[8]、UartBuf[9]=LED控制
				if (UartBuf[6] & 0x01)
				{
					OCD_TRIG_ON();
				}
				else
				{
					OCD_TRIG_OFF();
				}
				if (UartBuf[6] & 0x02)
				{
					RST_SHUT_ON();
				}
				else
				{
					RST_SHUT_OFF();
				}
				if (UartBuf[6] & 0x04)
				{
					DIS_MOS_ON();
				}
				else
				{
					DIS_MOS_OFF();
				}
				if (UartBuf[6] & 0x08)
				{
					FUSE_ON();
				}
				else
				{
					FUSE_OFF();
				}

				if (UartBuf[7] & 0x01)
				{
					CHG_MOS_ON();
				}
				else
				{
					CHG_MOS_OFF();
				}
				if (UartBuf[8] & 0x01)
				{
					LED_GREEN_ON();
				}
				else
				{
					LED_GREEN_OFF();
				}
				if (UartBuf[8] & 0x02)
				{
					TEST_ON();
				}
				else
				{
					TEST_OFF();
				}
				if (BatStatus.Strc.DisM1OC || BatStatus.Strc.DisSC)
				{
			///		Bq76942_SCDL_Recover();
			///		Bq76942_OCDL_Recover();
				}
				UartBuf[6] = 1;										// 数据1# =1表示请求确认
				AteForceCtrlTime = ATE_FORCE_CTRL_DELAY;				
			}
			else
			{
				UartBuf[6] = 0;										// 非测试模式下,不进行控制
			}
		}
		break;
		
		// 读取综合信息查询
		case COMM_ATE_GENERAL_INFO:
		{					
			UartAteGeneral_Len();	
			j = 6;
			UartBuf[j++] = AteGeneralInfoLenth.Qr;
			UartBuf[j++] = AteGeneralInfoLenth.SoftVer;
			UartBuf[j++] = AteGeneralInfoLenth.HardVer;
			UartBuf[j++] = AteGeneralInfoLenth.Vol;
			UartBuf[j++] = AteGeneralInfoLenth.DisCur;
			UartBuf[j++] = AteGeneralInfoLenth.ChgCur;
			UartBuf[j++] = AteGeneralInfoLenth.Ntc;
			UartBuf[j++] = AteGeneralInfoLenth.Status;
			
			memcpy((uint8_t *)&UartBuf[6+8], DataFlashAtOnceSave.QRCode, AteGeneralInfoLenth.Qr);
			memcpy((uint8_t *)&UartBuf[6+8+32], SW_VERSION, AteGeneralInfoLenth.SoftVer);
			memcpy((uint8_t *)&UartBuf[6+8+32+AteGeneralInfoLenth.SoftVer], HW_VERSION, AteGeneralInfoLenth.HardVer);
			j = 6+8+32+AteGeneralInfoLenth.SoftVer + AteGeneralInfoLenth.HardVer;

			UartBuf[j++] = (u8)(BatData.VolTotal/10);
			UartBuf[j++] = (u8)((BatData.VolTotal/10)>>8);
			UartBuf[j++] = (u8)(BqData.StakVoltage/10);
			UartBuf[j++] = (u8)((BqData.StakVoltage/10)>>8);			
			UartBuf[j++] = (u8)(BqData.PackVoltage/10);
			UartBuf[j++] = (u8)((BqData.PackVoltage/10)>>8);
			UartBuf[j++] = (u8)(Bq34z100Info.Voltage/10);
			UartBuf[j++] = (u8)((Bq34z100Info.Voltage/10)>>8);
			
			for (i=0;i<CELL_NUM;i++)
			{
				UartBuf[j+i*2] = (u8)(BatData.Bat[i].Vol);
				UartBuf[j+i*2+1] = (u8)(BatData.Bat[i].Vol>>8);
				
			}
			j += 2*CELL_NUM;

			UartBuf[j++] = (u8)(DisMotor1CurAvg/10);
			UartBuf[j++] = (u8)((DisMotor1CurAvg/10)>>8);			
			UartBuf[j++] = (u8)(ChgCurAvg/10);
			UartBuf[j++] = (u8)((ChgCurAvg/10)>>8);

			UartBuf[j++] = (u8)(BqData.CC2/10);
			UartBuf[j++] = (u8)((BqData.CC2/10)>>8);
			UartBuf[j++] = (u8)(Bq34z100Info.CurrentNow/10);
			UartBuf[j++] = (u8)((Bq34z100Info.CurrentNow/10)>>8);
			
			UartBuf[j++] = (u8)(BqData.Temperature.TS1_Temp);
			UartBuf[j++] = (u8)((BqData.Temperature.TS1_Temp)>>8);
			UartBuf[j++] = (u8)(BqData.Temperature.TS3_Temp);
			UartBuf[j++] = (u8)((BqData.Temperature.TS3_Temp)>>8);
			UartBuf[j++] = (u8)(BqData.Temperature.DCHG_Temp);
			UartBuf[j++] = (u8)((BqData.Temperature.DCHG_Temp)>>8);
			UartBuf[j++] = (u8)(BqData.Temperature.DDSG_Temp);
			UartBuf[j++] = (u8)((BqData.Temperature.DDSG_Temp)>>8);
			
			UartBuf[j++] = BatStatus.Byte.B0Dis;
			UartBuf[j++] = BatStatus.Byte.B1Chg;
			UartBuf[j++] = BatStatus.Byte.B2Ext1;
			UartBuf[j++] = BatStatus.Byte.B3Ext2;	
			UartBuf[j++] = BatStatus.Byte.B4Ext3;
			UartBuf[j++] = BatStatus.Byte.B5Ext4;

			UartBuf[j++] = LOBYTE(BqStatus.Battery_Status.Word_Value);
			UartBuf[j++] = HIBYTE(BqStatus.Battery_Status.Word_Value);
			UartBuf[j++] = BqStatus.Safety_Status_A.Byte_Value;
			UartBuf[j++] = BqStatus.Safety_Status_B.Byte_Value;
			UartBuf[j++] = BqStatus.Safety_Status_C.Byte_Value;
			UartBuf[j++] = BqStatus.Fet_Status.Byte_Value;

			UartBuf[j++] = Bq34z100Info.Soc;
			UartBuf[j++] = LOBYTE(Bq34z100Info.Rmc);
			UartBuf[j++] = HIBYTE(Bq34z100Info.Rmc);
			UartBuf[j++] = LOBYTE(Bq34z100Info.Fcc);
			UartBuf[j++] = HIBYTE(Bq34z100Info.Fcc);			
			
			UartBuf[5] = AteGeneralInfoLenth.All;					// 数据长度 2个
		}
		break;		
		case COMM_ATE_GENERAL_DATA:
			j = 6;
			UartBuf[j++] = 8+2*CELL_NUM;		// 电压信息
			UartBuf[j++] = 2;					// 放电电流信息
			UartBuf[j++] = 2+4;					// 充电电流信息
			UartBuf[j++] = 8;					// 温度信息
			UartBuf[j++] = 6+6+5;				// 状态信息
			UartBuf[j++] = (u8)(BatData.VolTotal/10);
			UartBuf[j++] = (u8)((BatData.VolTotal/10)>>8);
			UartBuf[j++] = (u8)(BqData.StakVoltage/10);
			UartBuf[j++] = (u8)((BqData.StakVoltage/10)>>8);			
			UartBuf[j++] = (u8)(BqData.PackVoltage/10);
			UartBuf[j++] = (u8)((BqData.PackVoltage/10)>>8);
			UartBuf[j++] = (u8)(Bq34z100Info.Voltage/10);
			UartBuf[j++] = (u8)((Bq34z100Info.Voltage/10)>>8);

			for (i=0;i<CELL_NUM;i++)
			{
				UartBuf[j+i*2] = (u8)(BatData.Bat[i].Vol);
				UartBuf[j+i*2+1] = (u8)(BatData.Bat[i].Vol>>8);
				
			}
			j += 2*CELL_NUM;
			UartBuf[j++] = (u8)(DisMotor1CurAvg/10);
			UartBuf[j++] = (u8)((DisMotor1CurAvg/10)>>8);			
			UartBuf[j++] = (u8)(ChgCurAvg/10);
			UartBuf[j++] = (u8)((ChgCurAvg/10)>>8);

			UartBuf[j++] = (u8)(BqData.CC2/10);
			UartBuf[j++] = (u8)((BqData.CC2/10)>>8);
			UartBuf[j++] = (u8)(Bq34z100Info.CurrentNow/10);
			UartBuf[j++] = (u8)((Bq34z100Info.CurrentNow/10)>>8);
			
			UartBuf[j++] = (u8)(BqData.Temperature.TS1_Temp);
			UartBuf[j++] = (u8)((BqData.Temperature.TS1_Temp)>>8);
			UartBuf[j++] = (u8)(BqData.Temperature.TS3_Temp);
			UartBuf[j++] = (u8)((BqData.Temperature.TS3_Temp)>>8);
			UartBuf[j++] = (u8)(BqData.Temperature.DCHG_Temp);
			UartBuf[j++] = (u8)((BqData.Temperature.DCHG_Temp)>>8);
			UartBuf[j++] = (u8)(BqData.Temperature.DDSG_Temp);
			UartBuf[j++] = (u8)((BqData.Temperature.DDSG_Temp)>>8);
			
			UartBuf[j++] = BatStatus.Byte.B0Dis;
			UartBuf[j++] = BatStatus.Byte.B1Chg;
			UartBuf[j++] = BatStatus.Byte.B2Ext1;
			UartBuf[j++] = BatStatus.Byte.B3Ext2;	
			UartBuf[j++] = BatStatus.Byte.B4Ext3;
			UartBuf[j++] = BatStatus.Byte.B5Ext4;

			UartBuf[j++] = LOBYTE(BqStatus.Battery_Status.Word_Value);
			UartBuf[j++] = HIBYTE(BqStatus.Battery_Status.Word_Value);
			UartBuf[j++] = BqStatus.Safety_Status_A.Byte_Value;
			UartBuf[j++] = BqStatus.Safety_Status_B.Byte_Value;
			UartBuf[j++] = BqStatus.Safety_Status_C.Byte_Value;
			UartBuf[j++] = BqStatus.Fet_Status.Byte_Value;

			UartBuf[j++] = Bq34z100Info.Soc;
			UartBuf[j++] = LOBYTE(Bq34z100Info.Rmc);
			UartBuf[j++] = HIBYTE(Bq34z100Info.Rmc);
			UartBuf[j++] = LOBYTE(Bq34z100Info.Fcc);
			UartBuf[j++] = HIBYTE(Bq34z100Info.Fcc);

			UartBuf[5] = j-6;
			break;
		default:
			break;
	}
}
#endif

void BwCanBmsRegister(queue TxQueue)
{
	BwTxQueue = TxQueue;
	
	TxMsgNow.ExtId = BW_ID_EXT_BMS;
	TxMsgNow.StdId = 0;
	TxMsgNow.IDE = CAN_ID_EXT;
	TxMsgNow.RTR = CAN_RTRQ_DATA;
}

void BwCanBmsReceiveProcess(CanRxMessage RxMsg)
{
	if (RxMsg.DLC < 2)
	{
		return;
	}

	RxMsgNow = RxMsg;	
	FunCode = RxMsgNow.Data[0]&0xF0;
	WriteFlag = RxMsgNow.Data[0]&0x01;
	MultiMsg = (RxMsgNow.Data[0]>>1)&0x07;
	CmdCode = RxMsgNow.Data[1];

	TxMsgNow.Data[0] = RxMsgNow.Data[0];
	TxMsgNow.Data[1] = RxMsgNow.Data[1];
	
	switch(FunCode)                                                 // 功能码判断
    {
        case FUNC_PRODUCE:                                          // 0x10 生产信息类
            CanFuncProduce();
            break;

        case FUNC_VOLTAGE:                                          // 0x20 电压信息类
            CanFuncVoltage();
            break;

        case FUNC_CURRENT:                                          // 0x30 电流信息类
            CanFuncCurrent();
            break;

        case FUNC_NTC:                                              // 0x40 温度信息类
            CanFuncNtc();
            break;

        case FUNC_STATUS:                                           // 0x50 状态信息类
            CanFuncStatus();
            break;

        case FUNC_CTRL:                                             // 0x60 控制管理类
            CanFuncCtrl();
            break;

        case FUNC_CALID:                                            // 0x70 校准管理类
            CanFuncCalib();
            break;

        case FUNC_SETTING:                                          // 0x80 配置管理类
            CanFuncSetting();
            break;
	#if 0
        case FUNC_ATE_INFO:
			FuncATE(flag);
			break;
	#endif
        default:
            break;
    }
}

