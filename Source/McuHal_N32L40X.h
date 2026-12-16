/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : McuHal_N32L40X.h
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/13
  Last Modified :
  Description   : McuHal_N32L40X.c header file
  Function List :
  History       :
  1.Date        : 2022/9/13
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/

#ifndef __MCUHAL_N32L40X_H__
#define __MCUHAL_N32L40X_H__

#ifdef __MAIN_DEF__
	#define MainDef
#else
	#define MainDef extern
#endif


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */
	
#define FLASH_BASE_ADDR					0x08000000
#define FLASH_PAGE_SIZE					2048
#define FLASH_DATA_BASE_ADDR			(1024UL*(128-4)+FLASH_BASE_ADDR)
#define FLASH_DATA_SIZE					(FLASH_PAGE_SIZE*2)


#define BOOT_LOADER_SIZE		0x4000					// 16K
#define UPDATE_FILE_MAX_LEN 	0x19000   //  0x19000 100K   	// 长度不超过 =(总长128K-Boot16k-DataFlash4K)/2=54K //0xC000 
#define UPDATE_OFFEST_ADDR  	UPDATE_FILE_MAX_LEN   	// 备份区和app区的相对偏移地址
#define UPDATE_BASE_ADDR		(FLASH_BASE_ADDR+BOOT_LOADER_SIZE+UPDATE_FILE_MAX_LEN)
	
extern u32 BootGotoFlag;
#define IS_GOTO_BOOT_VALID()		(BootGotoFlag==0xA478FECD)
#define SET_BOOT_ENABLE()			{BootGotoFlag=0xA478FECD;}
#define SET_BOOT_DISABLE()			{BootGotoFlag=0;}
	
extern void CaptureInit(void);
extern void CaptureSetState(FunctionalState Cmd);
extern void ClkInit(void);
extern void CompInit(void);
extern void Delay10us(u32 uldelay);
extern void Delay10us_INT(u32 uldelay);
extern void Delay1ms(u16 TimeTick);
extern void HwClrWdt(void);
extern void HwDataLock(void);
extern void HwDataUnlock(void);
extern void HwIntDisable(void);
extern void HwIntEnable(void);
extern void HwMcuInit(void);
extern void HwMcuReset(void);
extern void InterruptConfig(void);
extern void PortInit(void);
void PortSWDInit(void);
extern void PwmInit(void);
extern void UartInit(void);
extern void UartOpen(USART_Module *USARTn, u32 BaudRate);
extern void UartSetState(USART_Module *USARTn, FunctionalState Cmd);
extern void WdtInit(void);
extern void LPUartOpen(LPUART_Module *USARTn, u32 BaudRate);

extern u8 HwDataRead(u32 Addr, u32 *pData, u16 Len);
extern u8 HwDataReadRandom(u32 Addr, u32 *pData, u16 Len);
extern u8 HwDataPageWrite(u32 Addr, u32 *pData, u16 Len);
extern u8 HwDataPageWriteRandom(u32 Addr, u32 *pData, u16 Len);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __MCUHAL_N32L40X_H__ */
