
#include "board.h" 
#include "AND_CAN_Protocol.h" 
#include "CanBW.h" 
#include "string.h" 
#include "AfeFunctional.h" 
#include "SocCalc.h"
#include "candrv.h"
#include "BmsCtrl.h"
#include "multican.h"
#include "AdcConvert.h"
#include "key.h"
#include "DataFlash.h"
#include "candrv.h"

#if(MUL_BAG_ENABLE == 1)
#define BMS_BP_MASTER

#ifdef CAN_AND_PROTOCOL

#define AND_OTA_FUNC

#define BW_ID_SWITCH					0x00000001UL

#define BW_ID_STD_PC					0x07F1U
#define BW_ID_STD_BMS					0x07F2U

#define SL_CAN_ECU_ID1 					0x1B0		/*参见通讯协议定义*/ 
#define SL_CAN_ECU_ID2 					0x1C0		/*参见通讯协议定义*/ 
#define SL_CAN_ECU_ID3 					0x1E0		/*参见通讯协议定义*/ 

static u8 Ecu_ChgPlugin = 0;		/*有ECU检测到充电器在*/
static u8 Ecu_Sleep = 0;  /*ECU控制休眠*/
/***************define Tx Rx Message Queue****************/
queue AndRxQueue = queue(CanRxMessage, 32);
queue AndTxQueue = queue(CanTxMessage, 16);

#pragma pack(1)						// 按1字节对齐
typedef struct
{
	u8 SA 		: 8;
	u8 DA		: 8;
	u8 PF		: 8;
	u8 DP		: 1;
	u8 Res		: 1;
	u8 Priority	: 3;
	u8 Unused	: 3;
}And_Pdu1_ID;
typedef struct
{
	u8 SA 		: 8;
	u16 PS		: 16;
	u8 DP		: 1;
	u8 Res		: 1;
	u8 Priority	: 3;
	u8 Unused	: 3;
}And_Pdu2_ID;

typedef union
{
	u32 		ExtID;
	And_Pdu1_ID	Pdu1ID;
	And_Pdu2_ID	Pdu2ID;
}And_Can_ID;
#pragma pack()						// 取消1字节对齐

typedef enum
{
//	ID_NULL = 0x00,

	ID_DSP1 = 0x28,
	ID_DSP2 = 0x29,
	ID_BMS_SL = 0xF4,
	ID_MCU1 = 0xEF,
	ID_MCU2 = 0xF0,
	ID_SW = 0x05,
	ID_TD = 0xF9,
	ID_CHG = 0x56, //充电器
	ID_IOT = 0x18,
	ID_SHIFTER = 0x20,
	ID_SHIFTER_KEY = 0x21,
	ID_BC = 0xFF, //广播
}ID_NODE;

#ifdef BMS_BP_MASTER
#define ID_BMS_NODE		ID_BMS_SL
#endif

#define PF_MAX_FOR_PDU1				239
#define PRIORITY_INFO_DEFAULT		6
#define BMS_CAN_BC_OUT_TIME			(3000/TIMEBASE_LOOP)	// 3S, BMS stop broadcase




#define CAN_TIME_OUT_DELAY			(3000)					// 4500*1mS = 4.5s

typedef enum
{
	STD_BMS_INFO1 = 0x1B01,
	STD_BMS_INFO2 = 0x1B02,
	STD_BMS_INFO3 = 0x1B03,

	STD_BMS_ACK01 = 0x1E01,
	STD_BMS_ACK02 = 0x1E02,
	STD_BMS_ACK03 = 0x1E03,
	STD_BMS_ACK04 = 0x1E04,
	STD_BMS_ACK05 = 0x1E05,
	STD_BMS_ACK06 = 0x1E06,
	STD_BMS_ACK10 = 0x1E0A,
	STD_BMS_ACK11 = 0x1E0B,
	
}BMS_STD_E;

//void SL_CanBmsMsgTransmit(BMS_STD_E index);

static u16 CanToTimer = 0;

typedef enum
{
	//BMS->其他
	PGN_BMS_INFO1 = 0x01FF,                 //电池包信息(100ms广播）
	PGN_BMS_INFO2 = 0x02FF, 	        	//电池包信息(100ms广播）

	PGN_BMS_FW_INFO = 0x5000,         		//固件信息
	PGN_BMS_CAP_INFO = 0x5100,         		//容量信息
	PGN_BMS_STATE_INFO = 0x5200,			//状态信息

}BMS_PGN_E;

void AndCanBmsMsgTransmit(BMS_PGN_E PGN);

static And_Can_ID	AndCanRxIDNow;
CanRxMessage AndCanRxMsgNow;

typedef struct
{
	u32 Pgn;
	u8  TotalPack;
	u8  CurrentPackIndex;
	u16 PackBytes;
	u32 PackNum;
}CAN_Multi_Data;

typedef struct
{
	volatile u8 TxPeriodTimer[6];
	u16 BroadCaseTimer;
	u16 HeartBeatTimer;
	u8  WarnCode;
	u8  ProtCode;
	u8  ErroCode;
	u8  RxFlag;
	u16 RxOutTimer;
	CAN_Multi_Data  MultiData;
	CAN_Multi_Data  OtaMultiData;
}And_CAN_Info;
And_CAN_Info AndCanInfo = {0};

/**************************hal layer**********************/
#define AND_CAN_DEV				CAN
/* CAN波特率参数配置 */
#define  CAN_BAUDRATE_1M            1
#define  CAN_BAUDRATE_500K          2
#define  CAN_BAUDRATE_250K          3
#define  CAN_BAUDRATE_125K          4
#define  CAN_BAUDRATE               CAN_BAUDRATE_1M   //波特率1M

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
void AND_CAN_Filter_Init(void)
{
    CAN_FilterInitType CAN_FilterInitStructure;
    u32 data;
	u32 filter_std;
#if 1
    /* CAN filter init */
		/*       3    1    1     |   8  |  8  |  8  |     3
				Pri  Res DataPage   PF     DA    SA    IDE=1|RTR=0|0
					-> 0x18
		*/
    CAN_FilterInitStructure.Filter_Mode           = CAN_Filter_IdMaskMode;
    CAN_FilterInitStructure.Filter_Scale          = CAN_Filter_32bitScale;
    CAN_FilterInitStructure.Filter_Act            = ENABLE;

	//点对点发送给电池包的消息
	CAN_FilterInitStructure.Filter_Num            = 0;
    data = (ID_BMS_NODE<<(8+3))|0x0004U;
    CAN_FilterInitStructure.Filter_HighId         = (data>>16);			// DA=0xF4(ID_BMS1)
    CAN_FilterInitStructure.Filter_LowId          = (data>>0);			// IDE=1|RTR=0|0
    CAN_FilterInitStructure.FilterMask_HighId     = 0x0007;
    CAN_FilterInitStructure.FilterMask_LowId      = 0xF807;
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);
		
	//多包数据
	// PGN REQ EA: 0xEA+BMSID+
	data = ((0xEA0000|((u32)ID_BMS_NODE<<8))<<3)|0x0004;
    CAN_FilterInitStructure.Filter_Num            = 1;
    CAN_FilterInitStructure.Filter_HighId         = (u16)(data>>16);
    CAN_FilterInitStructure.Filter_LowId          = (u16)(data>>0);
    data = (0xFFFF00<<3)|0x0007;
    CAN_FilterInitStructure.FilterMask_HighId     = (u16)(data>>16);
    CAN_FilterInitStructure.FilterMask_LowId      = (u16)(data>>0);
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);
		
    // PGN REQ EC: 0xEC+BMSID+
    data = ((0xEC0000|((u32)ID_BMS_NODE<<8))<<3)|0x0004;
    CAN_FilterInitStructure.Filter_Num            = 2;
    CAN_FilterInitStructure.Filter_HighId         = (u16)(data>>16);
    CAN_FilterInitStructure.Filter_LowId          = (u16)(data>>0);
    data = (0xFFFF00<<3)|0x0007;
    CAN_FilterInitStructure.FilterMask_HighId     = (u16)(data>>16);
    CAN_FilterInitStructure.FilterMask_LowId      = (u16)(data>>0);
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);


	// 标准帧,松灵CAN接收：
	CAN_FilterInitStructure.Filter_Mode           = CAN_Filter_IdMaskMode;
    CAN_FilterInitStructure.Filter_Scale          = CAN_Filter_32bitScale;
	CAN_FilterInitStructure.Filter_Num            = 3;
	// 计算标准帧寄存器值 (左移21位 + IDE=0, RTR=0)
	filter_std = ((u32)0x0700 << 21) | 0x00;									// 标准帧：700 704/9-20260729 0x1A0 0x1A1 0x1A2
	CAN_FilterInitStructure.Filter_HighId         = (filter_std>>16);
    CAN_FilterInitStructure.Filter_LowId          = (filter_std>>0);	// IDE=0|RTR=0|0
    CAN_FilterInitStructure.FilterMask_HighId     = 0xFF00;				// 掩码: 匹配高9位 + IDE/RTR
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;				// 忽略低16位
	CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);
    
    CAN_FilterInitStructure.Filter_Num            = 4;
	// 计算标准帧寄存器值 (左移21位 + IDE=0, RTR=0)
	filter_std = (0x2A0 << 21) | 0x00;									// 标准帧：0x2A0 0x2A1 0x2A2
	CAN_FilterInitStructure.Filter_HighId         = (filter_std>>16);
    CAN_FilterInitStructure.Filter_LowId          = (filter_std>>0);	// IDE=0|RTR=0|0
    CAN_FilterInitStructure.FilterMask_HighId     = 0xFF00;				// 掩码: 匹配高9位 + IDE/RTR
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;				// 忽略低16位
	CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);
    
    CAN_FilterInitStructure.Filter_Num            = 5;
	// 计算标准帧寄存器值 (左移21位 + IDE=0, RTR=0)
	filter_std = (0x1C3 << 21) | 0x00;									// 标准帧：0x1C3  -> ECU群发广播指令
	CAN_FilterInitStructure.Filter_HighId         = (filter_std>>16);
    CAN_FilterInitStructure.Filter_LowId          = (filter_std>>0);	// IDE=0|RTR=0|0
    CAN_FilterInitStructure.FilterMask_HighId     = 0xFFE0;				// 掩码: 匹配高11位 + IDE/RTR
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;				// 忽略低16位
	CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);
    
    CAN_FilterInitStructure.Filter_Num            = 6;
	// 计算标准帧寄存器值 (左移21位 + IDE=0, RTR=0)
	filter_std = (0x1D0 << 21) | 0x00;									// 标准帧：0x1D0  0x1D1 0x1D2
	CAN_FilterInitStructure.Filter_HighId         = (filter_std>>16);
    CAN_FilterInitStructure.Filter_LowId          = (filter_std>>0);	// IDE=0|RTR=0|0
    CAN_FilterInitStructure.FilterMask_HighId     = 0xFF80;				// 掩码: 匹配高9位 + IDE/RTR
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;				// 忽略低16位
	CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);
	
	CAN_FilterInitStructure.Filter_Num            = 7;
	// 计算标准帧寄存器值 (左移21位 + IDE=0, RTR=0)
	filter_std = (0x0A0 << 21) | 0x00;									// 标准帧：0x0A0 0x0A1 0x0A2
	CAN_FilterInitStructure.Filter_HighId         = (filter_std>>16);
    CAN_FilterInitStructure.Filter_LowId          = (filter_std>>0);	// IDE=0|RTR=0|0
    CAN_FilterInitStructure.FilterMask_HighId     = 0xFF80;				// 掩码: 匹配高9位 + IDE/RTR
    CAN_FilterInitStructure.FilterMask_LowId      = 0x0000;				// 忽略低16位
	CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);

	// BW protocol
	CAN_FilterInitStructure.Filter_Mode           = CAN_Filter_IdListMode;
    data = (BW_ID_EXT_PC<<3)|0x04;	
    CAN_FilterInitStructure.Filter_Num            = 10;
    CAN_FilterInitStructure.FilterMask_HighId     = data>>16;
    CAN_FilterInitStructure.FilterMask_LowId      = data;
		data = (BW_ID_SWITCH<<3)|0x0004;									// BW upgrade2
    CAN_FilterInitStructure.Filter_HighId         = data>>16;		// reserve
    CAN_FilterInitStructure.Filter_LowId          = data;
    CAN_FilterInitStructure.Filter_FIFOAssignment = CAN_FIFO0;
    CAN_InitFilter(&CAN_FilterInitStructure);



    /* IT Configuration for CAN */
    CAN_INTConfig(AND_CAN_DEV, CAN_INT_FMP0, ENABLE);
    CAN_INTConfig(AND_CAN_DEV, CAN_INT_FMP1, ENABLE);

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
	CAN_InitFilter(&CAN_FilterInitStructure);
	CAN_INTConfig(AND_CAN_DEV, CAN_INT_FMP0, ENABLE);
#endif
}

/**
 * @brief  CAN Interrupt Configures .
 */
void AND_CAN_NVIC_Config(void)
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

void CAN_RX0_IRQHandler_CallBack(void)
{
	CanRxMessage RxMsg;

	CAN_ReceiveMessage(AND_CAN_DEV, CAN_FIFO0, &RxMsg);
	queue_push_back(AndRxQueue, &RxMsg);
}
void CAN_RX1_IRQHandler_CallBack(void)
{
	CanRxMessage RxMsg;

	CAN_ReceiveMessage(AND_CAN_DEV, CAN_FIFO1, &RxMsg);
	queue_push_back(AndRxQueue, &RxMsg);
}

void AndHwCanInit(void)
{
    CAN_InitType CAN_InitStructure;
     /* Struct init*/
    CAN_InitStruct(&CAN_InitStructure);

    /* enable CAN clk */
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_CAN, ENABLE);

    /* CAN register deinit */
    CAN_DeInit(AND_CAN_DEV);

    /* CAN cell init */
    CAN_InitStructure.TTCM              = DISABLE;			// 禁用时间触发,禁用时间戳同步
    CAN_InitStructure.ABOM              = ENABLE;			// 自动离线恢复,总线故障时自动恢复,避免总线错误导致永久离线 
    CAN_InitStructure.AWKUM             = DISABLE;			// 禁用自动唤醒,总线活动时自动退出睡眠模式
    CAN_InitStructure.NART              = DISABLE;			// 禁用自动重传,允许失败帧自动重传
    CAN_InitStructure.RFLM              = DISABLE;			// 禁用新报文覆盖旧报文,防止接收FIFO满时丢弃新报文
    CAN_InitStructure.TXFP              = ENABLE;			// 0:按ID优先级发送  1:FIFO顺序发送（时序可控）
    CAN_InitStructure.OperatingMode     = CAN_Normal_Mode;	// 标准通信模式 
#ifdef CAN_LOOP
    CAN_InitStructure.OperatingMode     = CAN_LoopBack_Mode;// [环回模式: 实现自测试]
#endif
    CAN_InitStructure.RSJW              = CAN_BIT_RSJW;
    CAN_InitStructure.TBS1              = CAN_BIT_BS1;
    CAN_InitStructure.TBS2              = CAN_BIT_BS2;
    CAN_InitStructure.BaudRatePrescaler = CAN_BAUDRATEPRESCALER;
    /*Initializes the CAN */
    CAN_Init(AND_CAN_DEV, &CAN_InitStructure);

    AND_CAN_Filter_Init();

//    AND_CAN_NVIC_Config();
}
static u8 TimerAndCanFlag;
void AndCanTimerCallBack(u8 ticks)
{
	static u8 Div10ms = 0;

	Div10ms += ticks;
	if (Div10ms < 10)
		return;
	Div10ms -= 10;
    TimerAndCanFlag = 1;

	AndCanInfo.TxPeriodTimer[0]++;
	AndCanInfo.TxPeriodTimer[1]++;
	AndCanInfo.TxPeriodTimer[2]++;
	AndCanInfo.TxPeriodTimer[3]++;
	AndCanInfo.TxPeriodTimer[4]++;
	AndCanInfo.TxPeriodTimer[5]++;
	if (AndCanInfo.BroadCaseTimer)
	{
		AndCanInfo.BroadCaseTimer--;
	}
	if (AndCanInfo.HeartBeatTimer)
	{
		AndCanInfo.HeartBeatTimer--;
	}
}


#ifdef AND_OTA_FUNC
#include "GotoBoot.h"
//#include "SW_Protocol_CRC.h"

#define AND_OTA_BUF_LEN (2048)
#define AND_OTA_FLASH_BASE_ADDR		UPDATE_BASE_ADDR //0x08010000

#define AND_FILE_INFO_SIZE (2048U)
#define AND_OTA_PACK_SIZE (4096U)


#pragma pack(4)						// 按4字节对齐
u8 AndOtaFlashBuf[2][AND_OTA_BUF_LEN];
#pragma pack()						// 取消4字节对齐


struct
{
	uint32_t FileSize;//文件大小
	uint16_t FileCrc16;//文件检验CRC16
	uint16_t InfoCrc16;//文件头信息校验CRC16
	uint32_t HardwareVersion; //硬件版本
	uint32_t FileWrSize;//已写入的文件数据大小

	uint32_t FrameCntLast;//已成功接收的数据包计数
	uint32_t FrameCnt[2];//包头计数和包尾计数
	uint16_t FrameSize;//包大小
	uint16_t RxByteNum;//已接收数据包大小
	uint16_t DCNT;//CAN数据计数
	uint16_t crc16;//数据包CRC
	uint8_t  errcode;//错误码
	uint8_t  phase;//0:Not OTA 1:包头 2:包数据 3:包尾
	uint8_t  OtaStatus;//OTA状态
	uint8_t  SA;//源地址
	uint32_t SilentTimer;//静默模式计时器
	uint16_t ComOutTimer;//OTA通讯超时退出计时器:10S, 用于静默超时退出
	uint16_t MsgoutTimer;//自身OTA帧超时退出计时器:5S,用于自身OTA超时退出
	uint8_t  ReqOtaInfo;//请求OTA信息

	u8  WriteBufIndex;  //0-A buf 1-B buf
	u16 DataIndex;
	u32 DataCnt;
	u8  WriteCompleteFlag[2];
}AndOtaInfo;


//处理OTA文件信息
u8 AndOtaFileInfoProcess(void)
{
	memset(&AndOtaInfo,0,sizeof(AndOtaInfo));
	AppUpgradeTimer = APP_UPGRADE_MAX_TIME;		// 10S
	return 0;
}


u8 AndOTAReceiveProcess(void)
{
//	uint16_t crc16;
//	uint8_t result[3]={0,0,0};
	And_Can_ID	AndID;
	CanTxMessage TxMsg = {0};
	uint8_t AllowReply = 0;
//	uint16_t WriteSize = 0;
	uint8_t ret = 1;
	u16 PgnReqCode = 0;
	u32 LastCount = 0;
	u8   crcSuccess = 1;
  
	switch(AndCanRxIDNow.Pdu2ID.PS)
	{
		case 0xECF4:  //ECU请求发送数据
			AndOtaInfo.SA = AndCanRxIDNow.Pdu1ID.SA;
		
			PgnReqCode = AndCanRxMsgNow.Data[5] | (AndCanRxMsgNow.Data[6] << 8) | (AndCanRxMsgNow.Data[7] << 16);//
		  if(PgnReqCode == 0xEF00 && AndCanRxMsgNow.Data[0] == 0x10) 
			{
				AppUpgradeTimer = APP_UPGRADE_MAX_TIME;		// 10S
				AndCanInfo.OtaMultiData.Pgn = PgnReqCode;			
				AndCanInfo.OtaMultiData.PackBytes = AndCanRxMsgNow.Data[1] | (AndCanRxMsgNow.Data[2] << 8);
				AndCanInfo.OtaMultiData.TotalPack = AndCanRxMsgNow.Data[3];
				AndCanInfo.OtaMultiData.CurrentPackIndex = 1;			
				
				AllowReply = 1;
			}else{
				ret = 0;
			}
			break;
		case 0xEBF4:  //ECU发送帧数据		
			AndOtaInfo.SA = AndCanRxIDNow.Pdu1ID.SA;
			AppUpgradeTimer = APP_UPGRADE_MAX_TIME;		// 10S
			AndCanInfo.OtaMultiData.CurrentPackIndex = AndCanRxMsgNow.Data[0];
			if(AndCanInfo.OtaMultiData.CurrentPackIndex == 0x1)  //首包，前面4个字节是数据包编码
			{
				AndCanInfo.OtaMultiData.PackNum = (AndCanRxMsgNow.Data[1] << 24) | (AndCanRxMsgNow.Data[2] << 16) | (AndCanRxMsgNow.Data[3] << 8) | (AndCanRxMsgNow.Data[4] << 0);
				memcpy(&AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][AndOtaInfo.DataIndex],&AndCanRxMsgNow.Data[5],3);
				AndOtaInfo.DataIndex += 3;
				
				AllowReply = 2;
			}else if(AndCanInfo.OtaMultiData.CurrentPackIndex < AndCanInfo.OtaMultiData.TotalPack)   //中间包
			{
				memcpy(&AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][AndOtaInfo.DataIndex],&AndCanRxMsgNow.Data[1],7);
				AndOtaInfo.DataIndex += 7;
				
				AllowReply = 2;
			}else if(AndCanInfo.OtaMultiData.CurrentPackIndex ==  AndCanInfo.OtaMultiData.TotalPack) //尾包
			{			
				LastCount = AndCanInfo.OtaMultiData.PackBytes - ((u16)(AndCanInfo.OtaMultiData.CurrentPackIndex-1)*7);
				if(LastCount > 7)
				{
					LastCount = 7;
				}
				memcpy(&AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][AndOtaInfo.DataIndex],&AndCanRxMsgNow.Data[1],LastCount);
				
				if(AndCanInfo.OtaMultiData.PackNum == 1) //忽略第128个字节
				{
					AndOtaInfo.DataIndex = 0;
					AndOtaInfo.FileSize = AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][0] | (AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][1] << 8);
					AndOtaInfo.FileCrc16 = AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][2] | (AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][3] << 8);
					AndOtaInfo.HardwareVersion = AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][4] | (AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][5] << 8) | (AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][6] << 16) | (AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][7] << 24);

					if(AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][8] != 'B' || AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][9] != 'l' || AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][10] != 'u' || AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][11] != 'e' || 
						AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][12] != 'W' || AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][13] != 'a' || AndOtaFlashBuf[AndOtaInfo.WriteBufIndex][14] != 'y')
					{
						crcSuccess = 0;
					}
				}else
				{
					AndOtaInfo.DataIndex += LastCount;
					AndOtaInfo.FrameCntLast++;
		
					if(AndOtaInfo.DataIndex == AND_OTA_BUF_LEN || ((AndOtaInfo.FileSize+127)/128) == AndOtaInfo.FrameCntLast)  //填满一个BUF切换,或者判断数据到达最后一个包
					{
						AndOtaInfo.WriteCompleteFlag[AndOtaInfo.WriteBufIndex] = 1;
						if(AndOtaInfo.WriteBufIndex == 0)  //切换缓冲
						{
							AndOtaInfo.WriteBufIndex = 1;
						}else
						{
							AndOtaInfo.WriteBufIndex = 0;
						}
						AndOtaInfo.DataCnt += AndOtaInfo.DataIndex;
						AndOtaInfo.DataIndex = 0;
					}
				}
				
				AllowReply = 1;   //多包接收完发送通知
			}else{   
				ret = 0;   //错误包  
			}
			break;


		default:
			ret = 0;
			break;
	}


	if(AllowReply == 1)
	{
		AndID.ExtID = 0;
		AndID.Pdu1ID.SA = ID_BMS_NODE;
		AndID.Pdu1ID.DA = AndOtaInfo.SA;
		AndID.Pdu1ID.DP = 0;
		AndID.Pdu1ID.Res = 0;
		AndID.Pdu1ID.Priority = PRIORITY_INFO_DEFAULT;

		TxMsg.IDE = CAN_ID_EXT;
		TxMsg.RTR = CAN_RTRQ_DATA;
		TxMsg.DLC = 8;

		if(AndCanRxIDNow.Pdu2ID.PS == 0xECF4)  //允许发送回复
		{
			AndID.Pdu1ID.PF = 0xEC;
			TxMsg.DLC = 8;
			TxMsg.Data[0] = 0x11;
			TxMsg.Data[1] = AndCanInfo.OtaMultiData.TotalPack;
			TxMsg.Data[2] = AndCanInfo.OtaMultiData.CurrentPackIndex;
			TxMsg.Data[3] = 0xFF;
			TxMsg.Data[4] = 0xFF;
			TxMsg.Data[5] = AndCanInfo.OtaMultiData.Pgn & 0xFF;
			TxMsg.Data[6] = (AndCanInfo.OtaMultiData.Pgn >> 8) & 0xFF;
			TxMsg.Data[7] = (AndCanInfo.OtaMultiData.Pgn >> 16) & 0xFF;
		}else if(AndCanRxIDNow.Pdu2ID.PS == 0xEBF4)  //接收数据帧完成后回复
		{
			AndID.Pdu1ID.PF = 0xEC;
			TxMsg.DLC = 8;
			TxMsg.Data[0] = 0x13;
			TxMsg.Data[1] = AndCanInfo.OtaMultiData.PackBytes & 0xFF;
			TxMsg.Data[2] = (AndCanInfo.OtaMultiData.PackBytes >> 8) & 0xFF;
			TxMsg.Data[3] = AndCanInfo.OtaMultiData.TotalPack;
			TxMsg.Data[4] = crcSuccess;   //校验成功标志
			TxMsg.Data[5] = AndCanInfo.OtaMultiData.Pgn & 0xFF;
			TxMsg.Data[6] = (AndCanInfo.OtaMultiData.Pgn >> 8) & 0xFF;
			TxMsg.Data[7] = (AndCanInfo.OtaMultiData.Pgn >> 16) & 0xFF;
		}

		TxMsg.ExtId = AndID.ExtID;
		queue_push_back(AndTxQueue, &TxMsg);

		ret = 1;
	}
	else if(AllowReply == 2)//接收到包数据指令，但不需要应答
	{
		ret = 1;
	}
	
	
	//写FLASH
	if(AndOtaInfo.WriteCompleteFlag[0] || AndOtaInfo.WriteCompleteFlag[1])
	{
		HwClrWdt();
		HwDataUnlock();
		
		if(AndOtaInfo.WriteCompleteFlag[0])  //A Buf写入完成
		{
			HwDataPageWriteRandom((AND_OTA_FLASH_BASE_ADDR+AndOtaInfo.FileWrSize),(u32*)&AndOtaFlashBuf[0][0], AND_FILE_INFO_SIZE/4);
			AndOtaInfo.FileWrSize += AND_FILE_INFO_SIZE;
			AndOtaInfo.WriteCompleteFlag[0] = 0;
		}else if(AndOtaInfo.WriteCompleteFlag[1]) //B Buf写入完成
		{
			HwDataPageWriteRandom((AND_OTA_FLASH_BASE_ADDR+AndOtaInfo.FileWrSize),(u32*)&AndOtaFlashBuf[1][0], AND_FILE_INFO_SIZE/4);
			AndOtaInfo.FileWrSize += AND_FILE_INFO_SIZE;
			AndOtaInfo.WriteCompleteFlag[1] = 0;
		}
		
		HwDataLock();
		HwClrWdt();
		
		if(AndOtaInfo.DataCnt >= AndOtaInfo.FileSize && AndOtaInfo.FileSize != 0)  //烧录完毕
		{
			uint16_t crc_calc = CheckSum_CheckMemory_X(AND_OTA_FLASH_BASE_ADDR, AndOtaInfo.FileSize);

			//升级文件烧录成功，则可以重启切换
			BootLoaderActive();
			if(crc_calc == AndOtaInfo.FileCrc16)
			{
				DataFlashPowerDownSave.BootMark = FLASH_BOOT_BWK;
				DataFlashPowerDownSave.UpgradeLen = AndOtaInfo.FileSize;
				DataFlashPowerDownSave.UpgradeCrc = crc_calc;	
			}				
		}
		HwClrWdt();
	}

	return ret;//1:接收OTA指令中。 0:接收其他指令中。
}

void AndOTATransmitProcess(void)
{
	static u8 delay = 0;
	
	if(BMS_IS_UPGRADING())
	{
		delay++;
		if(delay < 150)
		{
			return;
		}
		delay = 0;
		AndCanBmsMsgTransmit(PGN_BMS_INFO1);
		AndCanBmsMsgTransmit(PGN_BMS_INFO2);
	}
	else
	{
		delay = 0;
	}
}
#endif

void AndCanBmsMsgTransmit(BMS_PGN_E PGN)
{
	And_Can_ID	AndID;
	CanTxMessage TxMsg = {0};
//	ParaBmsExchange *ptBmsExchange;
//	u8 num,Data8;
//	u8 Data8;
//	static u32 SeqCnt = 0;

	AndID.ExtID = 0;
	AndID.Pdu2ID.SA = ID_BMS_NODE;
	AndID.Pdu2ID.PS = PGN;
	AndID.Pdu2ID.DP = 0;
	AndID.Pdu2ID.Res = 0;
	AndID.Pdu2ID.Priority = PRIORITY_INFO_DEFAULT;

//	TxMsg.ExtId = AndID.ExtID;
	TxMsg.IDE = CAN_ID_EXT;
	TxMsg.RTR = CAN_RTRQ_DATA;
	TxMsg.DLC = 8;


	switch (PGN)
	{
		case PGN_BMS_INFO1:
			TxMsg.Data[0] = 0x00;
			TxMsg.Data[1] = 0x00;
			TxMsg.Data[2] = 0x01;
			TxMsg.Data[3] = 0x01;
			TxMsg.Data[4] = 0x01;
			TxMsg.Data[5] = 0x08;
			TxMsg.Data[6] = 0x08;
			TxMsg.Data[7] = 0x08;
			break;
			
		case PGN_BMS_INFO2:
			TxMsg.Data[0] = 0x22;
			TxMsg.Data[1] = 0x02;
			TxMsg.Data[2] = 0x03;
			TxMsg.Data[3] = 0x04;
			TxMsg.Data[4] = 0x05;
			TxMsg.Data[5] = 0x06;
			TxMsg.Data[6] = 0x07;
			TxMsg.Data[7] = 0x08;
			break;
			
		case PGN_BMS_FW_INFO:   //0x5000多包数据
		case PGN_BMS_CAP_INFO:  //容量信息
		case PGN_BMS_STATE_INFO://状态信息
			AndID.Pdu1ID.DA = AndCanRxIDNow.Pdu1ID.SA;
		
			if(AndCanRxIDNow.Pdu1ID.PF == 0xEA)  //请求PGN
			{
				AppUpgradeTimer = APP_UPGRADE_MAX_TIME;		// 10S
				
				AndID.Pdu1ID.PF = 0xE8;
				
				TxMsg.DLC = 8;
				TxMsg.Data[0] = 0x0;
				TxMsg.Data[1] = 0xFF;
				TxMsg.Data[2] = 0xFF;
				TxMsg.Data[3] = 0xFF;
				TxMsg.Data[4] = 0xFF;
				TxMsg.Data[5] = AndCanRxMsgNow.Data[0];
				TxMsg.Data[6] = AndCanRxMsgNow.Data[1];
				TxMsg.Data[7] = AndCanRxMsgNow.Data[2];
				TxMsg.ExtId = AndID.ExtID;
				queue_push_back(AndTxQueue, &TxMsg);
			  	AndCanInfo.MultiData.Pgn = (AndCanRxMsgNow.Data[2] << 16) | (AndCanRxMsgNow.Data[1] << 8) | AndCanRxMsgNow.Data[0];
				AndCanInfo.MultiData.CurrentPackIndex = 0x1;
				
				//请求发送
				AndID.Pdu1ID.PF = 0xEC;
				TxMsg.Data[0] = 0x10;
				if(AndCanInfo.MultiData.Pgn == PGN_BMS_FW_INFO)
				{
					AndCanInfo.MultiData.PackBytes = 0x1C;
					AndCanInfo.MultiData.TotalPack = 0x4;

				}
				else
				{
					return;
				}
				
				TxMsg.Data[1] = AndCanInfo.MultiData.PackBytes & 0xFF;
				TxMsg.Data[2] = (AndCanInfo.MultiData.PackBytes >> 8) & 0xFF;
				TxMsg.Data[3] = AndCanInfo.MultiData.TotalPack;
				TxMsg.Data[4] = 0xFF;
				TxMsg.Data[5] = AndCanRxMsgNow.Data[0];
				TxMsg.Data[6] = AndCanRxMsgNow.Data[1];
				TxMsg.Data[7] = AndCanRxMsgNow.Data[2];
			}
			else if(AndCanRxIDNow.Pdu1ID.PF == 0xEC)
			{
				
				AppUpgradeTimer = APP_UPGRADE_MAX_TIME;		// 10S
				
				AndID.Pdu1ID.DA = AndCanRxIDNow.Pdu1ID.SA;
				AndID.Pdu1ID.PF = 0xEB;
				AndCanInfo.MultiData.Pgn = (AndCanRxMsgNow.Data[7] << 16) | (AndCanRxMsgNow.Data[6] << 8) | AndCanRxMsgNow.Data[5];
				
				if(AndCanRxMsgNow.Data[0] == 0x11)  //允许发送
				{
					if(AndCanInfo.MultiData.Pgn == PGN_BMS_FW_INFO || AndCanInfo.MultiData.Pgn == PGN_BMS_CAP_INFO || AndCanInfo.MultiData.Pgn == PGN_BMS_STATE_INFO)
					{
						u8  TempData[100] = {0x0};
						u16 SoftVersion = 10007;  
						u16 ProtocolVersion = 107; 
						u32 TimeTeamp = 0;
						switch(AndCanInfo.MultiData.Pgn)
						{
							case PGN_BMS_FW_INFO:							
								TempData[0] = 'B';
								TempData[1] = 0x0;
								TempData[2] = 'W';
								TempData[3] = 0x0;
								TempData[4] = '0';
								TempData[5] = 0x0;
								TempData[6] = SoftVersion & 0xFF;    //软件版本
								TempData[7] = (SoftVersion >> 8) & 0xFF; 
								TempData[8] = ProtocolVersion & 0xFF;  //协议版本
								TempData[9] = (ProtocolVersion >> 8) & 0xFF;
								TempData[10] = TimeTeamp & 0xFF;       //时间戳
								TempData[11] = (TimeTeamp >> 8) & 0xFF;
								TempData[12] = (TimeTeamp >> 16) & 0xFF;
								TempData[13] = (TimeTeamp >> 24) & 0xFF;
							
								AndOtaFileInfoProcess();  //升级之前初始化OTA信息
								break;
								
							default:
								break;
						}
						
						for(;AndCanInfo.MultiData.CurrentPackIndex <= AndCanInfo.MultiData.TotalPack ; AndCanInfo.MultiData.CurrentPackIndex++)
						{
							TxMsg.Data[0] =  AndCanInfo.MultiData.CurrentPackIndex;
							if(AndCanInfo.MultiData.CurrentPackIndex == AndCanInfo.MultiData.TotalPack)
							{
								for(int i = 0 ; i < 7 ; i ++)
								{
									if((AndCanInfo.MultiData.CurrentPackIndex-1)*7 + i < AndCanInfo.MultiData.PackBytes)
									{
										TxMsg.Data[i+1] = TempData[(AndCanInfo.MultiData.CurrentPackIndex-1)*7+i];
									}else
									{
										TxMsg.Data[i+1] = 0xFF;
									}
								}
							}else
							{
								TxMsg.Data[1] = TempData[(AndCanInfo.MultiData.CurrentPackIndex-1)*7+0];
								TxMsg.Data[2] = TempData[(AndCanInfo.MultiData.CurrentPackIndex-1)*7+1];
								TxMsg.Data[3] = TempData[(AndCanInfo.MultiData.CurrentPackIndex-1)*7+2];
								TxMsg.Data[4] = TempData[(AndCanInfo.MultiData.CurrentPackIndex-1)*7+3];
								TxMsg.Data[5] = TempData[(AndCanInfo.MultiData.CurrentPackIndex-1)*7+4];
								TxMsg.Data[6] = TempData[(AndCanInfo.MultiData.CurrentPackIndex-1)*7+5];
								TxMsg.Data[7] = TempData[(AndCanInfo.MultiData.CurrentPackIndex-1)*7+6];
							}
							
							TxMsg.ExtId = AndID.ExtID;
							queue_push_back(AndTxQueue, &TxMsg);
						}
						
					}
					return;
				}
				else if(AndCanRxMsgNow.Data[0] == 0x13)  //结束发送
				{
					return;
				}
			}
			break;

	#ifdef AND_OTA_FUNC
//		case PGN_BMS_OTA_STATE:
//			AndOtaInfo.ReqOtaInfo = 1;
//			return;
	//		break;
	#endif

		default:
			return;
	}

	TxMsg.ExtId = AndID.ExtID;
	queue_push_back(AndTxQueue, &TxMsg);
}

void AndCanBmsMsgProcess(void)
{
	u16 PgnReqCode;
	if (AndCanRxIDNow.Pdu1ID.PF == 0xEA || AndCanRxIDNow.Pdu1ID.PF == 0xEC)   //多包数据协议
	{
		if(AndCanRxIDNow.Pdu1ID.PF == 0xEA)
		{
			PgnReqCode = AndCanRxMsgNow.Data[0] | (AndCanRxMsgNow.Data[1] << 8) | (AndCanRxMsgNow.Data[2] << 16);
		}else if(AndCanRxIDNow.Pdu1ID.PF == 0xEC)
		{
			PgnReqCode = AndCanRxMsgNow.Data[5] | (AndCanRxMsgNow.Data[6] << 8) | (AndCanRxMsgNow.Data[7] << 16);
		}
		AndCanBmsMsgTransmit((BMS_PGN_E)PgnReqCode);
	}
}


void SlCanBmsReceiveProcess(void)
{
}


void AndCanBmsReceiveProcess(void)
{
    // TODO: 暂时屏蔽  
//#ifdef AND_OTA_FUNC
//	if (1 == AndOTAReceiveProcess())  //处理OTA数据
//	{
//		return;
//	}
//#endif

//	// 响应请求
//	if (AndCanRxIDNow.Pdu1ID.PF <= PF_MAX_FOR_PDU1)
//	{
////		if (AndCanRxIDNow.Pdu1ID.DA == ID_BMS_NODE || AndCanRxIDNow.Pdu1ID.DA == ID_BC || AndCanRxIDNow.ExtID == BW_ID_SWITCH)
//		if (AndCanRxIDNow.Pdu1ID.DA == 0x71)
//        {
//			AndCanBmsMsgProcess();
//		}
//	}

}

void AndCanReceiveProcess(void)
{
//	// 下线时，清空SwRxQueue
//	if (0 == queue_pop_front(AndRxQueue, &AndCanRxMsgNow))
//	{
//		return;			// no data in queue
//	}
	
	ComOverSleepTimer = 0;
	MulBatStatus.Bits.CanAlone = 0;

	AndCanInfo.RxFlag = 1;
	AndCanRxIDNow.ExtID = AndCanRxMsgNow.ExtId;
    
	AndCanBmsReceiveProcess();
	
#ifdef MULTIPLE_PARALLEL	

	CanTxMessage TxMsg;
	
	if(MTCanReceiveProcess(AndCanRxMsgNow,&TxMsg))
	{
		queue_push_back(AndTxQueue, &TxMsg);
	}
    
#endif

#ifdef CAN_OTA_SL
	OtaSlReceiveProcess(AndCanRxMsgNow);
#endif

	//厂测指令
#if 1
	if (BW_ID_EXT_PC == AndCanRxMsgNow.ExtId)
	{
//////	BwCanBmsReceiveProcess(AndCanRxMsgNow);
	}
#endif

}

void AndCanTransmitProcess(void)
{
	CanTxMessage QueueMsg;

#ifdef AND_OTA_FUNC
	AndOTATransmitProcess();
#endif


	// 下线时，清空SwTxQueue
	if (MulBatStatus.Bits.Sleep || MulBatStatus.Bits.PowerOff || MulBatStatus.Bits.ShutDown)
	{
		AndCanInfo.TxPeriodTimer[0] = 0;
		AndCanInfo.TxPeriodTimer[1] = 0;
		AndCanInfo.TxPeriodTimer[2] = 0;
		AndCanInfo.TxPeriodTimer[3] = 0;
		AndCanInfo.TxPeriodTimer[4] = 0;
		AndCanInfo.TxPeriodTimer[5] = 0;
	}
	else if ( /*(AndCanInfo.BroadCaseTimer > 0)
			 &&*/ (0 == IS_FACTORY_TEST_MODE())
			 && (0 == BMS_IS_UPGRADING()) )
	{
		if (AndCanInfo.TxPeriodTimer[1] > 300/TIMEBASE_LOOP)		// 200mS定时发送帧
		{
			AndCanInfo.TxPeriodTimer[1] = 0;
			
//			SL_CanBmsMsgTransmit(STD_BMS_INFO1);

//			SL_CanBmsMsgTransmit(STD_BMS_INFO2);
//			SL_CanBmsMsgTransmit(STD_BMS_INFO3);
		}
	}
	else
	{
			//
	}
		

	// need test
	if (CAN_TxSTS_NoMailBox == CAN_TransmitState(AND_CAN_DEV))
	{
		return;
	}

	// pop msg from queue
	if (0 == queue_pop_front(AndTxQueue, &QueueMsg))
	{
		return;			// no data in queue
	}

	CAN_TransmitMessage(AND_CAN_DEV, &QueueMsg);
}

void AndCanInit(void)
{
//	AndHwCanInit();
//////	BwCanBmsRegister(AndTxQueue);
	TimerAndCanFlag = 0;

    AndCanInfo.BroadCaseTimer = BMS_CAN_BC_OUT_TIME;
    
    MulBatStatus.Bits.CanTO = 0;
    CanToTimer = 0; 
}


void AndCanProcess(void)
{
	static u8 LastSleep = 0;

	if (0==MulBatStatus.Bits.Sleep && 1==LastSleep)
	{
        CAN_5V_ON(); //        MCAN_VDD_ON();
		AndCanInit();
	}
	LastSleep = MulBatStatus.Bits.Sleep;
	
	if (AndCanInfo.RxFlag == 0)
	{
		AndCanInfo.RxOutTimer++;
		if (AndCanInfo.RxOutTimer > 5000)	// 5S
		{
			AndCanInfo.RxOutTimer = 0;
		}
	}
	else
	{
		AndCanInfo.RxFlag = 0;
		AndCanInfo.RxOutTimer = 0;
	}
}

void AndCanTimeOut(void)
{
#ifdef BOOTLOADER
	if(AppUpgradeTimer > 0)
	{
		AppUpgradeTimer--;
	}
#endif
}

void SlCanTimeOut(void)
{
	if (MulBatStatus.Bits.CanTO == 0)
	{
		CanToTimer++;
		if (CanToTimer > CAN_TIME_OUT_DELAY)
		{
			MulBatStatus.Bits.CanTO = 1;
		}
	}
}


void AndCanCtrl(void)
{
    #if(MUL_BAG_ENABLE == 1)
    MulBag_dataTransfer();
    #endif
	AndCanReceiveProcess();

	if (TimerAndCanFlag == 0)		// 1ms tick
		return;
	TimerAndCanFlag = 0;

	AndCanProcess();

	AndCanTransmitProcess();

  	AndCanTimeOut();
  	
  	SlCanTimeOut();

}
#endif

#if 1
uint16_t CheckSum_CheckMemory_X(uint32_t checkAddr, uint32_t length)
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

#endif

u8 ReadEcuChgPluginState(void)
{
	return Ecu_ChgPlugin;
}

u8 ReadEcuSleepState(void)
{
	return Ecu_Sleep;
}
#endif
