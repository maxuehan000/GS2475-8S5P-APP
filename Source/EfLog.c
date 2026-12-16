#include <stdlib.h>
#include <string.h>

//#include "McuHal.h"
//#include "user.h"
#include "EfLog.h"
#include "DataFlash.h"
#include "W25X40.h"

///////////////////////////////////////////////////////////// 
#ifdef EX_FLASH_OTA_FUNC



// 外挂flash-OTA升级的单Sector(4K)擦除(写入前必须先擦除)
void OtaFlashErase(u32 Addr)
{
	if(Addr%OTA_ERASE_SIZE == 0)			// 单次擦除最小Sector大小:4096 Byte(4K)  [实测: 3ms]
	{
		w25x40_flash_page_erase(OTA_DATA_FLASH_ADDR + Addr);
	}
}


// 外挂flash-OTA升级的数据保存(写入), len为256Byte整数倍, 最大4K
uint8_t OtaDataWrite(u32 Addr, u8*pdata, u16 len)
{
	u16 i;
	u16 dataSurplus;
	u16 pageMax;
    uint8_t ret = 1;
	
	dataSurplus = len%EXFLASH_PAGE_SIZE;		// 外挂flash最小写入page为:256Byte
	pageMax = len/EXFLASH_PAGE_SIZE;
	
	for(i=0; i<pageMax; i++)					// 按Page Program写入,一次256Byte [实测: 256Byte写入:5ms/ 2K写入总时长:41ms]
	{
		w25x40_flash_write((OTA_DATA_FLASH_ADDR + Addr + i*EXFLASH_PAGE_SIZE), (u8 *)pdata + i*EXFLASH_PAGE_SIZE, EXFLASH_PAGE_SIZE);
//	    w25x40_flash_write(0, (u8 *)pdata + i*EXFLASH_PAGE_SIZE, EXFLASH_PAGE_SIZE);

    }


	if(dataSurplus != 0)						// 尾数Data
	{
		w25x40_flash_write((OTA_DATA_FLASH_ADDR + Addr + pageMax*EXFLASH_PAGE_SIZE), ((u8 *)pdata + pageMax*EXFLASH_PAGE_SIZE), dataSurplus);
//		w25x40_flash_write(0, ((u8 *)pdata + pageMax*EXFLASH_PAGE_SIZE), dataSurplus);
	
    }
    return ret;
}

// 外挂flash-OTA升级的数据读取 ,len为256Byte整数倍, 最大4K
u8 OtaDataRead(u32 Addr, u8*pdata, u16 len)
{
	u16 i;
	u16 dataSurplus;
	u16 pageMax;
	
	dataSurplus = len%EXFLASH_PAGE_SIZE;		// 外挂flash最小读取page为:256Byte
	pageMax = len/EXFLASH_PAGE_SIZE;

	for(i=0; i<pageMax; i++)					// 按Page Program读取,一次256Byte [实测: 256Byte读取:1.8ms/ 2K读取总时长:14.5ms]
	{
		w25x40_flash_read((OTA_DATA_FLASH_ADDR + Addr + i*EXFLASH_PAGE_SIZE), (u8 *)pdata + i*EXFLASH_PAGE_SIZE, EXFLASH_PAGE_SIZE);
	}
	
	if(dataSurplus != 0)						// 尾数Data
	{
		w25x40_flash_read((OTA_DATA_FLASH_ADDR + Addr + pageMax*EXFLASH_PAGE_SIZE), ((u8 *)pdata + pageMax*EXFLASH_PAGE_SIZE), dataSurplus);
	}

    return 0;
}

#endif
/////////////////////////////////////////////////////////////////////


//void EfLogInit(void)
//{
//	static uint8_t read_data[10] = {0};
//	
//	w25x40_flash_unlock();							// 必须跟w25x40通讯一次，否则自耗电异常
//	
//	w25x40_DeviceID_Check();						// 必须跟w25x40通讯一次，否则自耗电异常
//	
////	w25x40_flash_unlock();
//	
//	w25x40_byte_read(0x00000000, &read_data[0], 4);
//	
//	if((read_data[0] == 0x5A) && (read_data[1] == 0xA5))
//	{
//		RunTime = BYTES_TO_INT(read_data[2],read_data[3]);
//	}
//	else
//	{
//		RunTime = 0;
//	}
//	
//	w25x40_write_enable();
////	w25x40_chip_erase();
//	w25x40_sector_erase(0);
//}

//void EfLogRun(void)
//{
//	if (!TimerEFDLogFlag)							// TickS:10ms
//	{
//		return;
//	}
//	TimerEFDLogFlag = 0;
//	
//	UsartFlashTest();
//}

//void UsartFlashTest(void)						// 10ms Ticks
//{
// 	static u8 WaitCnt = 0;
//	static u8 write_data[10] = {0};
//	static u8 Write_Flag = 0;
//	
//	
//	if(++WaitCnt < 60)							// 60*10ms
//	{
//		return;
//	}
//	WaitCnt = 0;
//	
//	if(Write_Flag == 1)							// 开机仅写入一次
//	{
//		return;
//	}
//	Write_Flag = 1;
//	
//	RunTime += 1;
//	if(RunTime > 100)
//	{
//		RunTime = 1;
//	}
//	
//	write_data[0] = 0x5A;
//	write_data[1] = 0xA5;
//	write_data[2] = (RunTime >> 8);
//	write_data[3] = (RunTime);
//	
//	w25x40_write_enable();
//	
//	w25x40_byte_write(0x00000000, &write_data[0], 4);
//}




