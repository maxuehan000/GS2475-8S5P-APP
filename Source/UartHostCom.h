/*******************************************************************************

  Copyright (C), 2017-2027, Blueway Electronics Co., Ltd.

 *******************************************************************************
  File Name     : UartHostCom.h
  Version       : Initial Draft
  Author        : 2615E
  Created       : 2023/2/18
  Last Modified :
  Description   : 电池包485通讯接口
  Function List :
  History       :
  1.Date        : 2023/2/18
    Author      : 2615E
    Modification: Created file

*******************************************************************************/
#ifndef __UART_HOST_COM_H__
#define __UART_HOST_COM_H__

#include "SystemDefs.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#ifdef UARTGS_MODEULE	

//BCM 下发指令帧头
#define BCM_SYN0	0x06
#define BCM_SYN1	0x05    //功能码读数据
#define BCM_SYN2	0x49
#define BCM_SYN3	0x4E


//BMS 上传数据帧头
#define BMS_SYN0	0x06
#define BMS_SYN1	0x05    //功能码读数据
#define BMS_SYN2	0x69
#define BMS_SYN3	0x6E


//协议版本
#define VER0	0x10
#define VER1    0x00


//BMS 地址
#define BMS_ADDR0	0x04
#define BMS_ADDR1	0x00


//指令码
#define CMD_R0		0x01
#define CMD_R1		0x10

#define CMD_W0		0x02
#define CMD_W1		0x10

#define CMD_ACK0	0x03
#define CMD_ACK1	0x10

#define CMD_CTR0	0x04
#define CMD_CTR1	0x10

#define  TB_TX_LEN		100
#define  TB_RX_LEN		25

typedef struct
{
    s32 CurAvg;                         //电流值
    u32 BatActualCap;
	u32 BatActualCap2;
	u32 BatRemainCap;
    u16 VolTotal;						//电芯总压 //
    u16 SOCS;
	u16 BatCycle;
	u16 ProtectStatus;
    u16 AlarmStatus;
	u16 BmsStatus;
	u16 BalCell;
    s16 CellNtcK[PACK_NTC_NUM];			// CELL NTC检测值(单位:0.1K) 
    s16 PreRNtcK;
	s16 MosNtcK[2];			           // MOS NTC检测值(单位:0.1K) 
	u16 Vol[16];				       // 电芯电压 //
    u32 NoUse;						   // 必须保留,用于数据对齐 //
} str_GS_Data;
typedef struct
{
    //u8 BatRemainCap[2];
    u8 BatActualCap[4];
    u8 Sw_Ver[4];
	u8 Factory[7];
	u8 Sn[12];
    u32 NoUse;						   // 必须保留,用于数据对齐 //
} str_GS_Data2;

extern str_GS_Data2	GS_Data2;


extern void GS_RxData(u8 data);
extern void GS_DataUpdate(void);
extern void GS_UartCtrl(void);
#endif

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif/* __UART_BMSCOM_H__ */

/************************ (C) Blueway Electronics Co. *****END OF FILE*********/

