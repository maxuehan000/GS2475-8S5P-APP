#ifndef __GOTOBOOT_H__
#define __GOTOBOOT_H__

#include "SystemDefs.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#ifdef EX_FLASH_OTA_FUNC
#define EX_FLASH_BOOT_BWK				0x22336677UL
#endif
#if(MUL_BAG_ENABLE == 1)
#define FLASH_BOOT_BWK      			0x11335577UL
#define FLASH_BOOT_KEY					0x2A57F814UL
#define FLASH_REBOOT_OTA				0xA55A081FUL

#define APP_UPGRADE_MAX_TIME			(10000U)		// 10S, unit:1ms
#endif

#define FLASH_BOOT_BWUART		        0xAA55F813          // boot标识
#define FLASH_BOOT_BWCAN      			0xBBCCDDEEUL
#define FLASH_BOOT_OTACAN				0x55AAF813UL

#define MAIN_BOOT_VERSION               0x00000000        // 主板软件版本号
#define FILELENMAX  56*1024  			//56K
#define FRAMLENMAX  1024   			//1024

#define FLASH_PAGE_SIZE					2048                // page的大小
#define BOOT_UARTBW_FLAG			(u32)(0xA000000A)
#define BOOT_UARTTB_FLAG			(u32)(0xA111111A)

// 对应boot的地址
#define BOOT_MARK_ADDR		            (0x08000000 + 1024*(128-8))    // 存储boot标识的首地址


#define FLASH_BOOT_ADDR			ADDR_FLASH_PAGE_63

#define BOOT_UART0_FLAG			(u32)(0xA000000A)
#define BOOT_UART1_FLAG			(u32)(0xA111111A)

#define APP_UPGRADE_MAX_TIME			(10000U)		// 10S, unit:1ms
#if 0
typedef struct
{
	u32 CrcCheckSum;/*按页写flash前两个字节是校验*/
	u32	BootMark;
	u32 UpgradeLen;
	u32 UpgradeCrc;	
	u32	SoftVer;
	u32	HardVer;
} str_BootDataStore;

extern str_BootDataStore	BootDataStore;
#endif
extern volatile u8 bootrecount;
extern volatile u8 bootrecount1;

extern void BootJudge(void);        // 10ms调用boot判断函数
extern void Bootload_WriteUpgradeMark(void);    // 初始化开头调用判断是否进入boot
extern void BootReceive(uint8_t rxData) ; //引导接收判断函数
extern uint8_t BootloadGetStatus(void);
extern void BootloadSetStatus(uint8_t value);
extern void BootCmdCheck(unsigned char data);
extern void HosBootJudge(void);        // 10ms调用boot判断函数
extern void BwCanBootGoto(void); 
extern void BootLoaderActive(void); 
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __GOTOBOOT_H__ */
