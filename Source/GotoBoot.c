/******************************************************************************

                  版权所有 (C), 2016-2026, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : gotoBoot.c
  版 本 号   : 初稿
  作    者   : 李卫
  生成日期   : 2017年6月14日 星期三
  最近修改   :
  功能描述   : 完成清除boot标志及进入boot判断程序
  函数列表   :
  修改历史   :
  1.日    期   : 2017年6月14日 星期三
    作    者   : 李卫
    修改内容   : 创建文件

******************************************************************************/
#include "n32l40x.h"
#include <stdio.h>
#include <string.h>
#include "McuHal_N32L40X.h"
#include "n32l40x.h"
#include "gotoboot.h"
#include "DataFlash.h"
#include "SocCalc.h"
#include "Event.h"
#include "UartDebug.h"


volatile u8 BootCmdActive = 0;
volatile u8 bootrecount = 0;
volatile u8 bootrecount1 = 0;

#ifdef BWBOOT_JUDGE
static uint8_t  bootBuf[24];
#endif
static uint8_t  TBBootBuf[32];


volatile static uint8_t  bootRxCount = 0;
const uint8_t messageErrorInfo[]={0xF2,0x01,0xA0,0x00,0x01,0x00,0x55,0xAA,0xF1};
//const uint8_t messageOkInfo[]={0xF2,0x01,0x70,0x00,0x04,0x00,0x00,0x00,0x00,0x55,0xAA,0xF1};

volatile static uint8_t  GoBootFlag = 0;

#if(MUL_BAG_ENABLE == 1)
#define BOOT_GOTO_KEY		0xA478FECD
void BootLoaderActive(void)
{
	BootGotoFlag = BOOT_GOTO_KEY;
}
#endif
/*******************************************************************************/

/*******************************************************************************
 ** @ function name : BootloadSetStatus
 ** @ Description   : 设置boot状态
 ** @ Input param   : uint8_t value  
 ** @ Return Value  : 
*******************************************************************************/
void BootloadSetStatus(uint8_t value)
{
    GoBootFlag = value;
}

/*******************************************************************************
 ** @ function name : BootloadGetStatus
 ** @ Description   : 读取boot状态
 ** @ Input param   :   
 ** @ Return Value  : uint8_t 
*******************************************************************************/
uint8_t BootloadGetStatus(void)
{
	return GoBootFlag;
}
/*****************************************************************************
 函 数 名  : goto_boot
 功能描述  : 从串口0进入boot
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void Hosgoto_boot(void)     
{
    // 读取存储boot页的信息
	//DataFlashSystemRead();
    SocDataTimingSave();
    
	// 更改boot标识(位于页信息的头部 )
	SystemData.bootMark = FLASH_BOOT_BWUART;
	SystemData.UartNum = BOOT_UARTTB_FLAG;

    DataFlashSystemWrite();
	  DataFlashStoreWrite();
    
	Delay1ms(20);

	HwMcuReset();       // 软件复位
	// Trap the CPU
	while(1);

}

/*-在TBUart中判断-*/
void BootCmdCheck(unsigned char data)
{
	#if 0
	if((WorkMode == SLAVE_DIS) || (WorkMode == SLAVE_CHG))
		return;
	#endif

	if(bootrecount == 0x5a)
		return;

	if (data == 0xf1 && bootrecount <= 4)
    {
        bootrecount = 0;
        TBBootBuf[bootrecount] = data;
        bootrecount ++;
    }
    else if (data == 0xfa && bootrecount == 1)
    {
        TBBootBuf[bootrecount] = data;
        bootrecount ++;
    }
    else if (data == 0x70 && bootrecount == 2)
    {
        TBBootBuf[bootrecount] = data;
        bootrecount ++;
    }
    else if (data == 0x00 && bootrecount == 3)
    {
        TBBootBuf[bootrecount] = data;
        bootrecount ++;
    }
    else if (data == 0x0e && bootrecount == 4)
    {
        TBBootBuf[bootrecount] = data;
        bootrecount ++;
    }
    else if (bootrecount > 4 && bootrecount < 22)
    {
        TBBootBuf[bootrecount] = data;
        bootrecount ++;
        if (bootrecount >= 22)
        {
            bootrecount = 0x5a;
        }
    }
    else
    {
        //	if(bootrecount != 0x5a)
        bootrecount = 0;
    }
}
void HosBootJudge(void)
{
    u8 Error = 0;
    u32 filelen;
    u32 softver;
    u16 framlen;

	/*-Uart0 进入 boot -*/
    if (bootrecount == 0x5a)
    {
        //F1 FA 70 000E 00000200 0200 0001 0000 00000000 55AA F2
        bootrecount = 0;
        if ((TBBootBuf[21] == 0xf2) && (TBBootBuf[19] == 0x55) && (TBBootBuf[20] == 0xaa))
        {
            Error = 0;
            filelen =  TBBootBuf[5];
            filelen <<= 8;
            filelen +=  TBBootBuf[6];
            filelen <<= 8;
            filelen +=  TBBootBuf[7];
            filelen <<= 8;
            filelen +=  TBBootBuf[8];
            if (filelen > (2048*1024-FLASH_PAGE_SIZE*2))//FILELENMAX
                Error = 2;

            framlen =  TBBootBuf[9];//[5]
            framlen <<= 8;
            framlen +=  TBBootBuf[10];//[6]
            if (framlen > FRAMLENMAX)
                Error = 2;

            softver =  TBBootBuf[15];
            softver <<= 8;
            softver +=  TBBootBuf[16];
            softver <<= 8;
            softver +=  TBBootBuf[17];
            softver <<= 8;
            softver +=  TBBootBuf[18];
            if (softver != MAIN_BOOT_VERSION)
                Error = 4;
            if (Error == 0)
            {
#if 0            
                /* bootloader升级时打开主路输出给主机供电，关闭预充预放 */
                SET_PCHG_LOW();
                SET_PDISCH_LOW();

                /* config AFE: auto scan / select INT / clear status */
                trycnt = 0;
                do
                {
                    ret = AfeSetFet(BatStatus.Bit.Cmos*2 + BatStatus.Bit.Dmos);	// 转为自动扫描，确保前端能执行保护
                    trycnt++;
                    Delay1ms(10);
                }
                while (AFE_RET_OK != ret && trycnt < 10);
#endif
                Delay1ms(20);
//                SET_EFETC_HIGH();		// 打开前端AFE MOS驱动

                //f2 01 70 00 04  00000000 55 aa f1
                Hosgoto_boot();
            }
        }
#if 0		
		else if((TBBootBuf[21] == 0xf2) && (TBBootBuf[19] == 0xaa) && (TBBootBuf[20] == 0x55))//升级副包
		{
			BootSlaveFlag = 0x5A;

			memcpy((u8 *)(&PT_LongBuff[0]), (u8 *)(&BootBuf[0]), 22);

		    //发送数据
		    UART1_RxDisable();
		    Delay1ms(5);

		    for (i = 0; i < 22; i++)
		    {
		        Uart1SendByte(PT_LongBuff[i]);
		    }

		    Delay1ms(2);
		    UART1_RxEnable();

			memset(PT_LongBuff,0,1300);
			
		    for (i = 0; i < 32; i++)
		    {
		        TBBootBuf[i] = 0;
		    }
		}
#endif		
    }
}
#ifdef BWBOOT_JUDGE
/*****************************************************************************
 函 数 名  : BootGoto
 功能描述  : 设置BOOT标记，并进入boot引导
 输入参数  : void
 返 回 值  :
*****************************************************************************/
void BootGoto(void)				//此代码还可增加其他校验，保证程序准确运行
{
    
    // 读取存储boot页的信息
//	DataFlashSystemRead();
    SocDataTimingSave();
    
	// 更改boot标识(位于页信息的头部 )
	SystemData.bootMark = FLASH_BOOT_BWUART;
    SystemData.UartNum = BOOT_UARTBW_FLAG;
	
    DataFlashSystemWrite();
	  DataFlashStoreWrite();
    
	Delay1ms(20);

	HwMcuReset();       // 软件复位
	// Trap the CPU
	while(1);
}
void BootReceive(uint8_t rxData)  //引导接收判断函数
{
	//F1 FA 70 000E 00000200 0200 0001 0000 00000000 55AA F2
	if(rxData == 0xF1 && bootRxCount <= 4)
	{
		bootRxCount = 0;
		bootBuf[bootRxCount] = rxData;
		bootRxCount ++;
	}
	else if(rxData == 0xFA && bootRxCount == 1)
	{
		bootBuf[bootRxCount] = rxData;
		bootRxCount ++;
	}
	else if(rxData == 0x70 && bootRxCount == 2)
	{
		bootBuf[bootRxCount] = rxData;
		bootRxCount ++;
	}
	else if(rxData == 0x00 && bootRxCount == 3)
	{
		bootBuf[bootRxCount] = rxData;
		bootRxCount ++;
	}
	else if(rxData == 0x0E && bootRxCount == 4)
	{
		bootBuf[bootRxCount] = rxData;
		bootRxCount ++;
	}
	else if(bootRxCount > 4 && bootRxCount < 22)
	{
		bootBuf[bootRxCount] = rxData;
		bootRxCount ++;

		if(bootRxCount >= 22)
		{
			bootRxCount = 0x5A;
		}
	}
	else if(bootRxCount != 0x5A)
	{
		bootRxCount = 0;
	}
}

void BootJudge(void)
{
	uint8_t result = 0;
	uint16_t  framLength;
	uint32_t  fileLength;
	uint32_t  softwareVesion;

	if(bootRxCount == 0x5A)
	{
		//F1 FA 70 000E 00000200 0200 0001 0000 00000000 55AA F2
		bootRxCount = 0;

		if(bootBuf[21] == 0xF2 && bootBuf[19] == 0x55 && bootBuf[20] == 0xAA)
		{
			result = 0;
			fileLength = bootBuf[5];
			fileLength <<= 8;
			fileLength +=  bootBuf[6];
			fileLength <<= 8;
			fileLength +=  bootBuf[7];
			fileLength <<= 8;
			fileLength +=  bootBuf[8];

            /* 同步语音文件大小 */
			if(fileLength > (2048*1024-FLASH_PAGE_SIZE*2))	// file length max
			{
				result = 2;
			}

			framLength =  bootBuf[9];
			framLength <<= 8;
			framLength +=  bootBuf[10];

			if(framLength > 1024)					// fram size max
			{
				result = 3;
			}

			softwareVesion =  bootBuf[15];
			softwareVesion <<= 8;
			softwareVesion +=  bootBuf[16];
			softwareVesion <<= 8;
			softwareVesion +=  bootBuf[17];
			softwareVesion <<= 8;
			softwareVesion +=  bootBuf[18];

            // 非主板boot地址
			if(softwareVesion != MAIN_BOOT_VERSION)
			{
			    result = 4;
			}
			
			if(result == 0)
			{
				// F2 01 70 00 04 00000000 55 AA F1
				Delay1ms(10);	// waiting for transmit message information
				BootloadSetStatus(true);
			}
		}
	}
	
	if(BootloadGetStatus())
	{
		BootGoto();
	}
}
#endif
//#ifdef BOOTBWCANLOADER
void BwCanBootGoto(void)
{
	static u8 cnt = 0;
	
	if (IS_GOTO_BOOT_VALID())
	{
		cnt++;
		if(cnt < 3)			// 延时,等待CAN发送完数据再跳转
		{
			return;
		}
		cnt = 0;
		
		// 读取存储boot页的信息
		//DataFlashSystemRead();
	    SocDataTimingSave();
	    
		// 更改boot标识(位于页信息的头部 )
        UartPutStringTo((uint8_t*)"BWG PWBM="); UartPutInt32To((int32_t)DataFlashPowerDownSave.BootMark, 16); UartPutStringTo((uint8_t*)"\r\n"); UartStartDebug();
        if (DataFlashPowerDownSave.BootMark == FLASH_BOOT_KEY)
        {
			/* BW CAN upgrade: boot verifies with SwCrc32 */
			SystemData.bootMark = FLASH_BOOT_KEY;
			SystemData.UpgradeLen = DataFlashPowerDownSave.UpgradeLen;
			SystemData.UpgradeCrc = DataFlashPowerDownSave.UpgradeCrc;
        }
        else
        {
#ifdef EX_FLASH_OTA_FUNC
			SystemData.bootMark = EX_FLASH_BOOT_BWK;
#else
			SystemData.bootMark = FLASH_BOOT_BWCAN;
#endif
        }
		//SystemData.UartNum = BOOT_UARTTB_FLAG;
        SystemData.OTA_MOS_HoldStatus = 0x55;
	    DataFlashSystemWrite();
		  DataFlashStoreWrite();
	    
		Delay1ms(20);

		HwMcuReset();       // 软件复位
		// Trap the CPU
		while(1);
	}
}
//#endif
/*******************************************************************************
 ** @ function name : Bootload_WriteUpgradeMark
 ** @ Description   : boot标识更新
 ** @ Input param   : uint8_t mark  
 ** @ Return Value  : 
*******************************************************************************/
void Bootload_WriteUpgradeMark(void)
{
    /* 为了尽量不改动标准库代码，把中断向量表重定义放这里了,中断偏移16K(boot程序空间16K) */
    SCB->VTOR = (FLASH_BASE|(uint32_t)0x4000);
	Delay10us(10);
    // 读取存储boot页的信息
    
	DataFlashSystemRead();
	DFReadQR();
#if 0
	if(SystemData.productCode[0] == 'B' 
		&& SystemData.productCode[1] == 'W' 
		&& SystemData.productCode[28] == '1'
		&& SystemData.productCode[29] == '7'
		&& SystemData.productCode[30] == 'C'
		&& SystemData.productCode[31] == '0'
		&& (Check_QR == SystemData.checksum))
	{
		if(DFReadQR()==ERROR)
		{
			memcpy((uint8_t *)QRData.QR_Code, (uint8_t *)&SystemData.productCode, 32);
			DFWriteQR();
		}
	}
	else
	{
		if(DFReadQR()== SUCCESS)
		{
			memcpy((uint8_t *)SystemData.productCode, (uint8_t *)&QRData.QR_Code, 32);
		}
	}
	
    DataFlashSystemWrite();

	if(SystemData.bootMark== FLASH_BOOT_WORD)
	{
		SystemData.bootMark = 0xffffffff;
		SystemData.UartNum = 0xffffffff;
    	//DataFlashSystemWrite();
/*        if(!BatStatus.Bit.KeyOn)
		{
		   BatStatus.Bit.KeyOn = 1;
		   EventNormal();
        }*/		
	}
#endif	
}
