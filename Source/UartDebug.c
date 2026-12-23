/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : UartDebug.c
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/14
  Last Modified :
  Description   : Uart Debug and boot protocol
  Function List :
  History       :
  1.Date        : 2022/9/14
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "key.h"
#include "DataFlash.h"
#ifdef RTC_PCF85063A
//#include "PCF85063A.h"
#endif
#include "PCF85063A.h"
#include "AdcConvert.h"
#include "UartDebug.h"
#include "gotoboot.h"
#include "BmsCtrl.h"
#include "Calib.h" 
#include "SocCalc.h"
#include "BmsCtrl.h"
//#include "UartBmsCom.h"
#include "Event.h"
#include "AfeFunctional.h"
#include "kc61304h.h"
#include "UartHostCom.h"
#include "SleepCtrl.h"
#include "CanApp.h"

#ifdef UART_DEBUG
uint8_t *UartInt32ToString(int32_t value, uint8_t radix)
{
	const uint8_t table[] = "0123456789ABCDEF";
	static uint8_t local[33] = {0};
	uint8_t *p = &local[32];
	uint8_t sign = 0;
	uint32_t temp;

	if(radix < 2 || radix > 16)
	{
		*p = '\0';
		return p;
	}

	if(value < 0 && radix == 10)
	{
		sign = 1;
		value = (uint32_t)(0 - value);
	}

	temp = value;
	*p-- = '\0';

	do
	{
		*p-- = table[temp % (uint32_t)radix];
		temp /= radix;
	}
	while(temp > 0);

	if(sign == 1)
	{
		*p-- = '-';
	}

	return (p + 1);
}

void UartPutBufferTo(uint8_t *pBuf, uint8_t length)
{
	uint8_t i, txLength;
	txLength = UartLen;

	for(i = 0; i < length; i++)
	{
		UartBuf[txLength] = *pBuf++;
		if(++txLength >= sizeof(UartBuf))
		{
			txLength = 0;
		}
	}

	UartLen = txLength;
}

void UartPutStringTo(uint8_t *pStr)
{
	uint8_t length;

	length = strlen((char *)pStr);
	UartPutBufferTo(pStr, length);
}

void UartPutInt32To(int32_t value, uint8_t radix)
{
	uint8_t *pos;

	if(radix == 16)
	{
		UartPutStringTo((uint8_t *)"0x");
	}
//	if(radix == 2)
//	{
//		UartPutStringTo((uint8_t *)"0B");
//	}
	pos = UartInt32ToString(value, radix);
	UartPutStringTo(pos);
}

void UartResetDebug(void)
{
	UartLen = 0;
}

void UartStartDebug(void)
{
	if(UartLen)
	{
		UartStartSend((uint8_t *)UartBuf, UartLen);
	}
}
#endif

/*****************************************************************************
 函 数 名  : UartDataParse
 功能描述  : checksum计算及结果比较
 输入参数  : void
 返 回 值  : 0: 成功    1: 失败
*****************************************************************************/
u8 UartDataParse(void)
{
	u8 i;
	u8 checksum;

	checksum = 0;
	for(i = 1; i < (Rx_UartLen - 2); i++)
	{
		checksum += UartBuf[i];
	}

	if(checksum != UartBuf[Rx_UartLen - 2])
	{
		return 1;
	}

	return 0;
}
u8 UartNumFlag = 0;
/*****************************************************************************
 函 数 名  : UartReceive
 功能描述  : Uart接收中断入口
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void UartReceive(void)
{
	u8 rx_data;

	rx_data = USART_ReceiveData(UART_DEBUG_PERIPH);		// 获取当前接收到数据
#ifdef BWBOOT_JUDGE	
	BootReceive(rx_data);  //引导接收判断函数
#endif	
	UartRxDecode(rx_data);
}
void UartBwReceive_0(u8 rx_data)
{
	static u8 Data_Len = 0;

	if(UartCmdActFlag || Tx_Flag)
	{
		return;
	}

	if((rx_data == DATA_HEAD) && (Rx_Flag == 0))                    // 0xF1 帧头
	{
		Rx_Flag = 1;
		Rx_UartLen = 0;
		Data_Len = 0;
	}

	if(Rx_Flag)
	{
		Uart_TimeoutCount = UART_TIMEOUT;                           // 帧内数据时间间隔不高于20ms

		if(Rx_UartLen == (sizeof(UartBuf) - 1))
		{
			Rx_Flag = 0;
			Rx_UartLen = 0;
		}

		if(Rx_UartLen < 5)                                          // 发送地址/接收地址/功能码/指令码/数据长度
		{
			UartBuf[Rx_UartLen] = rx_data;
			Rx_UartLen++;
		}
		else if(Rx_UartLen == 5)                                    // 数据长度
		{
			UartBuf[Rx_UartLen] = rx_data;
			Data_Len = rx_data;                                     // 获取: 数据域Data 长度

			if(Data_Len > sizeof(UartBuf))
			{
				Data_Len = 0;
				Rx_UartLen = 0;
				Rx_Flag = 0;
				return;
			}

			Rx_UartLen++;
		}
		else if(Rx_UartLen <= (5 + Data_Len))                       // 数据域Data
		{
			UartBuf[Rx_UartLen] = rx_data;
			Rx_UartLen++;
		}
		else if(Rx_UartLen == (6 + Data_Len))                       // Checksum校验码
		{
			UartBuf[Rx_UartLen] = rx_data;
			Rx_UartLen++;
		}
		else if(Rx_UartLen == (7 + Data_Len))                       // 0xF2帧尾
		{
			Rx_UartLen++;

			if(rx_data == DATA_END)
			{
				UartCmdActFlag = 1;                                 // Uart完整一串数据接收完成,待处理
				Rx_Flag = 0;
			}
            UartNumFlag = 0xA0;
			UartLen = Rx_UartLen;
		}
		else
		{
			if(!UartCmdActFlag)                                     // 防止正常接收数据完成后,未处理就被清除 Neiyang->2018.05.09
			{
				Rx_Flag = 0;
				Rx_UartLen = 0;
			}
		}
	}
}

void UartRxDecode(u8 rx_data)
{
	static u8 Data_Len = 0;

	if(UartCmdActFlag || Tx_Flag)
	{
		return;
	}

	if((rx_data == DATA_HEAD) && (Rx_Flag == 0))                    // 0xF1 帧头
	{
		Rx_Flag = 1;
		Rx_UartLen = 0;
		Data_Len = 0;
	}

	if(Rx_Flag)
	{
		Uart_TimeoutCount = UART_TIMEOUT;                           // 帧内数据时间间隔不高于20ms

		if(Rx_UartLen == (sizeof(UartBuf) - 1))
		{
			Rx_Flag = 0;
			Rx_UartLen = 0;
		}

		if(Rx_UartLen < 5)                                          // 发送地址/接收地址/功能码/指令码/数据长度
		{
			UartBuf[Rx_UartLen] = rx_data;
			Rx_UartLen++;
		}
		else if(Rx_UartLen == 5)                                    // 数据长度
		{
			UartBuf[Rx_UartLen] = rx_data;
			Data_Len = rx_data;                                     // 获取: 数据域Data 长度

			if(Data_Len > sizeof(UartBuf))
			{
				Data_Len = 0;
				Rx_UartLen = 0;
				Rx_Flag = 0;
				return;
			}

			Rx_UartLen++;
		}
		else if(Rx_UartLen <= (5 + Data_Len))                       // 数据域Data
		{
			UartBuf[Rx_UartLen] = rx_data;
			Rx_UartLen++;
		}
		else if(Rx_UartLen == (6 + Data_Len))                       // Checksum校验码
		{
			UartBuf[Rx_UartLen] = rx_data;
			Rx_UartLen++;
		}
		else if(Rx_UartLen == (7 + Data_Len))                       // 0xF2帧尾
		{
			Rx_UartLen++;

			if(rx_data == DATA_END)
			{
				UartCmdActFlag = 1;                                 // Uart完整一串数据接收完成,待处理
				Rx_Flag = 0;
			}
            UartNumFlag = 0xA1;
			UartLen = Rx_UartLen;
		}
		else
		{
			if(!UartCmdActFlag)                                     // 防止正常接收数据完成后,未处理就被清除 Neiyang->2018.05.09
			{
				Rx_Flag = 0;
				Rx_UartLen = 0;
			}
		}
	}
}

void UartSendByte(uint8_t txByte)
{
	USART_SendData(UART_DEBUG_PERIPH, txByte);
}


/*****************************************************************************
 函 数 名  : UartStartSend
 功能描述  : 开始Uart发送
 输入参数  : void
 返 回 值  : void
*****************************************************************************/
void UartStartSend(u8 *txbuf, u8 len)
{
	Tx_Flag = 1;
	Tx_UartLen = 0;
	IntTxBufLen = len;
	IntTxBuf = txbuf;
	UartSendByte(*IntTxBuf);
}

/*****************************************************************************
 函 数 名  : UartSend
 功能描述  : Uart发送
 输入参数  : void
 返 回 值  : void
*****************************************************************************/
void UartSend(void)
{
	if(Tx_Flag)
	{
		Tx_UartLen++;

		if(Tx_UartLen < IntTxBufLen)
		{
			IntTxBuf++;
			UartSendByte(*IntTxBuf);
		}
		else
		{
			Tx_UartLen = 0;
			UartCmdActFlag  = 0;
			Tx_Flag = 0;
			Rx_Flag = 0;
		}
	}
}
void UartHosReceive(void)
{
    u8 data;

    data = LPUART_ReceiveData();
    BootCmdCheck(data);
    GS_RxData(data);
    UartBwReceive_0(data);
}
void UartLPSend(void)
{
    if (Tx_Flag)
    {
        Tx_UartLen++;
        if (Tx_UartLen < IntTxBufLen)
        {
            IntTxBuf++;
            //UartLPSendByteIT(*IntTxBuf);
            LPUART_SendData(*IntTxBuf);//
        }
        else
        {
            Tx_UartLen = 0;
            Tx_Flag = 0;
            UartCmdActFlag  = 0;
//			M485_RE_EN();
//            memset(TB_TxBuf, 0, TB_TX_LEN);
            //UART0_RxEnable();
        }
    }
}

void UartLPStartSend(u8 *txbuf, u16 len)
{
//    M485_TE_EN();
    Tx_Flag = 1;
    Tx_UartLen = 0;
    IntTxBufLen = len;
    IntTxBuf = txbuf;
    //UartLPSendByteIT(*IntTxBuf);
    LPUART_SendData(*IntTxBuf);//LPUART_SendData
}
/*****************************************************************************
 函 数 名  : UartBwCmdAct
 功能描述  : blueway-Uart通讯命令处理接口
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void UartBwCmdAct(void)
{
	u8 i;
	u8 checksum;
	u8 temp;
	u8 flag;
	static u8 cmd_delay_timer = 0;     /* 命令回复延时计时器 */

	if(Uart_TimeoutCount > 0)
	{
		Uart_TimeoutCount-- ;			// tick 1 ms
	}
	else
	{
		Rx_Flag = 0;
	}


	if((UartCmdActFlag == 0) || Tx_Flag)
	{
		return;
	}

	/* 命令回复适当做点延迟处理，确保单线模式下通讯正常 */
	cmd_delay_timer++;
	if(cmd_delay_timer < UART_CMD_DELAY)
	{
		return;
	}

	cmd_delay_timer = 0;
	Rx_Flag = 0;

	if(UartDataParse() == 1)                                        // 无效数据: 接收数据CheckSum计算&校验
	{
		UartLen = 0;
		Rx_UartLen = 0;

		for(i = 0; i < sizeof(UartBuf); i++)
		{
			UartBuf[i] = 0;
		}

		UartCmdActFlag = 0;                                         // 防止正常接收数据完成后,未处理就被清除 Neiyang->2018.05.09
		return;
	}

	checksum = 0;
	UartLen = 0;
	UartBuf[0] = DATA_END;                                          // 0xF2
	temp = UartBuf[1];                                              // 记录之前查询的发送地址
	UartBuf[1] = ID_BMS;                                            // 应答的发送地址
	UartBuf[2] = temp;                                              // 应答的接收地址
	temp = UartBuf[3];                                              // 功能码
	flag = temp & 0x01;                                             // 读/写操作:  '0'-写 '1'-读
	temp = temp & 0xFE;

	switch(temp)                                                    // 功能码判断
	{
		case FUNC_PRODUCE:                                          // 0x10 生产信息类
			FuncProduce(flag);
			break;

		case FUNC_VOLTAGE:                                          // 0x20 电压信息类
			FuncVoltage();
			break;

		case FUNC_CURRENT:                                          // 0x30 电流信息类
			FuncCurrent();
			break;

		case FUNC_NTC:                                              // 0x40 温度信息类
			FuncNtc();
			break;

		case FUNC_STATUS:                                           // 0x50 状态信息类
			FuncStatus();
			break;

		case FUNC_CTRL:                                             // 0x60 控制管理类
			FuncCtrl();
			break;

		case FUNC_CALID:                                            // 0x70 校准管理类
			FuncCalib(flag);
			break;

		case FUNC_SETTING:                                          // 0x80 配置管理类
//			FuncSetting(flag);
			break;

		default:
			break;
	}

	UartLen = 5 + UartBuf[5];

	for(i = 1; i <= UartLen; i++)
	{
		checksum += UartBuf[i];
	}

	UartBuf[UartLen + 1] = checksum;
	UartBuf[UartLen + 2] = DATA_HEAD;
	UartLen = (UartLen + 3);
	Delay1ms(3);
	TBUartTimer = TBUART_TIMEOUT;
	HostOnlineSet(true);
	if(UartNumFlag == 0xA0)
	{
	    UartLPStartSend((u8 *)UartBuf, UartLen);
	}
	else//0xA1
	{
	    UartStartSend((u8 *)UartBuf, UartLen);
	}	
}

/*****************************************************************************
 函 数 名  : FuncProduce
 功能描述  : Uart读写生产信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void FuncProduce(u8 RW_Flag)
{
	switch(UartBuf[4])                                              // 指令码
	{
		/* 读取软件版本号 */
		case COMM_VERSION:
		{
			UartBuf[5] = sizeof(SW_VERSION);
			memcpy((uint8_t *)&UartBuf[6], SW_VERSION, UartBuf[5]);
		}
		break;

		/* 读取硬件版本号 */
		case COMM_HW_VER:
		{
			UartBuf[5] = sizeof(HW_VERSION);
			memcpy((uint8_t *)&UartBuf[6], HW_VERSION, UartBuf[5]);
		}
		break;

		/* 读写二维码 */
        /* QRcode:
        	QRcode[ 0, 1]: 工厂代码: BW
        	QRcode[ 2, 8]: 工程代号: 26Z7050
        	QRcode[ 9,12]: 产品名称: HSAP
        	QRcode[13,14]: 版本型号: 01
        	QRcode[15]:    班别: A
        	QRcode[16]:    打印机台号:1
        	QRcode[17,22]: 年月日: 190812
        	QRcode[23,27]: 流水号: 00001
        	QRcode[28,31]: 预留: XXXX
        */

		case COMM_TD_CODE:
		{
			if(RW_Flag == 0)
			{
				if(UartBuf[5] <= 32)
				{
//					memcpy((uint8_t *)SystemData.productCode, (uint8_t *)&UartBuf[6], 32);
//					DataFlashSystemWrite();

					memcpy((uint8_t *)QRData.QR_Code, (uint8_t *)&UartBuf[6], 32);
					DFWriteQR();
                    CalibZeroCurrent((_CALIB_INFO_T *)&SystemData.calibInfo);
				}
			    //DataFlashSystemRead();
			}
			else
			{
			    DFReadQR();
			}

			UartBuf[5] = 32;
			//memcpy((uint8_t *)&UartBuf[6], (uint8_t *)SystemData.productCode, 32);
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)QRData.QR_Code, 32);
		}
		break;
#ifdef RTC_PCF85063A
		/* 读写RTC数据 */
		case COMM_RTC:
		{
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == sizeof(_RTC_TIME_T))
				{
					_RTC_TIME_T setTime;

					memcpy((uint8_t *)setTime.uc, (uint8_t *)&UartBuf[6], sizeof(_RTC_TIME_T));
					if(RtcCheckDateTime(&setTime) == false)
					{
						RtcSetTime(setTime);
					}
				}
			}

			RtcGetTime();
			UartBuf[5] = sizeof(_RTC_TIME_T);
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)SystemRtcTime.uc, sizeof(_RTC_TIME_T));
		}
		break;
#endif
#ifdef TIME_INCREMENT		
		/* 读写RTC数据 */
		case COMM_RTC:
		{
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == sizeof(_RTC_TIME_T))
				{
				    _RTC_TIME_T setTime;
					memcpy((uint8_t *)setTime.uc, (uint8_t *)&UartBuf[6], sizeof(_RTC_TIME_T));
					if(RtcCheckDateTime(&setTime) == false)
					{
						memcpy((uint8_t *)SystemRtcTime.uc, (uint8_t *)&UartBuf[6], sizeof(_RTC_TIME_T));
					}					
				}
			}
			UartBuf[5] = sizeof(_RTC_TIME_T);
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)SystemRtcTime.uc, sizeof(_RTC_TIME_T));
		}
		break;		
#endif
		default:
			break;
	}
}

/*****************************************************************************
 函 数 名  : FuncVoltage
 功能描述  : Uart读取电压信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void FuncVoltage(void)
{
	switch(UartBuf[4])
	{
		// 读取总电芯电压值
		case COMM_TOTAL_VOL:
		{
			UartBuf[5] = 4;
			UartBuf[6] = (u8)(BmsData.BatteryVoltage >> 24);
			UartBuf[7] = (u8)(BmsData.BatteryVoltage >> 16);
			UartBuf[8] = (u8)(BmsData.BatteryVoltage >> 8);
			UartBuf[9] = (u8)(BmsData.BatteryVoltage);
		}
		break;

		// 读取全部各节电芯电压值
		case COMM_ALL_VOL:
		{
			uint8_t i;

            UartBuf[5] = 2*CELL_NUM;									/* 数据长度 2*N个 */
            for (i=0; i < CELL_NUM; i++)
            {
                UartBuf[6+i*2] = (u8)(BmsData.CellVoltage[i]>>8);				/* 数据1x# 单节电芯电压高位 */
                UartBuf[7+i*2] = (u8)(BmsData.CellVoltage[i]);					/* 数据2x# 单节电芯电压低位 */
            }
		}
		break;

		// 读取充电器电压值
		case COMM_CHG_VOL:
		{
			UartBuf[5] = 4;
			UartBuf[6] = (u8)(BmsData.ChargerVoltage >> 24);
			UartBuf[7] = (u8)(BmsData.ChargerVoltage >> 16);
			UartBuf[8] = (u8)(BmsData.ChargerVoltage >> 8);
			UartBuf[9] = (u8)(BmsData.ChargerVoltage);
		}
		break;

		default:
			break;
	}
}

/*****************************************************************************
 函 数 名  : FuncCurrent
 功能描述  : Uart读取电流信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void FuncCurrent(void)
{
	switch(UartBuf[4])
	{
		// 读取充电电流值
		case COMM_CHG_CUR:
		{
			UartBuf[5] = 4;
			UartBuf[6] = (u8)(BmsData.ChargeCurrent >> 24);
			UartBuf[7] = (u8)(BmsData.ChargeCurrent >> 16);
			UartBuf[8] = (u8)(BmsData.ChargeCurrent >> 8);
			UartBuf[9] = (u8)(BmsData.ChargeCurrent);
		}
		break;

		// 读取放电的电流值
		case COMM_DISCHG_CUR1:
		{
			UartBuf[5] = 4;
			UartBuf[6] = (u8)(BmsData.DisChargeCurrent>> 24);
			UartBuf[7] = (u8)(BmsData.DisChargeCurrent>> 16);
			UartBuf[8] = (u8)(BmsData.DisChargeCurrent>> 8);
			UartBuf[9] = (u8)(BmsData.DisChargeCurrent);
		}
		break;

		case COMM_BAT_CUR:
		{
			UartBuf[5] = 4;
			UartBuf[6] = (u8)(BmsData.Current>> 24);
			UartBuf[7] = (u8)(BmsData.Current>> 16);
			UartBuf[8] = (u8)(BmsData.Current>> 8);
			UartBuf[9] = (u8)(BmsData.Current);
		}
		break;

        default:
			break;
	}
}

/*****************************************************************************
 函 数 名  : FuncNtc
 功能描述  : Uart读取NTC信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void FuncNtc(void)
{
    uint8_t i;
    
	switch(UartBuf[4])
	{
		// 读取PCM温度值
		case COMM_PCM_NTC:
		{
		}
		break;
		
		case COMM_PCM_NTC_K:
		{
            UartBuf[5] = 2*PACK_NTC_NUM;							/* 数据长度  */
            
            for (i=0; i<PACK_NTC_NUM; i++)
            {
    			UartBuf[6+i*2] = (u8)(BmsData.PackNtcK[i]>> 8);
    			UartBuf[7+i*2] = (u8)(BmsData.PackNtcK[i]);
            }
        }
		break;

		case COMM_MOS_NTC:
		{
		}
		break;
		case COMM_MOS_NTC_K:
		{
            UartBuf[5] = 2*MOS_NTC_NUM+2;							/* 数据长度  */
            
            for (i=0; i<MOS_NTC_NUM; i++)
            {
    			UartBuf[6+i*2] = (u8)(BmsData.MosNtcK[i]>> 8);
    			UartBuf[7+i*2] = (u8)(BmsData.MosNtcK[i]);
            }
			UartBuf[6+4] = (u8)(BmsData.PreRNtcK>> 8);
			UartBuf[7+4] = (u8)(BmsData.PreRNtcK);
			/*
			UartBuf[6+6] = (u8)(BmsData.PreRNtcK>> 8);
			UartBuf[7+6] = (u8)(BmsData.PreRNtcK);	
			
			UartBuf[6+8] = (u8)(BmsData.EnvirNtcK>> 8);
			UartBuf[7+8] = (u8)(BmsData.EnvirNtcK);	
*/
			
		}
		break;

		default:
			break;
	}
}

/*****************************************************************************
 函 数 名  : FuncStatus
 功能描述  : Uart读取状态信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void FuncStatus(void)
{
	switch(UartBuf[4])
	{
		// 读取状态信息
		case COMM_STATUS:
		{
			UartBuf[5] = 6;
			UartBuf[6] = BatStatus.Byte.B0Chg;
			UartBuf[7] = BatStatus.Byte.B1Dis;
			UartBuf[8] = BatStatus.Byte.B2SysErr;
			UartBuf[9] = BatStatus.Byte.B3MosSta;
			UartBuf[10] = BatStatus.Byte.B4Ext2;
			UartBuf[11] = BatStatus.Byte.B5Ext2;
		}
		break;
		// 告警状态信息
		case ALARM_STATUS:
		{
			UartBuf[5] = 2;
			UartBuf[6] = (u8)(UartBmsAlarmStatus.Flag>>8);
			UartBuf[7] = (u8)(UartBmsAlarmStatus.Flag>>0);
		}
		break;		
		// 读取按键状态信息
		case KEY_STATE:
		{
			UartBuf[5] = 1;
			UartBuf[6] = GET_KEY_DET();
		}
		break;

		case COMM_SET_CAP:
		{
	        UartBuf[5] = 4;
            UartBuf[6] = (u8)(  SocDataStore.ActualCap>>24);
            UartBuf[7] = (u8)(  SocDataStore.ActualCap>>16);
            UartBuf[8] = (u8)(  SocDataStore.ActualCap>>8);
            UartBuf[9] = (u8)(  SocDataStore.ActualCap);

		}
		break;

        case COMM_NOW_CAP:
		{
            UartBuf[5] = 4;
            UartBuf[6] = (u8)(SocDataStore.RemainCap>>24);
            UartBuf[7] = (u8)(SocDataStore.RemainCap>>16);
            UartBuf[8] = (u8)(SocDataStore.RemainCap>>8);
            UartBuf[9] = (u8)(SocDataStore.RemainCap);
        }
		break;
        case COMM_BAT_SOC:
        {
            UartBuf[5] = 2; 										/* 数据长度 2个 */
            UartBuf[6] = (u8)(SocAhCnt.Soc>>8);
            UartBuf[7] = (u8)(SocAhCnt.Soc);
            //UartBuf[5] = 1; 										/* 数据长度 2个 */
            //UartBuf[6] = (u8)(SocAhCnt.Soc/	10);			
        }
        break;
        case COMM_BAT_SOCS:
        {
            UartBuf[5] = 2; 										/* 数据长度 2个 */
            UartBuf[6] = (u8)(SocAhCnt.SocDis>>8);
            UartBuf[7] = (u8)(SocAhCnt.SocDis);
        }
        break;
		case COMM_WR_CYCLE:
		{
			SocDataStore.BattCycleCnt = UartBuf[6];									// 高位
			SocDataStore.BattCycleCnt = SocDataStore.BattCycleCnt<<8;									// 高位左移
			SocDataStore.BattCycleCnt += UartBuf[7];
			
			SOC_CalcActCap();
			SocDataStore.BattCycleCap = SocDataStore.BattCycleCnt;
	
			UartLen = 6;
			UartBuf[5] = 1;											// 回复数据1个DATA
			UartBuf[6] = 1;			
		}
		break;		
        case COMM_CYCLE_CNT:
        {
            UartBuf[5] = 4;                                         /* 数据长度 2个 */
            UartBuf[6] = (u8)(SocDataStore.BattCycleCnt>>24);
            UartBuf[7] = (u8)(SocDataStore.BattCycleCnt>>16);
            UartBuf[8] = (u8)(SocDataStore.BattCycleCnt>>8);
            UartBuf[9] = (u8)(SocDataStore.BattCycleCnt);
        }
        break;
        case COMM_CYCLE_CAP:
        {
            UartBuf[5] = 4;                                         /* 数据长度 2个 */
            UartBuf[6] = (u8)(SocDataStore.BattCycleCap>>24);
            UartBuf[7] = (u8)(SocDataStore.BattCycleCap>>16);
            UartBuf[8] = (u8)(SocDataStore.BattCycleCap>>8);
            UartBuf[9] = (u8)(SocDataStore.BattCycleCap);
        }
        break;

		//读取总充电容量
        case COMM_TC_CAP:
        {
            UartBuf[5] = 4;                                         
            UartBuf[6] = (u8)(SocDataStore.TotalChg_Ah>>24);
            UartBuf[7] = (u8)(SocDataStore.TotalChg_Ah>>16);
            UartBuf[8] = (u8)(SocDataStore.TotalChg_Ah>>8);
            UartBuf[9] = (u8)(SocDataStore.TotalChg_Ah);
        }
        break;
		
		//读取总放电容量
        case COMM_TD_CAP:
        {
            UartBuf[5] = 4;                                         
            UartBuf[6] = (u8)(SocDataStore.TotalDch_Ah>>24);
            UartBuf[7] = (u8)(SocDataStore.TotalDch_Ah>>16);
            UartBuf[8] = (u8)(SocDataStore.TotalDch_Ah>>8);
            UartBuf[9] = (u8)(SocDataStore.TotalDch_Ah);
        }
        break;

		//读取总学习次数
        case COMM_UPDATE_FCC:
        {
            UartBuf[5] = 4;                                         
            UartBuf[6] = (u8)(SocDataStore.CapStudyCnt>>24);
            UartBuf[7] = (u8)(SocDataStore.CapStudyCnt>>16);
            UartBuf[8] = (u8)(SocDataStore.CapStudyCnt>>8);
            UartBuf[9] = (u8)(SocDataStore.CapStudyCnt);
        }
        break;	

		//读取实际学习容量
        case COMM_REALCAP_STUDY:
        {
            UartBuf[5] = 4;                                         
            UartBuf[6] = (u8)(SocDataStore.ActualCap>>24);
            UartBuf[7] = (u8)(SocDataStore.ActualCap>>16);
            UartBuf[8] = (u8)(SocDataStore.ActualCap>>8);
            UartBuf[9] = (u8)(SocDataStore.ActualCap);
        }
        break;	

        case COMM_BAT_CELL:
        {
            UartBuf[5] = 1; 									/* 数据长度 1个 */
            UartBuf[6] = CELL_NUM;								/* 电芯串数  */
        }
        break;

        case COMM_BAT_MARGE:
        {
            UartBuf[5] = 1; 									/* 数据长度 1个 */
            UartBuf[6] = MARGE_NUM;								/* 电芯并数 */

        }
        break;
		case COMM_STATE:
		{
			UartBuf[5] = 0;
		}
		break;
		case COMM_BAT_MCUID:
		{
			UartBuf[5] = 1;
			UartBuf[6] = AdcGetIdNum();//(GetMcuID()&0xFF);
		}
		break;	
#ifdef AFE_MODEULE		
		case COMM_BAT_AFE_S:
		{
			UartBuf[5] = 2;
			UartBuf[6] = 0;////////BqStatus.Safety_Status_A.Byte_Value;//AfeInfo.AfeSafetyState.uc[0];
			UartBuf[7] = 0;////////BqStatus.Safety_Status_B.Byte_Value;//AfeInfo.AfeSafetyState.uc[1];
		}		
		break;
#endif		
		case COMM_BAT_ALARM_S:
		{
			UartBuf[5] = 2;
			UartBuf[6] = StoreData.lockStateInfo.uc[0];//BatAlarmStates.uc[0];
			UartBuf[7] = StoreData.lockStateInfo.uc[1];//BatAlarmStates.uc[1];
		}
		break;
		case COMM_BAT_WORK_S:   // 电池工作状态
		{
			UartBuf[5] = 1;
			UartBuf[6] = WorkState.uc;
		}
		break;
		case COMM_BAT_WORKMODE:     // 电池工作模式
		{
			UartBuf[5] = 1;
			UartBuf[6] = BmsGetMode();
		}
		break; 
#ifdef UARTBMS_MODEULE		
		case COMM_SYS_WORKMODE:     // 模组工作模式
		{
			UartBuf[5] = 1;
			UartBuf[6] = GetProtocolMode();
		}
		break;		
		
        case COMM_BAT_ONLINE:
		{
			UartBuf[5] = 1;
			UartBuf[6] = OnlineState.uc;;
		}
		break;		
        case COMM_CHG_RATE:
		{
			UartBuf[5] = 4;
			UartBuf[6] = (u8)(CurrentRate >> 24);
			UartBuf[7] = (u8)(CurrentRate >> 16);
			UartBuf[8] = (u8)(CurrentRate >> 8);
			UartBuf[9] = (u8)(CurrentRate);
		}
		break;	
        case COMM_CHG_RATE_PWM:
		{
			UartBuf[5] = 2;
			UartBuf[6] = (u8)(((uint32_t)CurrentDuty*100/PWM_CC_DUTY_100) >> 8);
			UartBuf[7] = (u8)(((uint32_t)CurrentDuty*100/PWM_CC_DUTY_100));
		}
		break;
#endif		
		default:
			break;
	}

}

/*****************************************************************************
 函 数 名  : FuncCtrl
 功能描述  : Uart读取控制信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void FuncCtrl(void)
{
	switch(UartBuf[4])
	{
#if 0
       // 控制LED全亮
		case COMM_SET_LED_ON:
		{
			UartBuf[5] = 1;
			UartBuf[6] = 0;
			if(BmsIsFactoryTest())
			{
			    UartBuf[6] = 1;
                LED1_ON();
                LED2_ON();
                LED3_ON();
                LED4_ON();
                LED_ALARM_ON();
                LED_RUN_ON();
                PWM_BUZZER_ON();
			}
		}
		break;

		// 控制LED全灭
		case COMM_SET_LED_OFF:
		{
			UartBuf[5] = 1;
			UartBuf[6] = 0;

			if(BmsIsFactoryTest())
			{
			    UartBuf[6] = 0;
                LED1_OFF();
                LED2_OFF();
                LED3_OFF();
                LED4_OFF();
                LED_ALARM_OFF();
                LED_RUN_OFF();
                PWM_BUZZER_OFF();
            }

		}
		break;
#endif
		// 强制进入生产测试模式
		case COMM_TURN_TEST_MODE:
		{
		    BmsSetFactoryTest(true);
			UartBuf[5] = 1;
			UartBuf[6] = 1;
		}
		break;

		// 退出测试模式
		case COMM_EXT_TEST:
		{
			BmsSetFactoryTest(false);
			UartBuf[5] = 1;
			UartBuf[6] = 1;
		}
		break;

		// 控制系统恢复出厂设置
		case COMM_RESET_FACTORY:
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
//                DataFlashConfigInit();
                status |= DataFlashSystemWrite();
			}
			UartBuf[5] = 1;
			UartBuf[6] = (status == SUCCESS) ? 1 : 0;
		}
		break;
        case COMM_CLEAR_STATUS:
        {
            BatStatus.Byte.B0Chg = 0;
            BatStatus.Byte.B1Dis = 0;
            BatStatus.Byte.B2SysErr = 0;
            BatStatus.Byte.B3MosSta = 0;
            BatStatus.Byte.B4Ext2 = 0;
            UartBuf[5] = 1;
			UartBuf[6] =  1;
        }
        break;
		case COMM_SET_RESET:
		{
			__disable_irq();
			NVIC_SystemReset();
		}
		break;

		// 控制系统关机
		case COMM_SET_POWER_OFF:
		{
			BmsSetShutdown(true);
			parashutdown = 1;
			MainCtrl_SD = 0x5A;
			UartBuf[5] = 1;
			UartBuf[6] = 1;
		}
		break;
		
		case COMM_ENTER_SLEEP:
		{
			UartBuf[5] = 1;
			UartBuf[6] = 0;
			//if(BmsIsFactoryTest())
			{
                //BmsSetSleep(true);
                SleepStateSet(true);
    			UartBuf[6] = 1;
			}
		}
		break;
        // 强写SOC
        case COMM_WRITE_SOC:
        {
            UartBuf[5] = 1;                                         // 数据长度 0个
            /* 测试模式下处理 */
            //if ( BmsIsFactoryTest() && (UartBuf[6] <= 100))
            if (UartBuf[6] <= 100)
            {
                SocDataStore.RemainCap = SocDataStore.ActualCap * UartBuf[6] / 100;
                SocDataTimingSave();
                SOC_Init();
							  UartBuf[6] = 1;
            }
            else
            {
                UartBuf[6] = 0;                                         // 数据1#
            }
        }
        break;
		/*case COMM_READ_FLASH_CRC:
		{
			uint16_t checksum;

			UartBuf[5] = 2;
			UartBuf[6] = (u8)(checksum >> 8);
			UartBuf[7] = (u8)checksum;
		}
		break;*/
		case COMM_CTRL_PACK_CAN:
		{
			StoreData.f_can_use = 0;;
			UartBuf[5] = 1;
			UartBuf[6] = 1;

		}
		break;

		case COMM_READ_LOG_NUM:
		{
			UartBuf[5] = 4;
			UartBuf[6] = (uint8_t)((EflashIndex.eFlashLogNum)>>24);
			UartBuf[7] = (uint8_t)((EflashIndex.eFlashLogNum)>>16);;
			UartBuf[8] = (uint8_t)((EflashIndex.eFlashLogNum)>>8);;
			UartBuf[9] = (uint8_t)((EflashIndex.eFlashLogNum));;

		}
		break;
		case  COMM_READ_INDEX_LOG:
		{
			uint32_t temp = 0;
			if(UartBuf[5] == 4)
			{
                temp  = (u32)(UartBuf[6]<<24);
                temp += (u32)(UartBuf[7]<<16);
                temp += (u32)(UartBuf[8]<<8);
                temp += (u32)(UartBuf[9]);
                if(EflashIndex.eFlashLogNum>=temp)
                {
                   temp=EflashIndex.eFlashLogNum-temp+1;
                }
                if(DataLogStoreRead(temp) == SUCCESS)
                {
                    UartBuf[5] = sizeof(_EFLASH_INFO_T);
            		memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&EflashInfo, sizeof(_EFLASH_INFO_T));
                }
                else
                {
                    UartBuf[5] = 1;
                    UartBuf[6] = 0;
                }
			}
			else
			{
                UartBuf[5] = 1;
                UartBuf[6] = 0;
			}
		}
        break;
		case  COMM_READ_CLEAR_LOG:
		{
			UartBuf[5] = 1;
            UartBuf[6] = 1;
            EraseAllDatalog();
		}
        break;	
		case COMM_TEST_BQ_ERR:
		{
		    UartBuf[5] = 18;
			if(!MCUTestFlag)
			{
			   MCUTestFlag = 1;
			   MCUBQTimer = 0;
			   MCUBQERRTimer = 0;
			   MCURtcTimer = 0;
			   MCURtcErrTimer = 0;
			   MCUFlashTimer = 0;
			   MCUFlashErrTimer = 0;
			}
			UartBuf[6] = (uint8_t)(MCUBQTimer>>24);
			UartBuf[7] = (uint8_t)(MCUBQTimer>>16);
			UartBuf[8] = (uint8_t)(MCUBQTimer>>8);
			UartBuf[9] = (uint8_t)(MCUBQTimer);
			UartBuf[10] = (uint8_t)(MCUBQERRTimer>>8);
			UartBuf[11] = (uint8_t)(MCUBQERRTimer);
			
			UartBuf[12] = (uint8_t)(MCURtcTimer>>24);
			UartBuf[13] = (uint8_t)(MCURtcTimer>>16);
			UartBuf[14] = (uint8_t)(MCURtcTimer>>8);
			UartBuf[15] = (uint8_t)(MCURtcTimer);
			UartBuf[16] = (uint8_t)(MCURtcErrTimer>>8);
			UartBuf[17] = (uint8_t)(MCURtcErrTimer);
			
			UartBuf[18] = (uint8_t)(MCUFlashTimer>>24);
			UartBuf[19] = (uint8_t)(MCUFlashTimer>>16);
			UartBuf[20] = (uint8_t)(MCUFlashTimer>>8);
			UartBuf[21] = (uint8_t)(MCUFlashTimer);
			UartBuf[22] = (uint8_t)(MCUFlashErrTimer>>8);
			UartBuf[23] = (uint8_t)(MCUFlashErrTimer);

		}
        break;
		/*case  COMM_TEST_BAL_NTC:
		{
			BmsData.PackNtcK[0] = UartBuf[6];
			BmsData.PackNtcK[0] <<= 8;
			BmsData.PackNtcK[0] += UartBuf[7];
			BmsData.PackNtcK[1] = UartBuf[8];
			BmsData.PackNtcK[1] <<= 8;
			BmsData.PackNtcK[1] += UartBuf[9];
			BmsData.PackNtcK[2] = UartBuf[10];
			BmsData.PackNtcK[2] <<= 8;
			BmsData.PackNtcK[2] += UartBuf[11];
			BmsData.PackNtcK[3] = UartBuf[12];
			BmsData.PackNtcK[3] <<= 8;
			BmsData.PackNtcK[3] += UartBuf[13];

			UartBuf[5] = 1;
            UartBuf[6] = 1;
		}
        break;*/
        case COMM_RPO_CHG_MOS_ON:
		{
			UartBuf[5] = 1;
            UartBuf[6] = 1;
            AfeSetMosfet(ON_CHG) ;  
			BatStatus.Bit.PCmos = 1;
		}
	    break;
        case COMM_RPO_CHG_MOS_OFF:
		{
			UartBuf[5] = 1;
            UartBuf[6] = 1;
            AfeSetMosfet(OFF_CHG) ; 
			BatStatus.Bit.PCmos = 0;
		}
	    break;
        case COMM_RPO_DIS_MOS_ON: 
		{
			UartBuf[5] = 1;
            UartBuf[6] = 1;
            PDSG_ON();  
			BatStatus.Bit.PDmos = 1;
		}
	    break;
        case COMM_RPO_DISD_MOS_OFF:
		{
			UartBuf[5] = 1;
            UartBuf[6] = 1;
            PDSG_OFF(); 
			BatStatus.Bit.PDmos = 0;
		}
	    break;	
        case COMM_BL_ODD_NUM:  // F1 08 01 60 14 00 7D F2
		{
			UartBuf[5] = 1;
            UartBuf[6] = 1;
            {
                kc61304h_swcb_enable();
                kc61304h_cb_set(0x0815);
            }
		}
        break;	
        case COMM_BL_DOUBLE_NUM:  // F1 08 01 60 15 00 7E F2
		{
			UartBuf[5] = 1;
            UartBuf[6] = 1;
            {
                kc61304h_swcb_enable();
                kc61304h_cb_set(0x102A);
            }
		}
	    break;	
        default:
			break;
	}
}

/*****************************************************************************
 函 数 名  : FuncCalib(u8 RW_Flag)
 功能描述  : Uart读取/写入校准信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void FuncCalib(u8 RW_Flag)
{
	switch(UartBuf[4])
	{
		// 电芯总电压校准(B+/B-)
		case COMM_CALIB_TOTAL_VOL:
        {
            uint8_t ret = 0;
            ret = CalibTotalVol((u8 *)(&UartBuf[6]));			// UartBuf[6..9] 4字节大端真实总压(mV)
            UartBuf[5] = 1;
            UartBuf[6] = ret;									// 1成功 0失败
            if (ret == 1)
            {
                ret = DataFlashSystemWrite();
                if (ERROR == ret)
                {
                    UartBuf[6] = 0;
                }
            }
        }
        break;

		// P+电压(PACK端)校准(P+/P-)
		case COMM_CALIB_VPACK_VOL:
        {
            uint8_t ret = 0;
            ret = CalibPackVol((u8 *)(&UartBuf[6]));			// 标准值取当前总压
            UartBuf[5] = 1;
            UartBuf[6] = ret;									// 1成功 0失败
            if (ret == 1)
            {
                ret = DataFlashSystemWrite();
                if (ERROR == ret)
                {
                    UartBuf[6] = 0;
                }
            }
        }
        break;

		case COMM_CALIB_CHG_CURRENT:
        {
            uint32_t Temp_Cur;
            uint8_t ret = 0;
            Temp_Cur = UartBuf[6];									// 高位
            Temp_Cur = Temp_Cur<<8;									// 高位左移
            Temp_Cur += UartBuf[7];									// 低位
            SystemData.calibInfo.ChgCur= (u16)((u32)Temp_Cur*SystemData.calibInfo.ChgCur/BmsData.ChargeCurrent);			// 校准系数乘以1000倍率

            /* 充放电同端:只校准放电电流 */
            SystemData.calibInfo.DisCur= SystemData.calibInfo.ChgCur;
            
            UartBuf[5] = 1;											// 回复数据1个DATA
            UartBuf[6] = 1;											// 校准成功/失败Flag 1：校准成功，0：校准失败
            if(SystemData.calibInfo.ChgCur > 11000 || SystemData.calibInfo.ChgCur < 9000)			// 系数1.1倍、0.9倍
            {
                UartBuf[6] = 0;										// 校准成功/失败Flag 1：校准成功，0：校准失败
            }
            else
            {
                ret = DataFlashSystemWrite();
            }
            if(ERROR == ret)
            {
                UartBuf[6] = 0;										// 校准成功/失败Flag 1：校准成功，0：校准失败
            }
        }
        break;
        
		case COMM_CALIB_DIS_CURRENT:
        {
            uint32_t Temp_Cur;
            uint8_t ret = 0;
            Temp_Cur = UartBuf[6];									// 高位
            Temp_Cur = Temp_Cur<<8;									// 高位左移
            Temp_Cur += UartBuf[7];									// 低位
            SystemData.calibInfo.DisCur = (u16)((u32)Temp_Cur*SystemData.calibInfo.DisCur/BmsData.DisChargeCurrent);			// 校准系数乘以1000倍率

            /* 充放电同端:只校准放电电流 */
            SystemData.calibInfo.ChgCur= SystemData.calibInfo.DisCur;
            
            UartBuf[5] = 1;											// 回复数据1个DATA
            UartBuf[6] = 1;											// 校准成功/失败Flag 1：校准成功，0：校准失败
            if(SystemData.calibInfo.DisCur > 11000 || SystemData.calibInfo.DisCur < 9000)			// 系数1.1倍、0.9倍
            {
                UartBuf[6] = 0;										// 校准成功/失败Flag 1：校准成功，0：校准失败
            }
            else
            {
                ret = DataFlashSystemWrite();
            }
            if(ERROR == ret)
            {
                UartBuf[6] = 0;										// 校准成功/失败Flag 1：校准成功，0：校准失败
            }
        }
        break;
        
        case COMM_CALIB_ZERO_CURRENT_BIAS:
		{
            uint8_t ret = true;
            
			if(RW_Flag == 0 && UartBuf[5] == 2)
			{
				uint16_t current = UartBuf[6];
				current = current << 8;
				current += UartBuf[7];
                
                /* 无充放电状态下进行零漂校准 */
				if(current == 0)
				{
				    UartBuf[6] = 1; 	// 校准成功/失败Flag 1：校准成功，0：校准失败
				    
					ret = CalibZeroCurrent((_CALIB_INFO_T *)&SystemData.calibInfo);
                    if(true == ret)
                    {
					    ret = DataFlashSystemWrite();
                        if(ERROR == ret)
                        {
                            UartBuf[6] = 0;
                        }
                    }
                    else
                    {
                        UartBuf[6] = 0;
                    }
				}
                else
                {
				    UartBuf[6] = 0;
                }
                
			}
			else
			{
				UartBuf[6] = 0;
			}
            
			UartBuf[5] = 1;
		}
		break;

		case COMM_K_CHG_CURRENT:
		{
			UartBuf[5] = 2;
			UartBuf[6] = (u8)(SystemData.calibInfo.ChgCur >> 8);
			UartBuf[7] = (u8)(SystemData.calibInfo.ChgCur & 0x00FF);
		}
		break;

		case COMM_K_DIS_CURRENT:
		{
			UartBuf[5] = 2;
			UartBuf[6] = (u8)(SystemData.calibInfo.DisCur>> 8);
			UartBuf[7] = (u8)(SystemData.calibInfo.DisCur& 0x00FF);
		}
		break;

		case COMM_ZERO_CURRENT_BIAS:
		{
			UartBuf[5] = 2;
			UartBuf[6] = (u8)(SystemData.calibInfo.ZeroCurBias>> 8);
			UartBuf[7] = (u8)(SystemData.calibInfo.ZeroCurBias&0x00FF);
		}
		break;
		// case COMM_ZERO_CURRENT_OPA:
		// {
		// 	 uint8_t ret = true;
            
		// 	if(RW_Flag == 0 && UartBuf[5] == 2)
		// 	{
		// 		uint16_t current = UartBuf[6];
		// 		current = current << 8;
		// 		current += UartBuf[7];
                
        //         /* 无充放电状态下进行零漂校准 */
		// 		if(current == 0)
		// 		{
		// 		    UartBuf[6] = 1; 	// 校准成功/失败Flag 1：校准成功，0：校准失败
				    
		// 			ret = CalibZeroCurrent((_CALIB_INFO_T *)&SystemData.calibInfo);
        //             if(true == ret)
        //             {
		// 			    ret = DataFlashSystemWrite();
        //                 if(ERROR == ret)
        //                 {
        //                     UartBuf[6] = 0;
        //                 }
        //             }
        //             else
        //             {
        //                 UartBuf[6] = 0;
        //             }
		// 		}
        //         else
        //         {
		// 		    UartBuf[6] = 0;
        //         }
                
		// 	}
		// 	else
		// 	{
		// 		UartBuf[6] = 0;
		// 	}
		// }
//		break;

		default:
			break;
	}
}
#if 0
/*****************************************************************************
 函 数 名  : FuncSetting
 功能描述  : Uart读取配置信息类指令
 输入参数  : RW_Flag 读/写操作标志
 返 回 值  :
*****************************************************************************/
void FuncSetting(u8 RW_Flag)
{
    uint16_t temp = 0;
	switch(UartBuf[4])
	{
	    case COMM_CFG_COV_P:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.chgOverVolAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.chgOverVolAlarm, temp);
	    }
	    break;
	    case COMM_CFG_DUV_P:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disUnderVolAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disUnderVolAlarm, temp);
	    }
	    break;	
	    case COMM_CFG_CPOV_P:
	    {
	        temp = (sizeof(uint32_t)*5);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.chgPackOverVolAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.chgPackOverVolAlarm, temp);
	    }
	    break;	
   	    case COMM_CFG_DPUV_P:
	    {
	        temp = (sizeof(uint32_t)*5);

			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disPackUnderVolAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disPackUnderVolAlarm, temp);
	    }
	    break;	 
   	    case COMM_CFG_COC_P:
	    {
	        temp = (sizeof(uint32_t)*5);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.chgOverCurAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.chgOverCurAlarm, temp);
	    }
	    break;		
   	    case COMM_CFG_DOC_P:
	    {
	        temp = (sizeof(uint32_t)*5);

			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disOverCurrent1Alarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disOverCurrent1Alarm, temp);
	    }
	    break;		
   	    case COMM_CFG_DOC_R:
	    {
	        temp = (sizeof(uint32_t)*4);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.preDisShortVol, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.preDisShortVol, temp);
	    }
	    break;
	
	    case COMM_CFG_MOT_P:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disMosOverTempAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disMosOverTempAlarm, temp);
	    }
	    break;	

   	    case COMM_CFG_COT_P:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.chgPackOverTempAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.chgPackOverTempAlarm, temp);
	    }
	    break;
   	    case COMM_CFG_CUT_P:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.chgPackUnderTempAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.chgPackUnderTempAlarm, temp);
	    }
	    break;
   	    case COMM_CFG_DOT_P:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disPackOverTempAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disPackOverTempAlarm, temp);
	    }
	    break;
   	    case COMM_CFG_DUT_P:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disPackUnderTempAlarm, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disPackUnderTempAlarm, temp);
	    }
	    break;
   	    case COMM_CFG_DDV_P:
	    {
	        temp = (sizeof(uint32_t)*2);

			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disDeepUnderVol, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disDeepUnderVol, temp);
	    }
	    break;   	   
	    case COMM_CFG_BAT_FP:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.batValidVolMin, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.batValidVolMin, temp);
	    }
	    break;	
  	    case COMM_CFG_NTC_FP:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disMosFailTempHigh, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disMosFailTempHigh, temp);
	    }
	    break;  
  	    case COMM_CFG_MOS_FP:
	    {
	        temp = (sizeof(uint32_t)*2);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.disMosFailCur, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.disMosFailCur, temp);
	    }
	    break;      	   

   	    case COMM_CFG_FCC:
	    {
	        temp = (sizeof(uint32_t)*3);
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.chgFullVol, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.chgFullVol, temp);
	    }
	    break;	
 	    case COMM_CFG_BLA:
	    {
	        temp = (sizeof(uint32_t)*3);

			if(RW_Flag == 0)
			{
				if(UartBuf[5] == temp)
				{
					memcpy((uint8_t *)&SystemData.ProtectData.ChgBalanceStartVol, (uint8_t *)&UartBuf[6], temp);
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = temp;
			memcpy((uint8_t *)&UartBuf[6], (uint8_t *)&SystemData.ProtectData.ChgBalanceStartVol, temp);
	    }
	    break;

        case COMM_EN_BEZZER:
	    {
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == 1)
				{
				    if(UartBuf[6] == 0)
				    {
    				    SystemData.enHardware.BUZZER = 0;
				    }
				    else
				    {
    				    SystemData.enHardware.BUZZER = 1;
				    }
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = 1;
			UartBuf[6] = SystemData.enHardware.BUZZER;
	    }
	    break;
	    case COMM_EN_LED_R:
	    {
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == 1)
				{
				    if(UartBuf[6] == 0)
				    {
    				    SystemData.enHardware.LED_R= 0;
				    }
				    else
				    {
    				    SystemData.enHardware.LED_R = 1;
				    }
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = 1;
			UartBuf[6] = SystemData.enHardware.LED_R;
	    }
	    break;
	    case COMM_EN_LED_A:
	    {
			if(RW_Flag == 0)
			{
				if(UartBuf[5] == 1)
				{
				    if(UartBuf[6] == 0)
				    {
    				    SystemData.enHardware.LED_A= 0;
				    }
				    else
				    {
    				    SystemData.enHardware.LED_A = 1;
				    }
					DataFlashSystemWrite();
				}
			    DataFlashSystemRead();
			}
			UartBuf[5] = 1;
			UartBuf[6] = SystemData.enHardware.LED_A;
	    }
	    break;	    
	    default:
			break;
	}
}
#endif

