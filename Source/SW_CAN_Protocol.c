#include <stdlib.h>
#include <string.h>

#include "SW_CAN_Protocol.h"
#include "AND_CAN_Protocol.h" 
//#include "EBike_CAN_COM.h"
#include "queue.h"
#include "dataflash.h"
#include "SocCalc.h"
#include "AfeFunctional.h"
#ifdef BOOTBWCANLOADER
#include "UpgradeCan.h"
#endif
#ifdef BWCANEXTID
#include "CanBW.h"
#include "CanUpgradeBW.h"
#endif
#include "SW_Protocol_CRC.h"
#include "gotoboot.h"
#include "BmsCtrl.h"
#include "SystemDefs.h"
#include "Event.h"
#include "CanApp.h"
#include "ParaPack.h"
#include "EfLog.h"

/***************define Tx Rx Message Queue****************/
queue SwRxQueue = queue(CanRxMessage, 32);
queue SwTxQueue = queue(CanTxMessage, 12);

#pragma pack(1)						// 按1字节对齐
typedef struct
{
	u8 SFunCode	: 8;
	u8 FunCode	: 8;
	u8 CmdCode	: 3;
	u8 DesID	: 5;
	u8 SouID	: 5;
	u8 Unused	: 3;	
}Sw_CO_ID;
typedef union
{
	u32 		ExtID;
	Sw_CO_ID	SwID;
}Sw_Can_ID;
#pragma pack()	

typedef enum
{
	ID_NULL = 0x00,
	ID_SENSOR = 0x01,
	ID_MOTOR_CONTROLER = 0x02,
	ID_MASTER_CONTROLER = 0x03,
	ID_DISPALY_EQUM = 0x04,
	ID_MASTER_PACK = 0x05,
	ID_SLAVER_PACK = 0x06,
	ID_CHARGER = 0x07,
	ID_ELEC_LOCKER = 0x08,
	ID_ATE = 0x1E,
	ID_BC = 0x1F			// broadcase
}ID_NODE;

typedef enum
{
	CMD_W_ONE_MSG = 0x00,
	CMD_R_ONE_MSG = 0x01,
	CMD_T_START = 0x02,
	CMD_T_RUNING = 0x03,
	CMD_T_END = 0x04,
	CMD_ACK_OK = 0x05,
	CMD_ACK_ERR = 0x06,
	CMD_REPORT_CB = 0x07
}CMD_CODE;

typedef enum
{
	FUN_BC = 0x10,
	FUN_OTA = 0x20,
	FUN_DISPALY_EQUM = 0x32,
	FUN_BMS = 0x33,
	FUN_CHARGER = 0x35,
}FUN_SW;

typedef enum
{
	SFUN_WARN_A = 0x00,
	SFUN_WARN_B = 0x01
}SUB_FUN_BC;

typedef enum
{
	SFUN_OTA_START = 0x00,
	SFUN_OTA_DONE = 0x01,
	SFUN_OTA_CANCEL = 0x02,
	SFUN_OTA_UPDATE = 0x03,
}SUB_FUN_OTA;

#define ID_BMS_NODE		ID_MASTER_PACK
#define ID_BMS_OTHER	ID_SLAVER_PACK

#define BMS_NODE_CB_TIME		(100/TIMEBASE_LOOP)		// 100ms
#define SW_DATA8_VALID_MARK		0x80

#define CANAPP_FUNC_REQ (0x600U)
#define CANAPP_FUNC_RES (0x580U)
#define CANAPP_NODE_ID (4U)

//static Sw_Can_ID	SwCanRxIDNow;
static CanRxMessage SwCanRxMsgNow;
uint32_t EX_Flash_ota_writeSize = 0;
//typedef struct
//{
//	volatile u8 TxPeriodTimer[4];
//	volatile u8 MsgAckTimer;
//	
//}Sw_CAN_Info;
//Sw_CAN_Info			SwCanInfo = {0};

/**************************hal layer**********************/
/* CAN波特率参数配置 */
#define  CAN_BAUDRATE_1M            1
#define  CAN_BAUDRATE_500K          2
#define  CAN_BAUDRATE_250K          3
#define  CAN_BAUDRATE_125K          4
#define  CAN_BAUDRATE               CAN_BAUDRATE_1M

#if(CAN_BAUDRATE==CAN_BAUDRATE_1M)
#define   CAN_BIT_RSJW              CAN_RSJW_1tq
#define   CAN_BIT_BS1               CAN_TBS1_5tq
#define   CAN_BIT_BS2               CAN_TBS2_2tq
#define   CAN_BAUDRATEPRESCALER     2 
#elif(CAN_BAUDRATE==CAN_BAUDRATE_500K)
#define   CAN_BIT_RSJW              CAN_RSJW_1tq
#define   CAN_BIT_BS1               CAN_TBS1_10tq
#define   CAN_BIT_BS2               CAN_TBS2_5tq
#define   CAN_BAUDRATEPRESCALER     2
#elif(CAN_BAUDRATE==CAN_BAUDRATE_250K)
#define   CAN_BIT_RSJW              CAN_RSJW_1tq
#define   CAN_BIT_BS1               CAN_TBS1_13tq
#define   CAN_BIT_BS2               CAN_TBS2_2tq
#define   CAN_BAUDRATEPRESCALER     4 
#elif(CAN_BAUDRATE==CAN_BAUDRATE_125K)
#define   CAN_BIT_RSJW              CAN_RSJW_1tq
#define   CAN_BIT_BS1               CAN_TBS1_10tq
#define   CAN_BIT_BS2               CAN_TBS2_5tq
#define   CAN_BAUDRATEPRESCALER     8
#endif
void CanGwOta_Init(void);

void CAN_Filter_Init(void)
{
    CAN_FilterInitType CAN_FilterInitStructure;
    u32 data;

#if 1
    /* CAN filter init */  
	/*       5  | 5   3    |  8 | 8       3
		    SID  DID CMD     FUN  SFUN   IDE=1|RTR=0|0
		SID:04/05/06/07  1E
		DID:05/06        1F
	*/
    CAN_FilterInitStructure.Filter_Mode           = CAN_Filter_IdMaskMode;//采用标识符掩码模式
    CAN_FilterInitStructure.Filter_Scale          = CAN_Filter_32bitScale;//32位过滤器
    CAN_FilterInitStructure.Filter_Act            = ENABLE;//启用过滤器
    
    CAN_FilterInitStructure.Filter_Num            = 0;     //挑选了第 0 个过滤器组
    //data = CANAPP_FUNC_REQ|CANAPP_NODE_ID;
    CAN_FilterInitStructure.Filter_HighId         = (0x0700 << 5) & 0xFFFF;//标准帧ID高16位
    CAN_FilterInitStructure.Filter_LowId          = 0x0000;                 // 标准帧ID低16位
    CAN_FilterInitStructure.FilterMask_HighId     = (0x07F0 << 5) & 0xFFFF;  // 掩码高16位，0x07F0表示只对高7位精确匹配
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;  // 掩码低16位    
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;    
    CAN_InitFilter(&CAN_FilterInitStructure);    

    CAN_FilterInitStructure.Filter_Num            = 1;
    CAN_FilterInitStructure.Filter_HighId         = (0x0600 << 5) & 0xFFFF;
    CAN_FilterInitStructure.Filter_LowId          = 0x00;//0x0004;				
    CAN_FilterInitStructure.FilterMask_HighId     = (0x0780 << 5) & 0xFFFF;//掩码高16位，0x0700表示只对高4位精确匹配
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;  // 掩码低16位     
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO1;    
    CAN_InitFilter(&CAN_FilterInitStructure);

    CAN_FilterInitStructure.Filter_Num            = 2;
    CAN_FilterInitStructure.Filter_HighId         = (0x0010 << 5) & 0xFFFF;
    CAN_FilterInitStructure.Filter_LowId          = 0x00;//0x0004;				
    CAN_FilterInitStructure.FilterMask_HighId     = (0x07C0 << 5) & 0xFFFF;//掩码高16位，0x0700表示只对高5位精确匹配
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;  // 掩码低16位     
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;    
    CAN_InitFilter(&CAN_FilterInitStructure);	
     CAN_FilterInitStructure.Filter_Num            = 3;
    CAN_FilterInitStructure.Filter_HighId         = (0x0700 << 5) & 0xFFFF;
    CAN_FilterInitStructure.Filter_LowId          = 0x00;//0x0004;				
    CAN_FilterInitStructure.FilterMask_HighId     = (0x07F0 << 5) & 0xFFFF;//掩码高16位，0x0700表示只对高5位精确匹配
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;  // 掩码低16位     
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;    
    CAN_InitFilter(&CAN_FilterInitStructure);	
/*
    CAN_FilterInitStructure.Filter_Mode           = CAN_Filter_IdListMode; //扩展帧CAN
    data = (0x04028000<<3)|0x04;	// UPDATA_DATA_EID 扩展帧长度为29位左移3位 或0x04设置IDE标识符扩展位和RTR
    CAN_FilterInitStructure.Filter_Num            = 2;
    CAN_FilterInitStructure.Filter_HighId         = data>>16;			//高16位
    CAN_FilterInitStructure.Filter_LowId          = data;				// IDE=1|RTR=0|0 

    data = (0x05020000<<3)|0x04;	// UPDATA_DATA_EID      0x05020000准备第二个要匹配的扩展帧CAN标识符
    CAN_FilterInitStructure.FilterMask_HighId     = data>>16;
    CAN_FilterInitStructure.FilterMask_LowId      = data;    
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO1;    
    CAN_InitFilter(&CAN_FilterInitStructure);
*/    
#ifdef BWCANEXTID
    data = (BW_ID_EXT_PC<<3)|0x04;	// BW protocol
    CAN_FilterInitStructure.Filter_Num            = 4;
    CAN_FilterInitStructure.Filter_HighId     = data>>16;
    CAN_FilterInitStructure.Filter_LowId      = data;  
    CAN_FilterInitStructure.FilterMask_HighId  = (0x1FFFF7FF >> 16) & 0xFFFF;
    CAN_FilterInitStructure.FilterMask_LowId   = 0x1FFFF7FF & 0xFFFF;
#endif		
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;    
    CAN_InitFilter(&CAN_FilterInitStructure);
  
    /* IT Configuration for CAN */
    CAN_INTConfig(SW_CAN_DEV, CAN_INT_FMP0, ENABLE);
    CAN_INTConfig(SW_CAN_DEV, CAN_INT_FMP1, ENABLE);

#else    
    /* 不过滤ID的设置 */ 
	CAN_FilterInitStructure.Filter_Num            = 0;
	CAN_FilterInitStructure.Filter_Mode           = CAN_Filter_IdMaskMode;
	CAN_FilterInitStructure.Filter_Scale          = CAN_Filter_32bitScale;
	CAN_FilterInitStructure.Filter_HighId         = 0;
	CAN_FilterInitStructure.Filter_LowId          = 0;
	CAN_FilterInitStructure.FilterMask_HighId     = 0;
	CAN_FilterInitStructure.FilterMask_LowId      = 0;
	CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
	CAN_FilterInitStructure.Filter_Act            = ENABLE;
	//CAN_FilterInitStructure.Filter_HighId = 0x555;
	//CAN_FilterInitStructure.Filter_LowId = 0x555;	
	CAN_InitFilter(&CAN_FilterInitStructure);
	CAN_INTConfig(SW_CAN_DEV, CAN_INT_FMP0, ENABLE);
#endif
}

/**
 * @brief  CAN Interrupt Configures .
 */
void CAN_NVIC_Config(void)
{
    NVIC_InitType NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel                   = CAN_RX0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = CAN_RX1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void CAN_RX0_IRQHandler(void)
{  
	CanRxMessage RxMsg;

	CAN_ReceiveMessage(SW_CAN_DEV, CAN_FIFO0, &RxMsg);
	queue_push_back(SwRxQueue, &RxMsg);
}
void CAN_RX1_IRQHandler(void)
{   
	CanRxMessage RxMsg;

	CAN_ReceiveMessage(SW_CAN_DEV, CAN_FIFO1, &RxMsg);
	queue_push_back(SwRxQueue, &RxMsg);   
}

void SwHwCanInit(void)
{
    CAN_InitType CAN_InitStructure;
     /* Struct init*/
    CAN_InitStruct(&CAN_InitStructure);
    
    /* enable CAN clk */
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_CAN, ENABLE);
    
    /* CAN register deinit */
    CAN_DeInit(SW_CAN_DEV);  
    
    /* CAN cell init */
    CAN_InitStructure.TTCM              = DISABLE;
    CAN_InitStructure.ABOM              = ENABLE;
    CAN_InitStructure.AWKUM             = DISABLE;
    CAN_InitStructure.NART              = DISABLE;		// DISABLE
    CAN_InitStructure.RFLM              = DISABLE;
    CAN_InitStructure.TXFP              = ENABLE;
    CAN_InitStructure.OperatingMode     = CAN_Normal_Mode;
#ifdef CAN_LOOP
    CAN_InitStructure.OperatingMode     = CAN_LoopBack_Mode;
#endif
    CAN_InitStructure.RSJW              = CAN_BIT_RSJW;
    CAN_InitStructure.TBS1              = CAN_BIT_BS1;
    CAN_InitStructure.TBS2              = CAN_BIT_BS2;
    CAN_InitStructure.BaudRatePrescaler = CAN_BAUDRATEPRESCALER;
    /*Initializes the CAN */
    CAN_Init(SW_CAN_DEV, &CAN_InitStructure);
    
    CAN_Filter_Init();
    
    CAN_NVIC_Config(); 
		
	CanApp_Init();
#ifdef BOOTGWOTA		
	CanGwOta_Init();
#endif
}
#if 0
void SwCanTimeBaseCallBack(void)
{
	SwCanInfo.TxPeriodTimer[0]++;
	SwCanInfo.TxPeriodTimer[1]++;
	SwCanInfo.TxPeriodTimer[2]++;
	SwCanInfo.TxPeriodTimer[3]++;
	if (SwCanInfo.MsgAckTimer)
	{
		SwCanInfo.MsgAckTimer--;
	}
}

void SwCanTimeBaseReset(void)
{
	SwCanInfo.TxPeriodTimer[0] = 0;
	SwCanInfo.TxPeriodTimer[1] = 0;
	SwCanInfo.TxPeriodTimer[2] = 0;
	SwCanInfo.TxPeriodTimer[3] = 0;
	SwCanInfo.MsgAckTimer = 0;
}
#endif
uint16_t CheckSum_CheckMemory(uint32_t checkAddr, uint32_t length)
{
    uint16_t crc_value = 0x0000;   
    uint16_t crc_byte;
    uint8_t *pos;

    pos = (uint8_t *)checkAddr;
    while (length--)     
    {  
        crc_byte = *pos++;  
        crc_value += crc_byte;
    }  
    return (crc_value) ;  
}

#ifdef SW_OTA_FUNC	

#define OTA_FW_KEY_OFFSET		0x4000

const u32 OTA_FW_KEY[2] \
		__attribute__((at(FLASH_BASE_ADDR+BOOT_LOADER_SIZE+OTA_FW_KEY_OFFSET)))\
		= {0xEE22DD33, 0xCC44BB55};

#define OTA_FLASH_BASE_ADDR		UPDATE_BASE_ADDR

#define OTA_BUF_ITR_TIME		200			// unit:ms
#define OTA_BOOT_TIME			3000
#define OTA_SILENT_MAX_TIME		(10UL*60*1000)
#define OTA_COM_TO_MAX_TIME		(1000*10)
#define OTA_OK_BC_PERIOD		50
#define OTA_OK_BC_TIMES			10

#define OTA_PACK_LEN			8
#define OTA_FW_MAX_LEN			UPDATE_FILE_MAX_LEN
#define OTA_FW_MIN_LEN			(OTA_FW_KEY_OFFSET+8)
#define OTA_BUF_LEN				1024
#define OTA_BUF_MAX_NUM			(OTA_FW_MAX_LEN/OTA_BUF_LEN)
#define OTA_PACK_MAX_NUM		(OTA_BUF_LEN/OTA_PACK_LEN)
#pragma pack(4)						// 按4字节对齐
u8 Ota2FlashBuf[OTA_BUF_LEN];
#pragma pack()						// 取消4字节对齐
typedef enum
{
	OTA_NULL,
	OTA_START,
	OTA_TRANS,
	OTA_CRC,
	OTA_END,
	OTA_CANCEL,
	OTA_BOOT,
	OTA_SUCCESS
}OTA_Step_E;
typedef struct
{
	u8  Step;
	u8  F2BMaxIndex;		// the max index of file 2 buf
	u8  F2PLastIndex;		// the last index of file 2 pack
	u8  F2PLastBytes;		// the last bytes of file 2 pack
	u32 FileLen;
	u32 FileCrc;
	u32 FileCheck;
	u8* Buf;
	u8  BufIndex;
	u8  PackIndex;
	u8  FileErr;
	u8  OtaID;
	u32 BufCrc;	
	u32 SilentTimer;
	u16 OutTimer;
}OTA_Info_S;

static OTA_Info_S	OtaInfo = 
{
	.Step = OTA_NULL,
	.Buf = Ota2FlashBuf,
	.BufIndex = 0,
	.PackIndex = 0,
	.SilentTimer = 0,
	.OutTimer = 0
};

void SwOTATransmitProcess(void)
{
	CanTxMessage TxMsg;
	Sw_Can_ID TxID;
	static u16 TxTimer = 0;
	u32 FwCrcCal, FwCrcVer;
	
	if (EbikeOtaState == STA_OTA_BOOT)
	{
		EbikeOtaState = STA_OTA_NULL;
		OtaInfo.Step = OTA_SUCCESS;
		OtaInfo.BufIndex = 0;
		OtaInfo.PackIndex = 0;
		TxTimer = (u32)OTA_OK_BC_PERIOD*OTA_OK_BC_TIMES + 5;
	}

	if (OtaInfo.SilentTimer > 0)
	{
		OtaInfo.SilentTimer--;
		if (OtaInfo.SilentTimer == 0)
		{	
			OtaInfo.Step = OTA_NULL;
			OtaInfo.BufIndex = 0;
			OtaInfo.PackIndex = 0;
			EbikeOtaState = STA_OTA_NULL;
		}
	}

	if (OtaInfo.OutTimer > 0)
	{
		OtaInfo.OutTimer--;
		if (OtaInfo.OutTimer == 0)
		{	
			OtaInfo.Step = OTA_NULL;
			OtaInfo.BufIndex = 0;
			OtaInfo.PackIndex = 0;
			EbikeOtaState = STA_OTA_NULL;
		}
	}

	switch (OtaInfo.Step)
	{
		case OTA_NULL:
			break;
			
		case OTA_START:			
			break;

		case OTA_TRANS:
			break;

		case OTA_CRC:
			if ( (OTA_FW_KEY[0] == *((volatile u32*)(OTA_FLASH_BASE_ADDR+OTA_FW_KEY_OFFSET))) 
				&& (OTA_FW_KEY[1] == *((volatile u32*)(OTA_FLASH_BASE_ADDR+OTA_FW_KEY_OFFSET+4))) )
			{
				OtaInfo.FileErr = 0;
			}
			else
			{
				OtaInfo.FileErr = 1;
			}
			
			HwClrWdt();
			FwCrcCal = SwCrc32(0xFFFFFFFF, (u8*)OTA_FLASH_BASE_ADDR, OtaInfo.FileLen-4);
			HwClrWdt();
			FwCrcVer = *((volatile u8*)(OTA_FLASH_BASE_ADDR+OtaInfo.FileLen-4));
			FwCrcVer <<= 8;
			FwCrcVer |= *((volatile u8*)(OTA_FLASH_BASE_ADDR+OtaInfo.FileLen-3));
			FwCrcVer <<= 8;
			FwCrcVer |= *((volatile u8*)(OTA_FLASH_BASE_ADDR+OtaInfo.FileLen-2));
			FwCrcVer <<= 8;
			FwCrcVer |= *((volatile u8*)(OTA_FLASH_BASE_ADDR+OtaInfo.FileLen-1));
			if (FwCrcCal != FwCrcVer)
			{
				OtaInfo.FileErr = 1;
			}
			
			OtaInfo.FileCheck = SwCrc32(FwCrcCal, (u8*)(OTA_FLASH_BASE_ADDR+OtaInfo.FileLen-4), 4);
			
			OtaInfo.Step = OTA_END;
			break;
			
		case OTA_END:
			if (++TxTimer%100 == 0)
			{
				TxID.SwID.SouID = ID_BMS_NODE;
				TxID.SwID.DesID = OtaInfo.OtaID;
				TxID.SwID.FunCode = FUN_OTA;
				TxID.SwID.SFunCode = SFUN_OTA_UPDATE;
				TxID.SwID.CmdCode = CMD_W_ONE_MSG;

				TxMsg.ExtId = TxID.ExtID;
				TxMsg.StdId = 0;		
				TxMsg.IDE = CAN_ID_EXT;
				TxMsg.RTR = CAN_RTRQ_DATA;
				TxMsg.DLC = 8;
				TxMsg.Data[0] = (u8)(OTA_BOOT_TIME>>16);
				TxMsg.Data[1] = (u8)(OTA_BOOT_TIME>>8);
				TxMsg.Data[2] = (u8)(OTA_BOOT_TIME>>0);
				TxMsg.Data[3] = (u8)(OtaInfo.FileCheck>>24);
				TxMsg.Data[4] = (u8)(OtaInfo.FileCheck>>16);
				TxMsg.Data[5] = (u8)(OtaInfo.FileCheck>>8);
				TxMsg.Data[6] = (u8)(OtaInfo.FileCheck>>0);
				TxMsg.Data[7] = OtaInfo.FileErr;
				queue_push_back(SwTxQueue, &TxMsg);				
			}
			break;

		case OTA_BOOT:
			break;

		case OTA_SUCCESS:
			if (TxTimer%OTA_OK_BC_PERIOD == 2)
			{
				TxID.SwID.SouID = ID_BMS_NODE;
				TxID.SwID.DesID = ID_BC;
				TxID.SwID.FunCode = FUN_OTA;
				TxID.SwID.SFunCode = SFUN_OTA_DONE;
				TxID.SwID.CmdCode = CMD_REPORT_CB;

				TxMsg.ExtId = TxID.ExtID;
				TxMsg.StdId = 0;		
				TxMsg.IDE = CAN_ID_EXT;
				TxMsg.RTR = CAN_RTRQ_DATA;
				TxMsg.DLC = 4;
				TxMsg.Data[0] = (u8)(SystemData.UpgradeCrc>>24);
				TxMsg.Data[1] = (u8)(SystemData.UpgradeCrc>>16);
				TxMsg.Data[2] = (u8)(SystemData.UpgradeCrc>>8);
				TxMsg.Data[3] = (u8)(SystemData.UpgradeCrc>>0);
				queue_push_back(SwTxQueue, &TxMsg);				
			}
			if (TxTimer > 0)
			{
				TxTimer--;
			}
			else
			{
				OtaInfo.Step = OTA_NULL;
			}
			break;

		default:
			break;
	}
}

u8 SwOTAReceiveProcess(void)
{
	CanTxMessage TxMsg;
	Sw_Can_ID TxID;
	u16 Data16;

	if (OtaInfo.OutTimer > 0)
	{
		if ( (SwCanRxIDNow.SwID.DesID==ID_BC) 
			&& (SwCanRxIDNow.SwID.CmdCode>=CMD_T_START)
			&& (SwCanRxIDNow.SwID.CmdCode<=CMD_T_END) )
		{
			OtaInfo.OutTimer = OTA_COM_TO_MAX_TIME;
		}
	}

	/* 非传输帧/结束帧，功能码和子功能码核对 */
	if (OtaInfo.Step != OTA_TRANS)
	{
		if ( (SwCanRxIDNow.SwID.FunCode!=FUN_OTA)
			|| (SwCanRxIDNow.SwID.SFunCode>SFUN_OTA_UPDATE) )
		{
			return 0;
		}
	}
	/* 传输帧/结束帧，命令码核对 */
	else
	{
		if ( (SwCanRxIDNow.SwID.CmdCode!=CMD_T_RUNING) 
			&& (SwCanRxIDNow.SwID.CmdCode!=CMD_T_END)
			&& ((SwCanRxIDNow.SwID.FunCode!=FUN_OTA) || (SwCanRxIDNow.SwID.SFunCode>SFUN_OTA_UPDATE)) )
		{
			return 0;
		}
	}

	/* set tx msg default type */
	TxMsg.StdId = 0;		
	TxMsg.IDE = CAN_ID_EXT;
	TxMsg.RTR = CAN_RTRQ_DATA;
	TxMsg.DLC = 8;
	TxID.ExtID = SwCanRxIDNow.ExtID;
	TxID.SwID.SouID = ID_BMS_NODE;
	TxID.SwID.DesID = ID_BC;
	TxID.SwID.CmdCode = CMD_ACK_OK;
	TxMsg.ExtId = TxID.ExtID;

	/* OTA_CANCEL process */
	if ( (SwCanRxIDNow.SwID.CmdCode==CMD_REPORT_CB)
		&& (SwCanRxIDNow.SwID.FunCode==FUN_OTA)
		&& (SwCanRxIDNow.SwID.SFunCode==SFUN_OTA_CANCEL) )
	{	
		/* exit silent and update reset */		
		EbikeOtaState = STA_OTA_NULL;
		OtaInfo.SilentTimer = 0;
		OtaInfo.OutTimer = 0;
		OtaInfo.Step = OTA_NULL;
		OtaInfo.BufIndex = 0;
		OtaInfo.PackIndex = 0;
		return 1;	// not reply
	}

	/* OTA_DONE process */
	if ( (SwCanRxIDNow.SwID.CmdCode==CMD_REPORT_CB)
		&& (SwCanRxIDNow.SwID.FunCode==FUN_OTA)
		&& (SwCanRxIDNow.SwID.SFunCode==SFUN_OTA_DONE) )
	{	
		/* exit silent and update reset */		
		EbikeOtaState = STA_OTA_NULL;
		OtaInfo.SilentTimer = 0;
		OtaInfo.OutTimer = 0;
		OtaInfo.Step = OTA_NULL;
		OtaInfo.BufIndex = 0;
		OtaInfo.PackIndex = 0;
		return 1;	// not reply
	}

	/* OTA_BOOT process */
	if ( (SwCanRxIDNow.SwID.FunCode==FUN_OTA)
		&& (SwCanRxIDNow.SwID.SFunCode==SFUN_OTA_UPDATE) 
		&& (OtaInfo.Step==OTA_END) )
	{	
		if (SwCanRxIDNow.SwID.CmdCode == CMD_ACK_OK)
		{
			OtaInfo.Step = OTA_BOOT;
		}
		else
		{
			OtaInfo.Step = OTA_CANCEL;
		}
		if ( (OtaInfo.FileCrc==OtaInfo.FileCheck)
			&& (OtaInfo.FileErr==0)
			&& (SwCanRxIDNow.SwID.CmdCode==CMD_ACK_OK) )
		{
			// goto boot
            SET_BOOT_ENABLE();
            SystemData.bootMark = FLASH_BOOT_OTACAN;
			SystemData.UpgradeLen = OtaInfo.FileLen;
			SystemData.UpgradeCrc = OtaInfo.FileCrc;
		}
		return 1;	// not reply
	}

	/* OTA_NULL to START process */
	if ( (SwCanRxIDNow.SwID.CmdCode==CMD_T_START)
		&& (SwCanRxIDNow.SwID.FunCode==FUN_OTA)
		&& (SwCanRxIDNow.SwID.SFunCode==SFUN_OTA_START) )
	{	
		OtaInfo.SilentTimer = OTA_SILENT_MAX_TIME;
		OtaInfo.OutTimer = OTA_COM_TO_MAX_TIME;
		OtaInfo.OtaID = SwCanRxIDNow.SwID.SouID;
		OtaInfo.BufIndex = 0;
		OtaInfo.PackIndex = 0;
		EbikeOtaState = STA_OTA_RUNNING;
		
		if (SwCanRxMsgNow.Data[0] != ID_BMS_NODE)
		{
			/* reply and do silent */						
			TxMsg.DLC = 0;			
		}
		else
		{
			OtaInfo.FileLen = SwCanRxMsgNow.Data[1];
			OtaInfo.FileLen <<= 8;
			OtaInfo.FileLen |= SwCanRxMsgNow.Data[2];
			OtaInfo.FileLen <<= 8;
			OtaInfo.FileLen |= SwCanRxMsgNow.Data[3];
			
			OtaInfo.FileCrc = SwCanRxMsgNow.Data[4];
			OtaInfo.FileCrc <<= 8;
			OtaInfo.FileCrc |= SwCanRxMsgNow.Data[5];
			OtaInfo.FileCrc <<= 8;
			OtaInfo.FileCrc |= SwCanRxMsgNow.Data[6];
			OtaInfo.FileCrc <<= 8;
			OtaInfo.FileCrc |= SwCanRxMsgNow.Data[7];

			OtaInfo.F2BMaxIndex = (OtaInfo.FileLen+OTA_BUF_LEN-1)/OTA_BUF_LEN - 1;
			Data16 = (u16)(OtaInfo.FileLen - (u32)OTA_BUF_LEN*OtaInfo.F2BMaxIndex);
			OtaInfo.F2PLastIndex = (Data16 + 4 + OTA_PACK_LEN-1)/OTA_PACK_LEN - 1;
			OtaInfo.F2PLastBytes = Data16 % OTA_PACK_LEN;
			
			OtaInfo.Step = OTA_TRANS;

			if ((OtaInfo.FileLen>=OTA_FW_MIN_LEN) && (OtaInfo.FileLen<=OTA_FW_MAX_LEN))
			{
				TxMsg.DLC = 5;
				TxMsg.Data[0] = (u8)(OTA_BUF_LEN>>8);
				TxMsg.Data[1] = (u8)(OTA_BUF_LEN>>0);						
				TxMsg.Data[2] = (u8)(OTA_BUF_ITR_TIME>>8);
				TxMsg.Data[3] = (u8)(OTA_BUF_ITR_TIME>>0);
				TxMsg.Data[4] = OtaInfo.BufIndex;
			}
			else
			{
				TxID.SwID.CmdCode = CMD_ACK_ERR;
				TxMsg.ExtId = TxID.ExtID;
				TxMsg.DLC = 2;
				if (OtaInfo.FileLen > OTA_FW_MAX_LEN)
				{
					TxMsg.Data[0] = 0x03;		// 空间不足
					TxMsg.Data[1] = 0x30;		
				}
				else
				{
					TxMsg.Data[0] = 0x0E;		// 升级包异常
					TxMsg.Data[1] = 0xE0;
				}
			}					
		}
		queue_push_back(SwTxQueue, &TxMsg);
		return 1;
	}	

	/* OTA_TRANS process */
	if ( (OtaInfo.Step==OTA_TRANS)
		&& (SwCanRxIDNow.SwID.CmdCode==CMD_T_RUNING || SwCanRxIDNow.SwID.CmdCode==CMD_T_END) )
	{
		if ( (SwCanRxIDNow.SwID.FunCode<OtaInfo.BufIndex)
			&& (SwCanRxIDNow.SwID.SFunCode==0) )
		{
			OtaInfo.BufIndex = SwCanRxIDNow.SwID.FunCode;		// 数据重发，回退处理
		}
		
		if (SwCanRxIDNow.SwID.FunCode >= OTA_BUF_MAX_NUM)
		{
			// error
			TxID.SwID.CmdCode = CMD_ACK_ERR;
			TxMsg.ExtId = TxID.ExtID;
			TxMsg.DLC = 2;
			TxMsg.Data[0] = 0x07;		// 写入参数过大
			TxMsg.Data[1] = 0x70;
			queue_push_back(SwTxQueue, &TxMsg);
		}
		else if ( (SwCanRxIDNow.SwID.FunCode!=OtaInfo.BufIndex)
				 || (SwCanRxIDNow.SwID.SFunCode>OTA_PACK_MAX_NUM) )
		//		 || (SwCanRxIDNow.SwID.SFunCode!=OtaInfo.PackIndex) )
		{
			// error
			TxID.SwID.CmdCode = CMD_ACK_ERR;
			TxMsg.ExtId = TxID.ExtID;
			TxMsg.DLC = 2;
			TxMsg.Data[0] = 0x0B;		// 操作条件不满足
			TxMsg.Data[1] = 0xB0;
			queue_push_back(SwTxQueue, &TxMsg);
		}
		else if ( ((SwCanRxIDNow.SwID.FunCode<OtaInfo.F2BMaxIndex) && (SwCanRxIDNow.SwID.SFunCode<OTA_PACK_MAX_NUM))
				|| ((SwCanRxIDNow.SwID.FunCode==OtaInfo.F2BMaxIndex) && (SwCanRxIDNow.SwID.SFunCode<OtaInfo.F2PLastIndex)) )
		{
			OtaInfo.PackIndex = SwCanRxIDNow.SwID.SFunCode;
			memcpy(&OtaInfo.Buf[(u16)OtaInfo.PackIndex*OTA_PACK_LEN], SwCanRxMsgNow.Data, 8);
		}
		else
		{
			OtaInfo.PackIndex = SwCanRxIDNow.SwID.SFunCode;
			if (SwCanRxIDNow.SwID.FunCode < OtaInfo.F2BMaxIndex)
			{
				Data16 = OTA_BUF_LEN;
				OtaInfo.BufCrc = SwCanRxMsgNow.Data[0];
				OtaInfo.BufCrc <<= 8;
				OtaInfo.BufCrc |= SwCanRxMsgNow.Data[1];
				OtaInfo.BufCrc <<= 8;
				OtaInfo.BufCrc |= SwCanRxMsgNow.Data[2];
				OtaInfo.BufCrc <<= 8;
				OtaInfo.BufCrc |= SwCanRxMsgNow.Data[3];
			}
			else
			{
				Data16 = (u16)OtaInfo.PackIndex*OTA_PACK_LEN;
				for(u8 i=0; i<OtaInfo.F2PLastBytes; i++)
				{
					OtaInfo.Buf[Data16 + i] = SwCanRxMsgNow.Data[i];
				}
				
				Data16 += OtaInfo.F2PLastBytes;
				OtaInfo.BufCrc = SwCanRxMsgNow.Data[OtaInfo.F2PLastBytes+0];
				OtaInfo.BufCrc <<= 8;
				OtaInfo.BufCrc |= SwCanRxMsgNow.Data[OtaInfo.F2PLastBytes+1];
				OtaInfo.BufCrc <<= 8;
				OtaInfo.BufCrc |= SwCanRxMsgNow.Data[OtaInfo.F2PLastBytes+2];
				OtaInfo.BufCrc <<= 8;
				OtaInfo.BufCrc |= SwCanRxMsgNow.Data[OtaInfo.F2PLastBytes+3];
			}

			if (OtaInfo.BufCrc == SwCrc32(0xFFFFFFFF, OtaInfo.Buf, Data16))
			{
				HwDataUnlock();
				if (ERROR == HwDataPageWriteRandom(OTA_FLASH_BASE_ADDR+OtaInfo.BufIndex*OTA_BUF_LEN, 
													(u32*)OtaInfo.Buf, OTA_BUF_LEN/4))
				{
					TxID.SwID.CmdCode = CMD_ACK_ERR;
				}
				if (SwCanRxIDNow.SwID.FunCode == OtaInfo.F2BMaxIndex)
				{
					OtaInfo.Step = OTA_CRC;
				}
				HwDataLock();
			}
			else
			{
				TxID.SwID.CmdCode = CMD_ACK_ERR;
			}
			
			if (TxID.SwID.CmdCode == CMD_ACK_ERR)
			{
				TxMsg.ExtId = TxID.ExtID;
				TxMsg.DLC = 2;
				TxMsg.Data[0] = 0x01;		// CRC错误
				TxMsg.Data[1] = 0x10;			
			}
			else
			{
				TxMsg.DLC = 1;
				TxMsg.Data[0] = OtaInfo.BufIndex;	
				if (SwCanRxIDNow.SwID.FunCode < OtaInfo.F2BMaxIndex)
				{
					OtaInfo.BufIndex++;		// 当前buf校验通过，自动跳下个buf
				}
			}
			queue_push_back(SwTxQueue, &TxMsg);
		}
		
		return 1;
	}

	return 0;
}
#endif
#ifdef BOOTGWOTA
static CanTxMessage CanGwOta_TxMsg;
#define OTA_BUF_LEN 1024

typedef enum
{
	OTA_NULL,
	OTA_START,
	OTA_BACKUP,
	OTA_ERASURE,
	OTA_DATA,
	OTA_CRC,
	OTA_SUCCESS,
	OTA_ROLLBACK
}OTA_Step_E;
typedef struct
{
	u8  Step;
	u8  F2BMaxIndex;		// the max index of file 2 buf
	u8  F2PLastIndex;		// the last index of file 2 pack
	u8  F2PLastBytes;		// the last bytes of file 2 pack
	u32 FileLen;
	u32 VerCode;
	//u32 FileCheck;
	//u8* Buf;
	//u8  BufIndex;
	//u8  PackIndex;
	//u8  FileErr;
	//u8  OtaID;
	//u32 BufCrc;	
	//u32 SilentTimer;
	u16 OutTimer;
}OTA_Info_S;

OTA_Info_S	OtaInfo;

#define REC_MAX_NUM 2050
u8 RecBuffer[REC_MAX_NUM];

u8 PackNum=1,SectionNum=0;
u16 RecByteCnt = 0;
u32 WrFileSize = 0;

static const unsigned char auchCRCHi[] = 
{
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0,
	0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1,
	0x81, 0x40, 0x01,
	0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01,
	0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
	0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80,
	0x41, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x01,
	0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00,
	0xC1, 0x81, 0x40,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81,
	0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0,
	0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1,
	0x81, 0x40, 0x01,
	0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01,
	0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x01,
	0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01,
	0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40
};


static const char auchCRCLo[] = 
{
	0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06, 0x07, 0xC7,
	0x05, 0xC5, 0xC4,
	0x04, 0xCC, 0x0C, 0x0D, 0xCD, 0x0F, 0xCF, 0xCE, 0x0E, 0x0A, 0xCA, 0xCB,
	0x0B, 0xC9, 0x09,
	0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9, 0x1B, 0xDB, 0xDA, 0x1A, 0x1E, 0xDE,
	0xDF, 0x1F, 0xDD,
	0x1D, 0x1C, 0xDC, 0x14, 0xD4, 0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2,
	0x12, 0x13, 0xD3,
	0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3, 0xF2, 0x32,
	0x36, 0xF6, 0xF7,
	0x37, 0xF5, 0x35, 0x34, 0xF4, 0x3C, 0xFC, 0xFD, 0x3D, 0xFF, 0x3F, 0x3E,
	0xFE, 0xFA, 0x3A,
	0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38, 0x28, 0xE8, 0xE9, 0x29, 0xEB, 0x2B,
	0x2A, 0xEA, 0xEE,
	0x2E, 0x2F, 0xEF, 0x2D, 0xED, 0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27,
	0xE7, 0xE6, 0x26,
	0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60, 0x61, 0xA1,
	0x63, 0xA3, 0xA2,
	0x62, 0x66, 0xA6, 0xA7, 0x67, 0xA5, 0x65, 0x64, 0xA4, 0x6C, 0xAC, 0xAD,
	0x6D, 0xAF, 0x6F,
	0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB, 0x69, 0xA9, 0xA8, 0x68, 0x78, 0xB8,
	0xB9, 0x79, 0xBB,
	0x7B, 0x7A, 0xBA, 0xBE, 0x7E, 0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4,
	0x74, 0x75, 0xB5,
	0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71, 0x70, 0xB0,
	0x50, 0x90, 0x91,
	0x51, 0x93, 0x53, 0x52, 0x92, 0x96, 0x56, 0x57, 0x97, 0x55, 0x95, 0x94,
	0x54, 0x9C, 0x5C,
	0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E, 0x5A, 0x9A, 0x9B, 0x5B, 0x99, 0x59,
	0x58, 0x98, 0x88,
	0x48, 0x49, 0x89, 0x4B, 0x8B, 0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D,
	0x4D, 0x4C, 0x8C,
	0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42, 0x43, 0x83,
	0x41, 0x81, 0x80, 0x40
};


//puchMsg ; /* message to calculate CRC upon */
//usDataLen ; /* quantity of bytes in message */
unsigned short ModBus_CRC16 (const unsigned char *puchMsg, unsigned short usDataLen) /* The function returns the CRC as a unsigned short type*/
{
	unsigned char uchCRCHi = 0xFF ; /* high byte of CRC initialized */
	unsigned char uchCRCLo = 0xFF ; /* low byte of CRC initialized */
	unsigned uIndex ; 				/* will index into CRC lookup table */

	while (usDataLen--)				 /* pass through message buffer */
	{
		uIndex = uchCRCLo ^ *puchMsg++ ; /* calculate the CRC */
		uchCRCLo = uchCRCHi ^ auchCRCHi[uIndex] ;
		uchCRCHi = auchCRCLo[uIndex] ;
	}
	
	return (uchCRCHi<< 8 | uchCRCLo) ;
}

void CanGwOta_Init(void)
{
	CanGwOta_TxMsg.StdId = 0x020U;

	CanGwOta_TxMsg.IDE = CAN_ID_STD;
	CanGwOta_TxMsg.DLC = 2U;
	CanGwOta_TxMsg.RTR     = CAN_RTRQ_DATA;
	CanGwOta_TxMsg.Data[0] = 0xE2;
	CanGwOta_TxMsg.Data[1] = 0x01;
}
void GwOTATransmitProcess(void)
{
    CanTxMessage *TxMsg=&CanGwOta_TxMsg;
	
	if (OtaInfo.OutTimer > 0)
	{
		OtaInfo.OutTimer--;
		if (OtaInfo.OutTimer == 0)
		{	
			OtaInfo.Step = OTA_NULL;
		    RecByteCnt = 0;
		    PackNum = 1;	
		    SectionNum = 0;
		    WrFileSize = 0;	
		   TxMsg->StdId = 0x0FFU;
		   TxMsg->Data[0] = 0x04;
		   TxMsg->Data[1] = 0x01;
		   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);			
		}
	}

}

u8 GwOTAReceiveProcess(void)
{
	CanTxMessage *TxMsg=&CanGwOta_TxMsg;
	u8 i;
	u16 Mod_CRC16[2];
	
	if (OtaInfo.OutTimer > 0)
	{
		if(SwCanRxMsgNow.StdId==0x010||SwCanRxMsgNow.StdId==0x011||SwCanRxMsgNow.StdId==0x012
		 ||SwCanRxMsgNow.StdId==0x013||SwCanRxMsgNow.StdId==0x014)
		{
		    OtaInfo.OutTimer = (1000*5);
			mcu_can_rx_eor_cnt = 0;
		}
    }
    if(((SwCanRxMsgNow.StdId==0x604 && BMS_Can_Id < 2)|| (SwCanRxMsgNow.StdId==0x609 && BMS_Can_Id == 2))		/// 临时策略！@
	&& SwCanRxMsgNow.Data[0] == 0x2F && SwCanRxMsgNow.Data[1] == 0x0B
	&& SwCanRxMsgNow.Data[2] == 0x20 && SwCanRxMsgNow.Data[3] == 0x00 && SwCanRxMsgNow.Data[4] == 0x01)
    {
       	if(OtaInfo.Step == OTA_NULL||OtaInfo.Step == OTA_START)
	    {
	       OtaInfo.Step = OTA_START;
		   TxMsg->StdId = 0x020U;
		   TxMsg->Data[0] = 0xE2;
		   TxMsg->Data[1] = 0x01;
		   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);
		   OtaInfo.OutTimer = (1000*5);
		   mcu_can_rx_eor_cnt = 0;
           EX_Flash_ota_writeSize = 0; // 20260803
       	}
    }
	else if(OtaInfo.Step == OTA_START)
	{
		if(SwCanRxMsgNow.StdId==0x010&&SwCanRxMsgNow.Data[0]==0xE3&&SwCanRxMsgNow.Data[1]==0x01)
		{	
		   OtaInfo.Step = OTA_BACKUP;
		   TxMsg->StdId = 0x020U;
		   TxMsg->Data[0] = 0xE4;
		   TxMsg->Data[1] = 0x01;
		   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);		
		}
	}
	else if(OtaInfo.Step == OTA_BACKUP)
	{
		if(SwCanRxMsgNow.StdId==0x014&&SwCanRxMsgNow.Data[0]==0x01)
		{
		   RecByteCnt = 0;
		   PackNum = 1;	
		   SectionNum = 0;
		   WrFileSize = 0;
		   OtaInfo.Step = OTA_ERASURE;
		   TxMsg->StdId = 0x021U;
		   TxMsg->Data[0] = PackNum;
		   TxMsg->Data[1] = SectionNum;
		   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);		
		}
		else if(SwCanRxMsgNow.StdId==0x010&&SwCanRxMsgNow.Data[0]==0xE3&&SwCanRxMsgNow.Data[1]==0x01)
		{	
		   TxMsg->StdId = 0x020U;
		   TxMsg->Data[0] = 0xE4;
		   TxMsg->Data[1] = 0x01;
		   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);		
		}
	}
	else if(OtaInfo.Step == OTA_ERASURE)
	{
		if(SwCanRxMsgNow.StdId==0x011)  //data
		{	
		   for(i=0;i<SwCanRxMsgNow.DLC;i++)
		   {
		      RecBuffer[RecByteCnt++] = SwCanRxMsgNow.Data[i];
		   }
		   WrFileSize += SwCanRxMsgNow.DLC;
		   OtaInfo.Step = OTA_DATA;
		   TxMsg->StdId = 0x021U;
		   TxMsg->Data[0] = PackNum;
		   SectionNum++;
		   TxMsg->Data[1] = SectionNum;
      #ifdef EX_FLASH_OTA_FUNC
            OtaFlashErase(0); // 预先擦除4K;

      #endif
		   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);		
		}
		else if(SwCanRxMsgNow.StdId==0x014&&SwCanRxMsgNow.Data[0]==0x01)
		{
		   RecByteCnt = 0;
		   PackNum = 1;	
		   SectionNum = 0;
		   WrFileSize = 0;
		   TxMsg->StdId = 0x021U;
		   TxMsg->Data[0] = PackNum;
		   TxMsg->Data[1] = SectionNum;
		   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);	
		}   
	}
	else if(OtaInfo.Step == OTA_DATA)
	{
		if(SwCanRxMsgNow.StdId==0x011)   //data
		{	
		   for(i=0;i<SwCanRxMsgNow.DLC;i++)
		   {
               if(RecByteCnt < REC_MAX_NUM)
               {
                    RecBuffer[RecByteCnt++] = SwCanRxMsgNow.Data[i];
               }
		   }
      #ifdef EX_FLASH_OTA_FUNC
           if(RecByteCnt > 2048)       //长度超范围，发送写入失败       
      #else	
           if(RecByteCnt > 1024)       //长度超范围，发送写入失败   
      #endif
		   {
            #ifdef EX_FLASH_OTA_FUNC
                RecByteCnt = 2048;  
            #else	
                RecByteCnt = 1024;
            #endif
			  OtaInfo.Step = OTA_NULL;
			  TxMsg->StdId = 0x0FFU;      
		      TxMsg->Data[0] = 0x02;
		      TxMsg->Data[1] = PackNum;			  
		   }
		   else
		   {
		       WrFileSize += SwCanRxMsgNow.DLC;
			   TxMsg->StdId = 0x021U;
			   TxMsg->Data[0] = PackNum;
			   SectionNum++;
			   TxMsg->Data[1] = SectionNum;
		   }
		   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);		
		}
		else if(SwCanRxMsgNow.StdId==0x012)     //CRC
		{
		    //Mod_CRC16[0] = ((u16)SwCanRxMsgNow.Data[0]<<8)|SwCanRxMsgNow.Data[1];
		    Mod_CRC16[0] = ((u16)SwCanRxMsgNow.Data[1]<<8)|SwCanRxMsgNow.Data[0];
		    Mod_CRC16[1] = ModBus_CRC16(&RecBuffer[0],RecByteCnt);
		    SectionNum =0;
		    RecByteCnt =0;			
			if((Mod_CRC16[0]==Mod_CRC16[1]) && (WrFileSize <= UPDATE_FILE_MAX_LEN)
			&& (PackNum <= UPDATE_FILE_MAX_LEN/OTA_BUF_LEN))
			{
			   //写flash
				HwDataUnlock();
            #ifdef EX_FLASH_OTA_FUNC
                    OtaDataWrite(EX_Flash_ota_writeSize, (u8*)&RecBuffer, OTA_PACK_SIZE); // 写入1K；
                     EX_Flash_ota_writeSize+= OTA_BUF_LEN; // 满4K，预先擦除下一个4K;
                #ifdef EX_FLASH_OTA_FUNC
                if(((EX_Flash_ota_writeSize % OTA_ERASE_SIZE) == 0)&&(EX_Flash_ota_writeSize !=0))
                {
                    OtaFlashErase(EX_Flash_ota_writeSize);
                }
                #endif
                if(0) 
            #else	
				if (ERROR == HwDataPageWriteRandom(UPDATE_BASE_ADDR+(PackNum-1)*OTA_BUF_LEN, 
													(u32*)RecBuffer, OTA_BUF_LEN/4))
            #endif
				{
					TxMsg->StdId = 0x0FFU;
				    TxMsg->Data[0] = 0x02;
				    TxMsg->Data[1] = PackNum;					
				}
				else
				{
					PackNum++;
					TxMsg->StdId = 0x021U;
					TxMsg->Data[0] = PackNum;
					TxMsg->Data[1] = SectionNum;
				}
				HwDataLock();
			    CAN_TransmitMessage(SW_CAN_DEV, TxMsg);		
			}
			else
			{
			   TxMsg->StdId = 0x0FFU;
			   TxMsg->Data[0] = 0x03;
			   TxMsg->Data[1] = PackNum;
			   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);			
			}
			memset((u8 *)&RecBuffer, 0, sizeof(RecBuffer));
		}
		else if(SwCanRxMsgNow.StdId==0x013)    //SUCCESS
		{
		    OtaInfo.VerCode = ((u32)SwCanRxMsgNow.Data[0])<<24;
			OtaInfo.VerCode |= ((u32)SwCanRxMsgNow.Data[1])<<16;
			OtaInfo.VerCode |= ((u32)SwCanRxMsgNow.Data[2])<<8;
			OtaInfo.VerCode |= ((u32)SwCanRxMsgNow.Data[3])<<0;
		    OtaInfo.FileLen = ((u32)SwCanRxMsgNow.Data[7])<<24;
			OtaInfo.FileLen |= ((u32)SwCanRxMsgNow.Data[6])<<16;
			OtaInfo.FileLen |= ((u32)SwCanRxMsgNow.Data[5])<<8;
			OtaInfo.FileLen |= ((u32)SwCanRxMsgNow.Data[4])<<0;	
			if((OtaInfo.FileLen == WrFileSize) && (WrFileSize >= 0x5000))  // 大于20K 跳转BOOT
			{
                //升级文件烧录成功，则可以重启切换
                SET_BOOT_ENABLE();
            #ifdef EX_FLASH_OTA_FUNC
				SystemData.bootMark = EX_FLASH_BOOT_BWK;
			#else	
				SystemData.bootMark = FLASH_BOOT_BWCAN;
	   		#endif
				SystemData.UpgradeLen = OtaInfo.FileLen;
			#ifdef EX_FLASH_OTA_FUNC
				Mod_CRC16[0] = CheckSum_CheckMemory_Y(OtaInfo.FileLen);
			#else	
				Mod_CRC16[0] = CheckSum_CheckMemory(UPDATE_BASE_ADDR, OtaInfo.FileLen);
	   		 #endif
				SystemData.UpgradeCrc = Mod_CRC16[0];
				SystemData.SoftVer = OtaInfo.VerCode; 
				OtaInfo.Step = OTA_SUCCESS;
				
				
				TxMsg->StdId = 0x0704U;
				TxMsg->Data[0] = 0x00;
		        TxMsg->DLC = 1U;
				CAN_TransmitMessage(SW_CAN_DEV, TxMsg);
				
			}
			else
			{
			   //TxMsg->StdId = 0x0FFU;
			   //TxMsg->Data[0] = 0x07;
			   //TxMsg->Data[1] = 0x04;
			   
			   TxMsg->StdId = 0x0FFU;
			   TxMsg->Data[0] = 0x07;
			   TxMsg->Data[1] = 0x01;
			   CAN_TransmitMessage(SW_CAN_DEV, TxMsg);
			}
			//OtaInfo.Step = OTA_NULL;
		}		
	}	
	else
	{
	    return 0;
	}

	return 1;
}
#endif
void SwCanReceiveProcess(void)
{	
    HostOnlineSet(true);  // 不判断通信，开输出；
	// 下线时，清空SwRxQueue	
	if (0 == queue_pop_front(SwRxQueue, &SwCanRxMsgNow))
	{
		return;			// no data in queue
	}
    memcpy((uint8_t *)&AndCanRxMsgNow, (uint8_t *)&SwCanRxMsgNow, sizeof(SwCanRxMsgNow));
    TBUartTimer = TBUART_TIMEOUT;
//	HostOnlineSet(true);
#ifdef BOOTGWOTA	
	if (1 == GwOTAReceiveProcess())
	{
		return;
	}
#endif

#ifdef SW_OTA_FUNC
	if (1 == SwOTAReceiveProcess())
	{
		return;
	}
#endif	
	if(SwCanRxMsgNow.StdId)
	{
	    //CanApp_StatusUp();
        extern uint8_t  GetDetId(void);
        if(GetDetId() == 1)
        {
            if((SwCanRxMsgNow.StdId == 0x604)&&(SwCanRxMsgNow.Data[1]==0x68)&&(SwCanRxMsgNow.Data[3]==0xFF))
            {
               CanApp_HistoryCurMsgNum = 0;
            }
        }
        if(GetDetId() == 2)
        {
             if((SwCanRxMsgNow.StdId == 0x609)&&(SwCanRxMsgNow.Data[1]==0x68)&&(SwCanRxMsgNow.Data[3]==0xFF))
            {
               CanApp_HistoryCurMsgNum = 0;
            }
        }
		  CanApp_UserProtocal(&SwCanRxMsgNow); // 客户协议；
		  CanApp_SelfProtocal(&SwCanRxMsgNow); // 私有协议；
#ifdef PARA_PACK_ON			
		  if((SwCanRxMsgNow.StdId&0x0700) == 0x0700)
		  {
		     handle_can_Para_frame(&SwCanRxMsgNow);
		  }
#endif			
	}	
#ifdef BOOTBWCANLOADER
	CanTxMessage	TxMsg;
	
	if (1 == AppUpgradeParse(SwCanRxMsgNow, &TxMsg))
	{
		AppUpgradeTimer = APP_UPGRADE_MAX_TIME;		// 10S
	//	AFE_EFET_OFF();
	//	CHG_MCU_OFF();
		queue_push_back(SwTxQueue, &TxMsg);
	}
#endif
#ifdef BWCANEXTID
	if (BW_ID_EXT_PC == SwCanRxMsgNow.ExtId)
	{
		BwCanBmsReceiveProcess(SwCanRxMsgNow);
	}
	UpgradeBWMsgProcess(SwCanRxMsgNow);
#endif
}


void SwCanTransmitProcess(void)
{
	CanTxMessage QueueMsg;

#ifdef SW_OTA_FUNC	
	SwOTATransmitProcess();
#endif
#ifdef BOOTGWOTA	
		GwOTATransmitProcess();
#endif

	if ( (0==BMS_IS_UPGRADING()) && (0==BmsIsFactoryTest()) )
	{
		//if (SwCanInfo.TxPeriodTimer[0] > 10/TIMEBASE_LOOP)
        if(GwCanLifeTime >= 10)
		{
		   //SwCanInfo.TxPeriodTimer[0] = 0;
		   GwCanLifeTime -=10;
	       if(CanApp_CurMsgNum <CanApp_ReqMsgNum)
	       {
	          CanApp_UserProtocal(&SwCanRxMsgNow);
	       }
		   CanApp_LoadData();
		}	
  }

#ifdef BOOTBWCANLOADER
	if (AppUpgradeTimer > 0)
	{
		HwClrWdt();
	}
#endif

	// need test
	if (CAN_TxSTS_NoMailBox == CAN_TransmitState(SW_CAN_DEV))
	{
		return;
	}

	// pop msg from queue
	if (0 == queue_pop_front(SwTxQueue, &QueueMsg))
	{
		return;			// no data in queue
	}

	CAN_TransmitMessage(SW_CAN_DEV, &QueueMsg);
}

void SwCanInit(void)
{
	SwHwCanInit();
#ifdef BWCANEXTID	
	BwCanBmsRegister(SwTxQueue);
	UpgradeBWRegister(SwTxQueue);
#endif	
}
#if 0
u8 SwCanReBootMonitor(void)
{
	static u8 RebootState = 0;
	static u16 StepCnt = 0;

	if (RebootState > 3)
	{
		return 0;
	}

	if ( (1 == EbikeGetCanReBoot()) 
		&& (0 == RebootState) 
		&& (0 == BMS_IS_UPGRADING()) 
		&& (0 == IS_FACTORY_TEST_MODE()) )
	{
		RebootState = 1;
	}

	switch (RebootState)
	{
		case 0:
			return 0;
//			break;
			
		case 1:
			CAN_5V_OFF();
			if (++StepCnt > 150)
			{
				StepCnt = 0;
				RebootState++;
			}
			break;
			
		case 2:
			CAN_5V_ON();
			if (++StepCnt > 30)
			{
				StepCnt = 0;
				RebootState++;
			}
			break;
			
		case 3:
			queue_clear(SwTxQueue);
			SwCanTimeBaseReset();
			SwCanInit();
			RebootState++;
			break;
			
		default:
			return 0;
//			break;		
	}

	return 1;
}
#endif
void SwCanCtrl(void)
{
	SwCanReceiveProcess();

	if (TimerSwCanFlag == 0)		// 1ms tick
		return;
	TimerSwCanFlag = 0;

//	if (1 == SwCanReBootMonitor())
//	{
//		return;
//	}

	SwCanTransmitProcess();
    AndCanTimerCallBack(1);  // 10ms  tick
#ifdef CAN_AND_PROTOCOL
        AndCanCtrl();								// CAN通讯控制
#endif 
}


#ifdef EX_FLASH_OTA_FUNC
// CRC校验:用于外部flash数据校验, 分块读取外部flash的数据后计算
#define OTA_READ_PAGE_SIZE 		256
u16 CheckSum_CheckMemory_Y(u32 length)
{
	u32 data_addr = 0;
    u16 crc_value = 0x0000;
    u16 crc_byte;
    
    u16 i;
	u16 dataSurplus;
	u16 pageMax;
	u16 index;
	u8 FlashData[OTA_READ_PAGE_SIZE];
    
    dataSurplus = length%OTA_READ_PAGE_SIZE;
	pageMax = length/OTA_READ_PAGE_SIZE;
    
    for(i=0; i<pageMax; i++)					// 按读取外部flash的数据,再计算Crc
	{
		HwClrWdt();
		OtaDataRead(data_addr,(u8 *)&FlashData, OTA_READ_PAGE_SIZE);
		data_addr += OTA_READ_PAGE_SIZE;
		
		index = 0;
		while (index < OTA_READ_PAGE_SIZE)
	    {
	        crc_byte = FlashData[index];
	        index++;
	        crc_value += crc_byte;				// 累加和计算Crc
	    }
	}
	
	if(dataSurplus != 0)						// 尾数Data
	{
		OtaDataRead(data_addr,(u8 *)&FlashData, OTA_READ_PAGE_SIZE);
		index = 0;
		while (index < dataSurplus)
	    {
	        crc_byte = FlashData[index];
	        index++;
	        crc_value += crc_byte;				// 累加和计算Crc
	    }
	}

    return (crc_value);
}

///////////////////////////////////////////////////////////// 

#endif
