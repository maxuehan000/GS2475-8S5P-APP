#ifndef __EF_LOG__H__
#define __EF_LOG__H__

#include"SystemDefs.h"

#ifdef EX_FLASH_OTA_FUNC

#define OTA_DATA_FLASH_ADDR  	0x8000   	// 从第8个扇区地址开始写入 [预留前面0x1000~0x8000给log数据存储：28k]
#define EXFLASH_PAGE_SIZE		256	  		// 外挂Flash Page单次写入数据量：256 Byte
#define OTA_PACK_SIZE		 	1024	  	// OTA单包写入数据量：2048 Byte
#define OTA_ERASE_SIZE		 	4096	  	// 外挂Flash单页擦除大小：4096 Byte

uint8_t OtaDataWrite(u32 Addr, u8*pdata, u16 len);
u8 OtaDataRead(u32 Addr, u8*pdata, u16 len);
void OtaFlashErase(u32 Addr);
#endif

void EfLogInit(void);
void EfLogRun(void);
void UsartFlashTest(void);




#endif


