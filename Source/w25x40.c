#include "n32l40x.h"
#include "McuHal_N32L40X.h"
#include "SystemDefs.h"
#include "Board.h"
#include "W25X40.h"
#include "DataLog.h"

#define sFLASH_SPI                SPI1

#define sFLASH_SPI_SCK_PIN        W25_SPI_CLK_Pin 	/* P3 */
#define sFLASH_SPI_SCK_GPIO_PORT  W25_SPI_Port      /* GPIOB */

#define sFLASH_SPI_MISO_PIN       W25_SPI_MISO_Pin /* P04 */
#define sFLASH_SPI_MISO_GPIO_PORT W25_SPI_Port      /* GPIOB */

#define sFLASH_SPI_MOSI_PIN       W25_SPI_MOSI_Pin /* P5 */
#define sFLASH_SPI_MOSI_GPIO_PORT W25_SPI_Port      /* GPIOB */

#define sFLASH_CS_PIN             W25_SPI_CS_Pin 	/* P6 */
#define sFLASH_CS_GPIO_PORT       W25_SPI_Port      /* GPIOB */

#define SPI_NSS_START()     GPIO_ResetBits(sFLASH_CS_GPIO_PORT, sFLASH_CS_PIN)
#define SPI_NSS_STOP()      GPIO_SetBits(sFLASH_CS_GPIO_PORT, sFLASH_CS_PIN)


#define SPI_DELAY		2000
#define SPI_WAIT_CNT  2000
volatile uint8_t sflashSpiErr;
#define W25_SPI							SPI1
void SpiTranSport(u8 *TxBuf, u16 TxLen, u8 *RxBuf, u16 RxLen, u8 Continual)
{
	u8 ret = 0;
	u16 i, cnt;
	volatile u16 DataR;
	
	SPI_NSS_START();
	for(i=0; i<TxLen; i++)
	{
		cnt = 0;
		do
		{	
			cnt++;
			ret = SPI_I2S_GetStatus(W25_SPI, SPI_I2S_TE_FLAG);
		}
		while(ret==RESET && cnt<SPI_WAIT_CNT);
		SPI_I2S_TransmitData(W25_SPI, *(TxBuf+i));

		cnt = 0;
		do
		{
			cnt++;
			ret = SPI_I2S_GetStatus(W25_SPI, SPI_I2S_RNE_FLAG);
		}
		while(ret==RESET && cnt<SPI_WAIT_CNT);
		DataR = SPI_I2S_ReceiveData(W25_SPI);
	}

	for(i=0; i<RxLen; i++)
	{
		cnt = 0;
		do
		{
			cnt++;
			ret = SPI_I2S_GetStatus(W25_SPI, SPI_I2S_TE_FLAG);
		}
		while(ret==RESET && cnt<SPI_WAIT_CNT);
		SPI_I2S_TransmitData(W25_SPI, 0xFF);

		cnt = 0;
		do
		{
			cnt++;
			ret = SPI_I2S_GetStatus(W25_SPI, SPI_I2S_RNE_FLAG);
		}while(ret==RESET && cnt<SPI_WAIT_CNT);
		*(RxBuf+i) = SPI_I2S_ReceiveData(W25_SPI);
	}
	if (Continual == DISABLE)
	{
		SPI_NSS_STOP();
	}
}

#define W25X40_4K_ERASE  		0x20     // 4K block erase
#define W25X40_CHIP_RASE    	0x60     // chip erase
#define W25X40_SECTOR_ERASE    	0x20     // sector erase
#define W25X40_SECTOR_WRITE   	0x02     // page write
#define W25X40_SECTOR_READ   	0x0b     // page read

#define W25X40_WRITE_ENABLE     0x06     // write enable
#define W25X40_WRITE_DISABLE    0x04     // write disable
#define W25X40_STATUS_READ    	0x05     // read status
#define W25X40_STATUS_WRITE    	0x01     // write status

#define W25X40_POWER_DOWN		0xb9
#define W25X40_POWER_ON			0xab

#define STAUTS_BUSY_MASK			0x01
#define STATUS_WRITE_LATCH_MASK		0x02


//#define   W25X40_HW_UNLOCK()      SPI_WP_ON()
//#define   W25X40_HW_LOCK()        SPI_WP_OFF()

static u8  mcuerrcount;
#define READID					0x90
#define IDADDRESS				0x000000

uint8_t w25x40_DeviceID_Check(void)
{
	uint8_t TxBuffer[10] = {0};
    uint8_t RxBuffer[10] = {0};
	
	TxBuffer[0] = READID;
	TxBuffer[1] = IDADDRESS >> 16;
	TxBuffer[2] = IDADDRESS >> 8;
	TxBuffer[3] = IDADDRESS;
	
	TxBuffer[4] = 0xFF;
	TxBuffer[5] = 0xFF;

	SpiTranSport(TxBuffer, 6, RxBuffer, 6, DISABLE);
	
	if((RxBuffer[4] == 0xC4) && (RxBuffer[5] == 0x12))
	{
		return 0;
	}
	return 1;
}

uint8_t w25x40_read_status(uint8_t *status)
{   
    uint8_t TxBuffer[1];
    uint8_t RxBuffer[1];

    TxBuffer[0] = W25X40_STATUS_READ;
    RxBuffer[0] = 0;

    SpiTranSport(TxBuffer, 1, RxBuffer, 1, DISABLE);
    
    *status = RxBuffer[0];

    Delay10us(2);
    
	return 1; 
}

uint8_t w25x40_wait_wren_latch(void)   // 写使能后紧跟该函数
{
    uint16_t WaitCnt = 0;
    uint8_t status = 0;
	if(BatStatus.Bit.FlashErr)
       return 0;
    WaitCnt = 0;
    do
    {
        if (0 == w25x40_read_status(&status)) 
            return 0;
        if (status&STATUS_WRITE_LATCH_MASK)
            return 1;
        Delay1ms(1);
				HwClrWdt();
    }while(WaitCnt++ < SPIWAITOVER);  // 1ms*400
    if(WaitCnt >= SPIWAITOVER)
    {
        mcuerrcount ++;
        if(mcuerrcount > SPIERRCOUNT)
		if(BatStatus.Bit.FlashErr==0)
		{
			BatStatus.Bit.FlashErr = 1;
			//DataLogUpdata();   //可以不需要？因为意味着无法保存事件
		}	

    }
    Delay10us(2);

    return 0;
}

uint8_t w25x40_wait_ready(void)   //擦除及写操作后紧跟该函数
{
    uint16_t WaitCnt = 0;
    uint8_t status = 0;

    do
    {
        if (0 == w25x40_read_status(&status)) 
            return 0;
        if (0 == (status&STAUTS_BUSY_MASK))
            return 1;
        Delay1ms(1);
		HwClrWdt();
    }while(WaitCnt++ < SPIWAITOVER);  // 1ms*400

    Delay10us(2);

    return 0;
}

uint8_t w25x40_write_status(uint8_t status)
{ 
    uint8_t TxBuffer[2];
    uint8_t RxBuffer[1];

    TxBuffer[0] = W25X40_STATUS_WRITE;
    TxBuffer[1] = status;

    SpiTranSport(TxBuffer, 2, RxBuffer, 0, DISABLE);

    Delay10us(2);

    return w25x40_wait_ready();
}

uint8_t w25x40_write_enable(void)  // 写操作均需调用
{    
    uint8_t TxBuffer[1];
    uint8_t RxBuffer[1];

    TxBuffer[0] = W25X40_WRITE_ENABLE;

    SpiTranSport(TxBuffer, 1, RxBuffer, 0, DISABLE);

    Delay10us(2);

    return 1;
}

uint8_t w25x40_chip_erase(void)
{
    uint8_t TxBuffer[1];
    uint8_t RxBuffer[1];

    TxBuffer[0] = W25X40_CHIP_RASE;

    SpiTranSport(TxBuffer, 1, RxBuffer, 0, DISABLE);

    Delay10us(2);

    return 1;
}

uint8_t w25x40_sector_erase(uint32_t addr)
{ 
    uint8_t TxBuffer[4];
    uint8_t RxBuffer[1];

    TxBuffer[0] = W25X40_SECTOR_ERASE;
	TxBuffer[1]= addr>>16;   
    TxBuffer[2]= addr>>8;   
    TxBuffer[3]= addr;
    
    SpiTranSport(TxBuffer, 4, RxBuffer, 0, DISABLE);

    Delay10us(2);

    return 1;
}

uint8_t w25x40_byte_write(uint32_t addr, uint8_t *datas, uint16_t len)
{ 
    uint8_t TxBuffer[4];
    uint8_t RxBuffer[1];

    TxBuffer[0] = W25X40_SECTOR_WRITE;
	TxBuffer[1]= addr>>16;   
    TxBuffer[2]= addr>>8;   
    TxBuffer[3]= addr;

    SpiTranSport(TxBuffer, 4, RxBuffer, 0, ENABLE);
    SpiTranSport(datas, len, RxBuffer, 0, DISABLE);

    Delay10us(2);

    return 1;
}

uint8_t w25x40_byte_read(uint32_t addr, uint8_t *buf, uint16_t len)
{ 
	uint8_t TxBuffer[5];
//	uint8_t RxBuffer[1];

	TxBuffer[0] = W25X40_SECTOR_READ;	
	TxBuffer[1]= addr>>16;	 
	TxBuffer[2]= addr>>8;	
	TxBuffer[3]= addr;
	TxBuffer[4]= 0xFF;			//快速读，需要多读1字节
	
	SpiTranSport(TxBuffer, 5, buf, len, DISABLE);

	Delay10us(2);
	
	return 1;
}

uint8_t w25x40_flash_powerdown(void)
{
    uint8_t TxBuffer[1];
    uint8_t RxBuffer[1];

    TxBuffer[0] = W25X40_POWER_DOWN;

    SpiTranSport(TxBuffer, 1, RxBuffer, 0, DISABLE);

    Delay10us(2);

    return 1;
}

uint8_t w25x40_flash_poweron(void)
{
    uint8_t TxBuffer[1];
    uint8_t RxBuffer[1];

    TxBuffer[0] = W25X40_POWER_ON;

    SpiTranSport(TxBuffer, 1, RxBuffer, 0, DISABLE);

    Delay10us(2);

    return 1;
}

uint8_t w25x40_flash_read(uint32_t addr, uint8_t *buf, uint16_t len)
{   //假设len小于256，否则需要重写此代码，考虑地址非256整数倍及长度超256等逻辑
    u8 FlashReadCnt;

    FlashReadCnt = 0;
    do
    {
        if(w25x40_byte_read(addr, buf, len))
        { 
            break; 
        }
        else Delay1ms(1);
    }while(FlashReadCnt++ < SPIERRCOUNT); 

	Delay10us(2);
		
	return 1;
}

ErrorStatus w25x40_flash_write(uint32_t addr, uint8_t *buf, uint16_t len)
{
    //假设len小于256，否则需要重写此代码，考虑地址非256整数倍及长度超256等逻辑
    uint8_t FlashWriteCnt;
    ErrorStatus result;
    result = SUCCESS;
    if(BatStatus.Bit.FlashErr)
    {
        result = ERROR;
        return result;
    }
         

    if ((addr%FLASHMINSIZE) == 0)
    {
        w25x40_flash_page_erase(addr);
    }
    MCUFlashTimer++;    
    FlashWriteCnt = 0;
    do
    {
        w25x40_write_enable();

        w25x40_wait_wren_latch();

        if (w25x40_byte_write(addr, buf, len))
        {
            if(w25x40_wait_ready())
            {
                break; 
            }
        }
        Delay1ms(1);
    }while(FlashWriteCnt++ < SPIERRCOUNT);
    if(FlashWriteCnt >= SPIERRCOUNT)
    {
        mcuerrcount ++;
		MCUFlashErrTimer++;
        if(mcuerrcount > SPIERRCOUNT)
            if(BatStatus.Bit.FlashErr==0)
            {
                BatStatus.Bit.FlashErr = 1;
                result = ERROR;
                //DataLogUpdata();   //可以不需要？因为意味着无法保存事件
            }				
    }	
    return result;
} 

void w25x40_flash_chip_erase(void)
{
    uint8_t FlashEraseCnt;

    FlashEraseCnt = 0;
    do
    {
        w25x40_write_enable();

        w25x40_wait_wren_latch();

        if(w25x40_chip_erase())
        {
            if(w25x40_wait_ready())
                break; 
        }
        Delay1ms(1);
    }while(FlashEraseCnt++ < SPIERRCOUNT);  
} 

void w25x40_flash_page_erase(uint32_t addr)
{
    uint8_t FlashEraseCnt;
    FlashEraseCnt = 0;    
    do
    {
        w25x40_write_enable();

        w25x40_wait_wren_latch();

        if(w25x40_sector_erase(addr))
        {
            if(w25x40_wait_ready())
                break; 
        }
        Delay1ms(1);
    }while(FlashEraseCnt++ < SPIERRCOUNT);  
}

void w25x40_flash_lock(void)
{
    W25X40_HW_UNLOCK();   //允许写状态寄存器 
    
    w25x40_write_enable();

    w25x40_wait_wren_latch();

    w25x40_write_status(0x90);   //写保护启动

    W25X40_HW_LOCK();    //禁止写状态寄存器
}

void w25x40_flash_unlock(void)
{
    uint8_t status;
    uint16_t FlashUnlockCnt;
    if(BatStatus.Bit.FlashErr)
        return;	
    FlashUnlockCnt = 0;
    
    W25X40_HW_UNLOCK();   //允许写状态寄存器
    do
    {
        w25x40_write_enable();      //max 8ms        

        w25x40_wait_wren_latch();   //max 400ms

        w25x40_write_status(0x00);   //写保护关闭   //max 408ms

        if(w25x40_read_status(&status)==0) 
        {
        }
        else if((status&0x90)==0)
        {
            break;
        }
        Delay1ms(1);
    }while(FlashUnlockCnt++ < SPIWAITOVER/8);  // 3次解锁错误
    if(FlashUnlockCnt >= SPIWAITOVER/8)
    {
        mcuerrcount ++;
        if(mcuerrcount > SPIERRCOUNT)
        {
            if(BatStatus.Bit.FlashErr==0)
            {
               BatStatus.Bit.FlashErr = 1;
                //DataLogUpdata();   //可以不需要？因为意味着无法保存事件
            }
        }
    }    
    W25X40_HW_LOCK();    //禁止写状态寄存器
}

