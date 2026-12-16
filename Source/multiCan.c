/******************************************************************************

                  版权所有 (C), 2001-2016, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : multican.c
  版 本 号   : 初稿
  作    者   : William
  生成日期   : 2025年1月6日 
  最近修改   :
  功能描述   : 多包并联通讯C源文件
  函数列表   :
  修改历史   :
  1.日    期   : 2025年1月6日  
    作    者   : William
    修改内容   : 创建文件

******************************************************************************/
/*MtBmsControlJudge()开始是并包逻辑*/

#include "board.h"
#include "multican.h"
#include "SW_Protocol_CRC.h"
#include "DataFlash.h"
#include "BmsCtrl.h"
#include "candrv.h"
#include "queue.h"
#include "AND_CAN_Protocol.h" 
#include "SW_Protocol_CRC.h"
#include "AfeFunctional.h"
#include "key.h"
#include "Calib.h" 
#include "CanApp.h"
#include "BatterCheck.h"
#include "McuHal_N32L40X.h"

void CompEn(bool en); /*比较器中断使能*/
    
/*
  1.准备4组uid、ucid、sn生成的8字节crc用于广播排队
  1.第一次启动0x1df8aa00 播报0xffffffff用于Uc_IdCrc同步信号，已经处于广播中的，需重新开始
  2.收到相同crc信息如果已经播报出去丢弃,并重启广播，否则自身进行切换并允许当前信息
  3.收到不一样记录则保存并顺延播报延时
  4.播报记录无变化200ms后停止播报
  5.连续100ms无收到数据
  6.按大小排队生成1-8的地址
  7.收到地址相同或自身地址超过8，重启广播 打开SAME_ADDR_RESET
  8.持续10s不收到主板数据，且无充放电电流，且无广播则关闭主动发送
  9.有按键按下或充电器插入，或外部有充电过温等待或有过流、短路等待需继续主动发送
*/   
#pragma pack(1)						// 按1字节对齐
typedef struct
{
	u8 SFunCode	: 8;   /*广播UCID校验码时为0，根据UCID自动生成,128位地址0x1FFF_F7C0*/
	u16 FunCode	: 8;   /*固定AA*/
	u8 CmdCode	: 3;
	u8 DesID	: 5;   /*固定1F*/
	u8 SouID	: 5;   /*固定1D*/
	u8 Unused	: 3;	
}MTCAN_ID;

static u32 Uc_IdCrc[CRC_GROUP_NUM][2]= {{0U}};
static uint8_t CurrentCrc = 0U;    /* 4组唯一码的校验码，优先第一组，有重叠则++ */
static uint8_t MyAddr = 0U;
static uint8_t BroadcastCount = 0U;  // 已发现的设备数量（不包括自己）
static uint8_t BroadcastMark = 0U;  /* 每次广播需要重新接收 */
static uint32_t MtBmsBroadcastAddr[BROAD_CAST_MAX_NUM][2] = {{0U}};
static uint16_t BroadcastDelay = 0U;  /* 广播延迟 */

static uint8_t MT_OkMark = 0U;              /* 并包获取地址成功标志 */
static uint8_t OtherDmosOutput = 0U;        /* 有外部的包已经开启放电 Mos */
static uint8_t OtherChgPlugin = 0U;         /* 有外部的包检测到充电器在 */
static uint8_t NoMainComMark = 0U;          /* 无主板通讯、无充放电流、无广播信息10s置位 */
static uint16_t NoMainTimer = 0U;           /* 无主定时器计数值 */
static uint8_t Delay_canTestmos = 0U;       /* 延迟 CAN 测试 MOS 管标志 */
int32_t OpaCurrent = 0L;             /* 其他包当前电流（有符号） */
static uint8_t MultiComWaitMark = 0U;       /* 过流、短路、充电器重新插入等原因需要等待恢复，通过IR=1实现，告诉对方必须等待 */
static uint8_t MultiOkDelay = 0U;           /* 多包就绪延时 */
static uint8_t MulToSigalDelay = 0U;        /* 多包转单包延时 */
uint8_t OtherDisOn = 0U;  /* 1--有外部的包已经开启放电Mos,跳过预放 */
uint8_t MulCommOpenChg = 0U;  /* 通信开充电判断，压差过大且自身高时，使用*/
uint8_t MulsingleMode = 0U;  /* 单包模式*/

/*充电异常*/
#define COC       1
#define CTOV      2
#define COT       15
/*放电异常*/
#define DOC       1
#define DSC       2
#define DOT       3
/*bms异常*/
#define FUSEERR   1
#define AFEERR    2
#define NTCERR    3   /*包含bms和mos的ntc*/
#define MOSERR    4
#define BATERR    5 
#define MCUERR    6 
#define MOSOT     15 

static uint8_t OtherBMS_IR[MAX_MT_NUM] = {0U};
MtBmsDataStr OtherBmsData[MAX_MT_NUM] = {0};
static MtBmsDataStr MyBmsData = {0};
static uint8_t MtBmsDataDelay[MAX_MT_NUM] = {0U};
/* 每次上电或按键闭合或异常恢复，检测到端口无电压，根据通讯和端口电压判断是否强开端口 */
static uint16_t Delay_check_pack_no_vol_power_on = 0U;  
static uint8_t PowerOnDelay = 0U;

int16_t OtherMaxCur = 0;   /* 并包的最大电流 */
int16_t OtherMinCur = 0;   /* 并包的最小电流 */
int16_t OtherTotalCur = 0; /* 其他包总电流 */
UmultiCondition  multiCondition;
//extern volatile uint32_t ChgCurAvg;
#pragma pack()	

//u8 MultiMessagetoUart(u8 *buf)
//{
//    u8 len;
//    len = sizeof(MyBmsData);
//    memcpy(buf,(u8 *)&MyBmsData,len);
//    *(buf+len) = MyAddr;
//    return len+1;
//}

void MtCanBroadcastAddInit(void)
{   /*用于广播本地唯一地址信息校验码的准备*/
    Uc_IdCrc[0][0] = SwCrc32(0,UC_ID_ADDR,16);
    Uc_IdCrc[0][1] = SwCrc32(0,UC_ID_ADDR,4);
    Uc_IdCrc[0][1] = SwCrc32(Uc_IdCrc[0][1],UC_ID_ADDR+12,4);
    if(Uc_IdCrc[0][0]==0xffffffff&&Uc_IdCrc[0][1]==0xffffffff)
        Uc_IdCrc[0][1]=1; // CRC(前4字节) + 继续CRC(地址12~15的4字节)
    
    Uc_IdCrc[1][0] = SwCrc32(0,UID_ADDR,12);//0XeeBBCCDD;//
    Uc_IdCrc[1][1] = SwCrc32(0,UID_ADDR,4);
    Uc_IdCrc[1][1] = SwCrc32(Uc_IdCrc[1][1],UID_ADDR+8,4);//0X33445566;//
    if(Uc_IdCrc[1][0]==0xffffffff&&Uc_IdCrc[1][1]==0xffffffff)
        Uc_IdCrc[1][1]=1;
    
    Uc_IdCrc[2][0] = SwCrc32(0,UID_ADDR,12);
    Uc_IdCrc[2][0] = SwCrc32(Uc_IdCrc[2][0],DataFlashAtOnceSave.QRCode,32);
    Uc_IdCrc[2][1] = SwCrc32(0,DataFlashAtOnceSave.QRCode,8);
    Uc_IdCrc[2][1] = SwCrc32(Uc_IdCrc[2][1],DataFlashAtOnceSave.QRCode+24,8);
    if(Uc_IdCrc[2][0]==0xffffffff&&Uc_IdCrc[2][1]==0xffffffff)
        Uc_IdCrc[2][1]=1;
    
    
    Uc_IdCrc[3][0] = SwCrc32(0,UC_ID_ADDR+10,6);
    Uc_IdCrc[3][0] = SwCrc32(Uc_IdCrc[3][0],DataFlashAtOnceSave.QRCode+16,16);
    Uc_IdCrc[3][1] = SwCrc32(0,UID_ADDR+4,8);
    Uc_IdCrc[3][1] = SwCrc32(Uc_IdCrc[3][1],DataFlashAtOnceSave.QRCode+16,16);
    if(Uc_IdCrc[3][0]==0xffffffff&&Uc_IdCrc[3][1]==0xffffffff)
        Uc_IdCrc[3][1]=1;
}
void MyMtCanAddrSet(void)
{/*根据广播收取信息进行地址识别准备*/
//    u8 i; 

//	#ifdef MY_ADDR_ID_2
    if(GetDetId() == 1)
    {
       MyAddr = CANAPP_NODE_ID;    
    }
    if(GetDetId() == 2)
    {
      MyAddr = CANAPP_NODE_PRAR_ID; 
    }
	   
//	#else
//		MyAddr = 1; 
//	#endif
//    if(BroadcastCount!=0) // TODO: Need to handle
//    { 
//        for(i=0;i<BroadcastCount;i++)
//        {
//            if(Uc_IdCrc[CurrentCrc][0]>MtBmsBroadcastAddr[i][0]
//                ||(Uc_IdCrc[CurrentCrc][0]==MtBmsBroadcastAddr[i][0]&&Uc_IdCrc[CurrentCrc][1]>MtBmsBroadcastAddr[i][1]))
//                {
//                    MyAddr ++; 
//                }          
//        }
//    }
    BroadcastMark = 0; 
}
void BroadcastMessage(CanRxMessage *RxMsg)
{/*广播信息及地址信息处理，判断重复接收和地址重叠则丢弃并更换*/
    static u8 delayAddrSameReset; 
    u8 i;
    u32 can_data1,can_data2;
   i=(*RxMsg).StdId&0x0f; 
    if(i>0)
    {   /*接收标准地址*/
        #ifdef SAME_ADDR_RESET
        if(i == MyAddr) // ||MyAddr>MAX_MT_NUM)
        {/*有重复地址，则需要重启广播*/
            if(delayAddrSameReset++>SAME_ADD_CHECK_RESET_DELAY) /*50ms*10*/
            {
                BroadcastCount = 0; 
                BroadcastDelay = 0;
                MyAddr = 0;
            }
            return;
        }
        #endif
        /*数据接收解码处理*/
        ////////////////////////////////////////////////////////////////////
        if(i<=MAX_MT_NUM)
        { 
            if(MtBmsDataDelay[i-1]!=0&&MT_OkMark==0x5a)/*收到两次有效数据，允许并包判断*/
            {
                MT_OkMark=0x5b;
            }
            MtBmsDataDelay[i-1]=MT_BMS_DATA_DELAY;  
            if((((*RxMsg).StdId & 0x70F) == 0x704)||((((*RxMsg).StdId & 0x70F) == 0x709))) //  if(((*RxMsg).StdId & 0x1AF) >= 0x1A1)
            {
               memcpy((u8*)&OtherBmsData[i-1],RxMsg->Data,8);
            }  
        }
        ////////////////////////////////////////////////////////////////////
    }
    else if(i==0)
    {   /*接收广播排名*/ 
        if(BroadcastMark==0)
        {/*接收到广播信息则需要重启广播*/
            BroadcastMark = 0X5A;
            BroadcastCount = 0; 
            BroadcastDelay = 0;
            MyAddr = 0;  // 接入新包，重新判断；
            NoMainTimer = 0;/*接收到广播需要响应*/
        }
        if(BroadcastDelay>BROAD_CAST_TIME)
            BroadcastDelay = BROAD_CAST_TIME;
        can_data1 = ((*RxMsg).Data[0]<<24)+((*RxMsg).Data[1]<<16)+((*RxMsg).Data[2]<<8)+(*RxMsg).Data[3];
        can_data2 = ((*RxMsg).Data[4]<<24)+((*RxMsg).Data[5]<<16)+((*RxMsg).Data[6]<<8)+(*RxMsg).Data[7];
        if(can_data1 ==0xffffffff && can_data2 == 0xffffffff)
        { /*收到0xffffffff说明有一个才开始广播，重新开始播报，可以全部重新开始*/
            BroadcastDelay = 0;
            MyAddr = 0;
            BroadcastCount = 0; 
            return;
        } 
        if(BroadcastCount==0)
        {/*第一次接收*/
            BroadcastDelay = 0;
            if(Uc_IdCrc[CurrentCrc][0]==can_data1&&Uc_IdCrc[CurrentCrc][1]==can_data2)
            {/*收到和自身一样，则换一组*/
                if(CurrentCrc<CRC_GROUP_NUM-1)
                    CurrentCrc++;
                else 
                    CurrentCrc = 0; 
                if(BroadcastMark<0x5a+BROAD_FF_TIMES)
                {/*还未广播，可以接收*/
                    MtBmsBroadcastAddr[0][0]=can_data1; 
                    MtBmsBroadcastAddr[0][1]=can_data2; 
                    BroadcastCount ++; 
                }
                else
                {/*启动一次丢数据*/ 
                    BroadcastMark = 0x5a; 
                }
            }
            else 
            { /*未收到和自身一样的可以缓冲*/
                MtBmsBroadcastAddr[0][0]=can_data1; 
                MtBmsBroadcastAddr[0][1]=can_data2; 
                BroadcastCount ++;  
            } 
        }
        else if(BroadcastCount<BROAD_CAST_MAX_NUM)
        {
            if(Uc_IdCrc[CurrentCrc][0]==can_data1&&Uc_IdCrc[CurrentCrc][1]==can_data2)
            {/*接收到相等，需要挪位*/
                if(CurrentCrc<CRC_GROUP_NUM-1)
                    CurrentCrc++;
                else 
                    CurrentCrc = 0; 
                if(BroadcastMark<0x5a+BROAD_FF_TIMES)
                {/*还未广播发送则可以接收当前信息*/
                    for(i=0;i<BroadcastCount;i++)
                    {/*本地已接收到相等则不处理*/
                        if(MtBmsBroadcastAddr[i][0]==can_data1&&MtBmsBroadcastAddr[i][1]==can_data2)
                        { 
                            break;
                        }
                    }
                    if(i>=BroadcastCount)
                    {
                        MtBmsBroadcastAddr[BroadcastCount][0]=can_data1; 
                        MtBmsBroadcastAddr[BroadcastCount][1]=can_data2; 
                        BroadcastCount++;
                        BroadcastDelay = 0;
                    }
                }
                else
                {
                    BroadcastMark = 0x5a;
                    BroadcastDelay = 0; 
                }
            }
            else
            {/*正常接收处理*/
                for(i=0;i<BroadcastCount;i++)
                {/*本地已接收到相等则不处理*/
                    if(MtBmsBroadcastAddr[i][0]==can_data1&&MtBmsBroadcastAddr[i][1]==can_data2)
                    { 
                        break;
                    }
                }
                if(i>=BroadcastCount)
                {
                    MtBmsBroadcastAddr[BroadcastCount][0]=can_data1; 
                    MtBmsBroadcastAddr[BroadcastCount][1]=can_data2; 
                    BroadcastCount++;
                    BroadcastDelay = 0;
                }
            }
        }
        else
        {
            /*接收的缓冲超，需要重新开始*/
            for(i=0;i<BroadcastCount;i++)
            {/*本地已接收到相等则不处理*/
                if(MtBmsBroadcastAddr[i][0]==can_data1&&MtBmsBroadcastAddr[i][1]==can_data2)
                { 
                    break;
                }
            }
            if(i>=BroadcastCount)
            {
                BroadcastMark = 0x5a; 
                BroadcastDelay = 0;   
            }
        }
    } 
}
u8 MTCanReceiveProcess(CanRxMessage RxMsg, CanTxMessage *TxMsg)
{ /*数据接收解码*/
    if ((RxMsg.StdId&0x7f0) != MT_CAN_BASE_ID)
    {
//        NoMainTimer = 0;
//        if(MT_CAN_TEST_ID == RxMsg.StdId) /*测试控制指令*/
//        {
//            if(RxMsg.Data[0]==0xa5&& RxMsg.Data[1]==0x5a) 
//            {
//                MulBatStatus.Bits.PowerOff = 1;
//                ShutDownTimer = 50;
//            }
//            if(RxMsg.Data[0]==0x5a&& RxMsg.Data[1]==0xa5&&(MulBatStatus.Bits.DetIn==0)&&(MulBatStatus.Bits.Active==0))
//            {
//                MtBmsAllow.bit.CanTestMark = 1;
//                Delay_canTestmos = 0;
//                 BmsSetFactoryTest(true); // ENTER_FACTORY_TEST_MODE();
//            }
//            else MtBmsAllow.bit.CanTestMark = 0;
//        }
        return 0;
    }
	if (RxMsg.DLC < 2)
	{
		return 0;
	}
    BroadcastMessage(&RxMsg);
    return 0;
	
}

// 步骤 一：CAN 总线检查与通讯总开关判断
#if 1
void MTCanTxMessageInit(CanTxMessage *TxMsg)
{/*can发送准备*/  
	(*TxMsg).ExtId = 0;	
	(*TxMsg).StdId = MT_CAN_BASE_ID+MyAddr;
	(*TxMsg).IDE = CAN_ID_STD;			// 标准帧标识符
	(*TxMsg).RTR = CAN_RTRQ_DATA;
}
uint8_t Maxmark = 0U;   /* 最大标记 */
uint8_t MaxNum   = 0U;  /* 最大编号 */
uint8_t TotalNum = 0U;  /* 总并包数目 */
/*Maxmark=0单包/=0x5a最大包/=0xa5不是最大包，MaxNum最大包数量(包括自己)，TotalNum总并包数量(包括自己)*/
void CheckCanOffLine(void) 
{/*检测can不在线或异常*/
	static uint8_t delayCheckCanErr = 0U;
	static uint8_t delayClrCanErr  = 0U;
	static uint8_t clrCheckCanErr  = 0U;
    // 1、关机或产测模式下的特殊处理： 不检测离线；
    if (true == BmsIsShutdown())
    {
        MulBatStatus.Bits.CanErr=0; 
        delayCheckCanErr = 0;
        return;
    }
    if(IS_FACTORY_TEST_MODE())
    {/*产测模式下不让can异常影响正常充放电*/
        MulBatStatus.Bits.CanErr=0; 
        delayCheckCanErr = 0;
    }
    // 2、11个周期保护，11个周期恢复；
    if(CAN->ESTS&0X74) 
    {
        if(delayCheckCanErr++>10)
        {
//            MulBatStatus.Bits.CanErr=1; // 取消，20260714
            MT_OkMark = 0;
            for(u8 i=0;i<MAX_MT_NUM;i++)
                MtBmsDataDelay[i]=0;
            /*用于休眠时判断如何补偿soc及进入休眠的电流条件*/
            Maxmark = 0;
            MaxNum = 0;
            TotalNum = 1;     
            Dis_Sleep_Cur_V = DIS_SLEEP_CUR_MIN; // 设为最小值（避免异常电流影响休眠判断
        }
    }
    if(delayCheckCanErr&&(CAN->ESTS&0X74)==0)
    {
        if(clrCheckCanErr++>10)
            delayCheckCanErr = 0;
    }
    else clrCheckCanErr = 0;
    if(MulBatStatus.Bits.CanErr)
    {
        delayCheckCanErr = 0;
        if(CAN->ESTS&0X74)
            delayClrCanErr = 0;
        if(delayClrCanErr++> 10)
        {
            MulBatStatus.Bits.CanErr = 0;
            NoMainComMark = 0;
        }
        MyAddr = 0; 
        BroadcastMark=0; 
    }
    else delayClrCanErr = 0;
}
#endif 


// 步骤 二：地址分配阶段（广播模式）   
//  步骤 三：正常通讯阶段（周期发送并包数据）
#if 1
void MulCommStepControl(void)
{
     CanTxMessage TxMsg;
    //// 步骤 2：地址分配阶段（广播模式）
    /*自身地址为0，则需先启动广播200ms*/
    if(MyAddr==0||BroadcastMark>=0X5a)
    {
        BroadcastDelay++;
        if((BroadcastDelay%2)==1&&BroadcastDelay<BROAD_CAST_TIME)
        { 
            MyAddr = 0;
            MTCanTxMessageInit(&TxMsg);  
            MtCanBroadcastAddInit();
            if(BroadcastMark >= 0x5a+BROAD_FF_TIMES)
            {
                TxMsg.Data[0] = Uc_IdCrc[CurrentCrc][0]>>24; 
                TxMsg.Data[1] = Uc_IdCrc[CurrentCrc][0]>>16; 
                TxMsg.Data[2] = Uc_IdCrc[CurrentCrc][0]>>8; 
                TxMsg.Data[3] = Uc_IdCrc[CurrentCrc][0]>>0; 
                TxMsg.Data[4] = Uc_IdCrc[CurrentCrc][1]>>24; 
                TxMsg.Data[5] = Uc_IdCrc[CurrentCrc][1]>>16; 
                TxMsg.Data[6] = Uc_IdCrc[CurrentCrc][1]>>8; 
                TxMsg.Data[7] = Uc_IdCrc[CurrentCrc][1]>>0;
            }
            else
            {   /*第一次广播发ff，用于同步*/
                memset(TxMsg.Data,0xff,8);
                BroadcastCount = 0; 
                BroadcastDelay=0;
            }
            TxMsg.DLC = 8;
            queue_push_back(AndTxQueue, &TxMsg);
            if(BroadcastMark<0x5a)
                BroadcastMark=0x5a;
            else if(BroadcastMark<0x5a+BROAD_FF_TIMES)
                BroadcastMark ++;
        }
        if(BroadcastDelay>BROAD_CAST_TIME+SET_ADDR_TIME)
        {
            MyMtCanAddrSet();
            BroadcastDelay = 0;
        }
        MT_OkMark = 0;
    }
    else   //  步骤 3：正常通讯阶段（周期发送并包数据
    {      /****条件：地址已分配且未处于广播模式****************************/
        /*周期进行并包播报*/
        BroadcastDelay++;
        if(BroadcastDelay>=MT_SEND_TIME)
        {
            BroadcastDelay = 0;
            MTCanTxMessageInit(&TxMsg); 
            #if 0    
            TxMsg.Data[0] = Uc_IdCrc[CurrentCrc][0]>>24; 
            TxMsg.Data[1] = Uc_IdCrc[CurrentCrc][0]>>16; 
            TxMsg.Data[2] = Uc_IdCrc[CurrentCrc][0]>>8; 
            TxMsg.Data[3] = Uc_IdCrc[CurrentCrc][0]>>0; 
            TxMsg.Data[4] = Uc_IdCrc[CurrentCrc][1]>>24; 
            TxMsg.Data[5] = Uc_IdCrc[CurrentCrc][1]>>16; 
            TxMsg.Data[6] = Uc_IdCrc[CurrentCrc][1]>>8; 
            TxMsg.Data[7] = BroadcastCount;//Uc_IdCrc[CurrentCrc][1]>>0;
            #else
            memcpy(TxMsg.Data,(u8*)&MyBmsData,8);
            if(NoMainComMark>=0x5a)
            {
                TxMsg.Data[7] = 0;
                NoMainComMark++;
            }
            if(MultiComWaitMark==0x5a)/*通知外部还需继续维持并包*/
                TxMsg.Data[7] = 1;
    //                TxMsg.Data[7] = BroadcastCount;//Uc_IdCrc[CurrentCrc][1]>>0;
            #endif
            TxMsg.DLC = 8;
            queue_push_back(AndTxQueue, &TxMsg);
        }
        MT_OkMark = 0X5A;  // 收到对方数据，MyAddr不为0，然后MT_OkMark就有值，可以并机判断；
    }
}
#endif

 // 步骤 四：分布式节点生命周期管理
 #if 1
void NodeLifeCycleManage(void)
{
    u8 irIsOne;   /*接收数据中任意一个ir为1，则改标志置位，一直发送数据且不可发0，等待都为0才倒计时休眠*/
    u8 irNoZero;  /*接收数据中任意一个ir不为0，则改标志置位，一直发送数据且可以发0，等待都为0才倒计时休眠*/
    u8 i = 0U;
    irIsOne = 0; 
    irNoZero = 0;
    for(i=0;i<MAX_MT_NUM;i++)
    {/*并包数据有更新的有效倒计时*/
        if(MtBmsDataDelay[i]>0)
        {
            if(OtherBmsData[i].iR!=0||DisCurAvg > Dis_Sleep_Cur_V||ChgCurAvg >CHG_SLEEP_CUR)/*对方主动暂停通讯则不启动倒计时*/
                MtBmsDataDelay[i]--; 
            if(OtherBmsData[i].iR==1)
                irIsOne=0x5a;/*识别到有内阻=1的传递，表明对方要求需要继续通讯*/
            if(OtherBmsData[i].iR>1)
                OtherBMS_IR[i]= OtherBmsData[i].iR;
            if(OtherBmsData[i].iR)
                irNoZero = 0x5a;
        }
    }
    /*总线ir有=1，则需要维持通讯，且不能发0，总线ir>1，也需要维持通讯，但能发0，总线有任意不为0，则需要继续倒计时，预防拔出识别不到*/
    if(irIsOne) /*总线上有1，则需要一直通讯，且本地不能发0*/
        NoMainTimer = 0;   
    if(irNoZero)/*总线上不为0且不为1，本地需要发0则可以维持发0*/
    {
        /*任意一个不为0则需要继续发送等待同步进入休眠*/
        if(NoMainComMark>=0x5a)
            NoMainComMark = 0x5a;
    }
    if(irNoZero||NoMainComMark<0x5a)
    { /*有任意一个不为0，需要继续发送的情况下，为0的需要继续倒计时--,防止在此时间段拔出发0的，造成识别不到*/
        for(i=0;i<MAX_MT_NUM;i++)
        {
            if(MtBmsDataDelay[i]>0)
            {
                if(OtherBmsData[i].iR==0&&DisCurAvg <= Dis_Sleep_Cur_V&&ChgCurAvg <=CHG_SLEEP_CUR)
                    MtBmsDataDelay[i]--; 
            }
        }
    }
}
#endif

 
 
 // 步骤 五：并包逻辑处理
 #if 1
/*888888888888888888888888888888888888888888888888888888888888888*/
/*                         并包判断                              */
/*888888888888888888888888888888888888888888888888888888888888888*/
/*1.有更低的包，且((其他更低包没开Cmos且(更低包不允许充电或高压包无充电器))或(其他更低包开了Cmos且本地>1A充电电流))；单包或最低的包快速延迟开DMOS；
  2.有更高的包，且（（其他更高包没开Dmos且（更高包不允许放电或系统有充电电流或更高包充电器在））或(更高包开了但本地有放电电流>1A)）；单包或最高的包快速延迟开CMOS；
  3.当前包不为最低电压，且(有充电电流或最高包有充电器)且总线有低压包能进入充电且总线无放电电流且其他最低包cmos关闭）或不能放电, 延迟判断关DMOS;  
  4.（不是最高包且(是最低包或最低包关Cmos)，且其他高压包能放电，且（本地和系统无充电电流或（本地充电>5A，外部放电>5A）），且其他高压包dmos关闭， 或 不能充电 或 （是最低包且本地有充电电流但外部是放电电流; 或高压包放电且mos开且本地允许，延迟关CMOS

  5.识别到单机模式，需端口电压小于过放电压才允许开放电MOS;
  6.通讯链路异常，端口无电压，尝试开放电MOS 1s建立通讯

  7.本地有放电异常，关DMOS允许信号，增加再开MOS延时，防止本地在允许后进入异常关MOS，但并网允许还是有效，恢复后直接并网产生对充；
  8.本地有充电异常，关CMOS允许信号，增加再开MOS延时，防止本地在允许后进入异常关MOS，但并网允许还是有效，恢复后直接并网产生对充；
  9.低压包充电中识别到充电器移除，关CMOS允许信号，增加再开CMOS延时，防止出现高压包再开DMOS时产生对充
  10.在充电mos不允许情况下判断是不是充电过温引起，当前为最大包则周期允许（无放电电流17s周期，有放电电流7s周期），保证并包时能探测到合适并包点且无充电电流
*/
void  MtBmsControlJudge(void)
{
#if 1    
/****步骤 1：数据初始化与本地状态更新*************************************************************************/
    MtBmsControlValueUpdate();
 /****步骤 2：并包条件判断************************************************************************************/   
    multiCondition.condition&=0x01;  
    /*如果和detin关联，需要让detin检测时间变长？*/
    if((MT_OkMark>=0x5a ||MulBatStatus.Bits.CanErr==0||SingleMosOnMark==0x5a)
        &&MulBatStatus.Bits.DetIn
        &&MulBatStatus.Bits.Active)
    {/*并包获取地址成功，或无通讯异常，进入mos控制判断，并包获取地址成功才可以进行开关mos控制,重新广播期间暂停mos控制，维持原状*/
/****步骤 3：遍历所有并联包，计算全局参数与条件标志************************************************************/           
        LookUpValidBagNum();
/****步骤 4：电流状态更新**************************************************************************************/  
        UpdateOtherCurState();
/****步骤 5：主要 MOS 控制逻辑（延迟计数器 + 条件判断）********************************************************/ 
         MainMosCtrlLogic();
    }
    else/*det移除或(通讯断链失效且地址失效)*/
    {   
/****步骤 8：det移除 / 通讯异常处理****************************************************************************/  
        NotFitMultConditionHandle();   
    }
    
	if ((MtBmsAllow.bit.ChgMosAllow == 0 ||          // 条件A
        OtherMaxCur > CHG_SMALL_CUR/10 ||           // 条件B
        OtherTotalCur < -Dis_Sleep_Cur_V/10)        // 条件C
        && MulBatStatus.Bits.Chg)                   // 本包处于充电状态
    {/*本地充电允许，但外部充电电流大于截止 或 不具备开充电MOS情况下 或 外部其他包为放电电流, 不判断本地充电小电流截止*/
        ChgMultClrSmall();   
    }
   
/****步骤 9：按键断开与复位***************************************************************/    
    /*按键断开后重新接入需要重连**/
	NO_Det_ValueInit();
    /*充电器插入需要通知对方继续通讯,在MTCanCtrl中判断**/
    ChgPlugin_HoldComm();

/****步骤10 产测模式强制开 MOS************************************************************/       
    TestModeEnable_Mos();

    #ifndef MULTIPLE_PARALLEL
    MtBmsAllow.bit.DisMosAllow=1;
    MtBmsAllow.bit.ChgMosAllow=1;
    #endif
		
/****步骤11 外部 MOS 状态影响本地Mos******************************************************/    
  OtherMosStatusAffectMyMos(OtherDisOn);  

/****步骤7 辅助函数调用*******************************************************************/      
#ifdef ADCOMPUTERIR 
void SyncVIManage(void); 
    SyncVIManage();
#endif
    CanErrReCheck();  /*自动恢复的场景，如果canerr，且端口电压很低，放电异常或故障恢复，需要重新尝试连接*/  
    // CheckCDmosAndCur(); /*预防性判断只开充电或只开放电下出现放电电流或充电电流的保护--自身函数会判断，冗余*/
#endif    
    HandleCompCur(&multiCondition);/*针对多包并联下放电或充电，移除或故障下的快速切换*/ 
    // CheckSingleMosOnMarkToClr();/*单包开mos标志清除判断*/
}
#endif



/****步骤 1：数据初始化与本地状态更新****************************************************************************************************/
#if 1
void MtBmsControlValueUpdate(void)
{
        MyBmsData.packVol = mulBatData.VolStack/10;
    // if((mulBatData.cur>1000))        
         MyBmsData.cur = mulBatData.cur/10; 
    // else 
    //     MyBmsData.cur = mulBatData.cadc/10; 
//    if((BatOpaCurGet()+3000<mulBatData.cadc&&BatOpaCurGet()<-1000)||(BatOpaCurGet()>mulBatData.cadc+3000&&BatOpaCurGet()>1000))        
//        MyBmsData.cur = BatOpaCurGet()/10; 
//    else 
//        MyBmsData.cur = mulBatData.cadc/10; 
    MyBmsData.iR = 10;//computeriRAVE;//INTERNAL_RES;   交流内阻:20mR //TODO: 电池包实测；
    LjhTest5 = MyBmsData.iR;
    MyBmsData.MTBmsStatus.bits.cmosStatus = MulBatStatus.Bits.AfeChg;
    MyBmsData.MTBmsStatus.bits.dmosStatus = MulBatStatus.Bits.AfeDsg;
    MyBmsData.MTBmsStatus.bits.dis = MulBatStatus.Bits.Dis;
    MyBmsData.MTBmsStatus.bits.chg = MulBatStatus.Bits.Chg;
    MyBmsData.MTBmsStatus.bits.chgPlugIn = MulBatStatus.Bits.ChgPlugin;
    // BMS 整体错误标志：放电保护中非特定位（去掉深度过放）>0 或 充电保护中非特定位（无过压、满充）>0 
    // 或 硬件故障 >0 或 充电过压二级标志
    // MyBmsData.MTBmsStatus.bits.bmsErr = (MulBatStatus.Bytes.DisProt&0XBf)>0||(MulBatStatus.Bytes.ChgProt&0X7E)>0||MulBatStatus.Bytes.HardFault>0||MulBatStatus.Bits.ChgOV2?1:0;
    // 充电错误标志：充电保护（无过压、满充）>0 或 硬件故障 或 充电过压二级
    // MyBmsData.MTBmsStatus.bits.chgErr = (MulBatStatus.Bytes.ChgProt&0X7E)>0||MulBatStatus.Bytes.HardFault||MulBatStatus.Bits.ChgOV2?1:0;
    // 特殊处理：如果是充电过温（ChgOT）或充电 MOS 过温（ChgMOT）
    if(MulBatStatus.Bits.ChgOT||MulBatStatus.Bits.ChgMOT)
    {
        if((MulBatStatus.Bytes.ChgProt&0xcf)==0&&MulBatStatus.Bytes.HardFault==0&&MulBatStatus.Bits.ChgOV2==0)
            MyBmsData.MTBmsStatus.bits.chgErr = 15;
    }
    // 深度过放 过流  放电过流锁 短路 过温  MOS过温
    // MyBmsData.MTBmsStatus.bits.disErr = (MulBatStatus.Bytes.DisProt&0XBE)>0||MulBatStatus.Bytes.HardFault?1:0;
    // MyBmsData.MTBmsStatus.bits.chgOv = MulBatStatus.Bits.ChgOV||MulBatStatus.Bits.ChgFC;
    // MyBmsData.MTBmsStatus.bits.disUV = MulBatStatus.Bits.DisUV || MulBatStatus.Bits.DisDUV;
    MyBmsData.MTBmsStatus.bits.key = (MulBatStatus.Bits.KeyOn && MulBatStatus.Bits.Active);
    MyBmsData.MTBmsStatus.bits.id = MulBatStatus.Bits.DetIn;
    MyBmsData.MTBmsStatus.bits.powerDown = MulBatStatus.Bits.ShutDown;
//    extern u8 syncvolnum;
//    MyBmsData.MTBmsStatus.bits.nc = syncvolnum;
	
    
    #if 0
    MtBmsDataDelay[1]=10;
    OtherBmsData[1].packVol = 4100;
    OtherBmsData[1].cur = 0;
    OtherBmsData[1].iR = 10;
    OtherBmsData[1].MTBmsStatus.byte[0]=0;
    OtherBmsData[1].MTBmsStatus.byte[1]=0x3;
    OtherBmsData[1].MTBmsStatus.byte[2]=0;
    
    MtBmsDataDelay[0]=10;
    OtherBmsData[0].packVol = 4300;
    OtherBmsData[0].cur = 0;
    OtherBmsData[0].iR = 10;
    OtherBmsData[0].MTBmsStatus.byte[0]=0;
    OtherBmsData[0].MTBmsStatus.byte[1]=0x3;
    OtherBmsData[0].MTBmsStatus.byte[2]=0;
    static u16 delaychange;
    if(delaychange++>500)
    {
        OtherBmsData[0].MTBmsStatus.byte[1]=0x0;
    }
    if(delaychange>1000)
        delaychange = 0;
    #endif
#if (INSERT_ENABLE == 1) 
    extern MtBmsDataStr MtBmsDataInsert[1];
     extern uint8_t AcCanAPP_insertMode;
     if(AcCanAPP_insertMode & 0x30) 
    {
        OtherBmsData[0].packVol =  MtBmsDataInsert[0].packVol;
        OtherBmsData[0].cur =  MtBmsDataInsert[0].cur;
        OtherBmsData[0].iR = MtBmsDataInsert[0].iR;
        OtherBmsData[0].MTBmsStatus.byte[0]= MtBmsDataInsert[0].MTBmsStatus.byte[0];
        OtherBmsData[0].MTBmsStatus.byte[1]= MtBmsDataInsert[0].MTBmsStatus.byte[1];
        OtherBmsData[0].MTBmsStatus.byte[2]= MtBmsDataInsert[0].MTBmsStatus.byte[2];
        
        OtherBmsData[1].packVol =  MtBmsDataInsert[0].packVol;
        OtherBmsData[1].cur =  MtBmsDataInsert[0].cur;
        OtherBmsData[1].iR = MtBmsDataInsert[0].iR;
        OtherBmsData[1].MTBmsStatus.byte[0]= MtBmsDataInsert[0].MTBmsStatus.byte[0];
        OtherBmsData[1].MTBmsStatus.byte[1]= MtBmsDataInsert[0].MTBmsStatus.byte[1];
        OtherBmsData[1].MTBmsStatus.byte[2]= MtBmsDataInsert[0].MTBmsStatus.byte[2];
    }    
#endif
}
#endif 

/****步骤 2：并包条件判断****************************************************************************************************/   
/****步骤 3：遍历所有并联包，计算全局参数与条件标志**************************************************************************************/           
#if 1
uint16_t my_valid_vol = 0;
void  LookUpValidBagNum(void)
{
    uint8_t multiPackNum = 0U;
    uint16_t otherMaxPackVol = 0U;  /* 并包的最大电压 */
    uint16_t otherMinPackVol = 0U;  /* 并包的最小电压 */
    int32_t crv   = 0L;  /* 10mV union */
    int32_t mycrv = 0L;  /* 10mV union */
    uint8_t i = 0U;
    
    multiPackNum = 0;  // 有效并联包数量（不包含本机）
    otherMinPackVol=0xffff;
    otherMaxPackVol=0;
    OtherMaxCur = -32760;
    OtherMinCur = 32760;
    OtherTotalCur = 0;
    mycrv = (s32)MyBmsData.cur*MyBmsData.iR/100; // 1mohm
    multiCondition.bit.otherMinBatOffCmos=1;
    multiCondition.bit.otherMaxBatOffDmos=1;
    multiCondition.bit.qOtherMinBatOffCmos=1;
    multiCondition.bit.qOtherMaxBatOffDmos=1;
    for(i=0;i<MAX_MT_NUM;i++)
    {
        if(MtBmsDataDelay[i])   // 数据有效标志非0，表示该包在线且数据已更新
        {/*1、并入包数据有效下则可以进行并包判断*/
            if((OtherBmsData[i].MTBmsStatus.bits.disErr||OtherBmsData[i].MTBmsStatus.bits.bmsErr)&&OtherBmsData[i].MTBmsStatus.bits.dmosStatus==0)
            {
                // no action,别的地方会处理MOS的；
            }
            if(OtherBmsData[i].MTBmsStatus.bits.chgPlugIn&&OtherBmsData[i].MTBmsStatus.bits.chgErr==15)
            {/*2、处于充电过温等待，表示总线上存在一个因过温而暂时无法充电、但充电器还在的包*/ 
                multiCondition.bit.otherBatChgWait = 1; 
            } 
            /*3、找最大、最小总线电压*/ 
            // 外部最高包的状态：1）（过充或放电mos切断）且有充电器在 2）充电器是否在；
             crv = (s32)OtherBmsData[i].cur*OtherBMS_IR[i]/100; 
            if(otherMaxPackVol<OtherBmsData[i].packVol-crv)
            {
                otherMaxPackVol = OtherBmsData[i].packVol-crv;  
                if(OtherBmsData[i].MTBmsStatus.bits.chgPlugIn&&(OtherBmsData[i].MTBmsStatus.bits.chgOv||OtherBmsData[i].MTBmsStatus.bits.dmosStatus==0))
                    multiCondition.bit.otherMaxBatOV_andChgIn = 1;
                else
                    multiCondition.bit.otherMaxBatOV_andChgIn = 0;
                if(OtherBmsData[i].MTBmsStatus.bits.chgPlugIn)
                    multiCondition.bit.maxBatChgPlugIn = 1;
                else
                    multiCondition.bit.maxBatChgPlugIn = 0;
            }
            if(otherMinPackVol>OtherBmsData[i].packVol-crv)
            {
                otherMinPackVol = OtherBmsData[i].packVol-crv; 
            }
            /*4、进入并包300mv*/
            if(OtherBmsData[i].packVol-crv+VOL_OFFER<MyBmsData.packVol-mycrv)
            {/*判断是否存在更低包，压差大于300*/
                if(OtherBmsData[i].MTBmsStatus.bits.chg)/*有更低的包允许充电*/
                    multiCondition.bit.otherMinBatEnChg=1;
                if(OtherBmsData[i].MTBmsStatus.bits.cmosStatus)/*有更低的包充电mos开，则清零*/
                    multiCondition.bit.otherMinBatOffCmos=0;
                multiCondition.bit.otherIsMinBat = 1; /*总线存在更低包*/
            }
            if(OtherBmsData[i].packVol-crv>MyBmsData.packVol-mycrv+VOL_OFFER)
            {/*判断是否存在更高包，压差大于300*/
                if(OtherBmsData[i].MTBmsStatus.bits.dis)/*有更高的包允许放电*/
                    multiCondition.bit.otherMaxBatEnDsg=1;
                if(OtherBmsData[i].MTBmsStatus.bits.dmosStatus)/*有更高的包放电mos开，则清零*/
                    multiCondition.bit.otherMaxBatOffDmos=0;
                multiCondition.bit.otherIsMaxBat = 1; /*有更高的包在并包*/
            }
            
            if(OtherBmsData[i].MTBmsStatus.bits.dmosStatus)	/*有外部的包已经开启放电Mos*/
            {
                OtherDisOn = 1;
            }
            
            /*5、退出并包0.8v*/
            if(OtherBmsData[i].packVol-crv+Q_VOL_OFFER<MyBmsData.packVol-mycrv)
            {/*判断更低包，大于800*/
                // if(OtherBmsData[i].MTBmsStatus.bits.chg)/*有更低的包充电允许 则置位*/
                //     multiCondition.bit.qOtherMinBatEnChg=1;
                // if(OtherBmsData[i].MTBmsStatus.bits.cmosStatus)/*有更低的包充电mos开，则清零*/
                //     multiCondition.bit.qOtherMinBatOffCmos=0;
                multiCondition.bit.qOtherIsMinBat = 1; /*有更低的包在并包*/
            }
            if(OtherBmsData[i].packVol-crv>MyBmsData.packVol-mycrv+Q_VOL_OFFER)
            {/*判断更高包，大于800*/
                if(OtherBmsData[i].MTBmsStatus.bits.dis)/*有更高的包处于放电允许则置位*/
                    multiCondition.bit.qOtherMaxBatEndsg=1;
                if(OtherBmsData[i].MTBmsStatus.bits.dmosStatus)/*有更高的包放电mos开，则清零*/
                    multiCondition.bit.qOtherMaxBatOffDmos=0;
                multiCondition.bit.qOtherIsMaxBat = 1; /*有更高的包在并包*/
            }
            // 更新总线电流极值和总和
            if(OtherMaxCur<OtherBmsData[i].cur)
                OtherMaxCur = OtherBmsData[i].cur;
            if(OtherMinCur>OtherBmsData[i].cur)
                OtherMinCur = OtherBmsData[i].cur;
            multiPackNum++;/*统计并包数量*/ 
            OtherTotalCur += OtherBmsData[i].cur; //（注意本机电流未包含在内，仅其他包）
        }
        else 
        { 
        }    
    }
    
    if(multiPackNum) /*6、多包后的判断：1）单转多；2）最小最大包、退出的标志位 3）休眠电流判断*/
    {
        if(multiCondition.bit.maxBatChgPlugIn)// 本机没有充电器，其他也清0；
        {/*处于充电过温等待且最高包有充电器标志*/
            if(/*otherMaxPackVol+VOL_OFFER<MyBmsData.packVol-mycrv&&*/MyBmsData.MTBmsStatus.bits.chgPlugIn==0) 
                multiCondition.bit.maxBatChgPlugIn = 0;
        } 
        if(multiCondition.bit.singleBat)
        {
            if(MulBatStatus.Bits.AfeDsg==0)/*本地主放处于关闭状态，从单包转多包，需要关闭Cmos，预防被对充*/
            {    
                MtBmsAllow.bit.ChgMosAllow = 0;
            }
//                delayChgOn = 0;
        }
        multiCondition.bit.singleBat = 0;/*不是单包工作中*/
        MulsingleMode  = 0;/*不是单包工作中*/

        /*进入并包按300mv*/
        if(otherMinPackVol+VOL_OFFER < MyBmsData.packVol-mycrv)
            multiCondition.bit.isMinBat=0; /*不是最低电压包*/
        else 
            multiCondition.bit.isMinBat=1;
        if(otherMaxPackVol > MyBmsData.packVol-mycrv+VOL_OFFER)
            multiCondition.bit.isMaxBat=0; /*不是最高电压包*/
        else 
            multiCondition.bit.isMaxBat=1;
        /*退出的判断按800mv*/
        if(otherMinPackVol+Q_VOL_OFFER<MyBmsData.packVol-mycrv)
        {
            multiCondition.bit.qIsMinBat=0; /*不是最低电压包*/
            MulCommOpenChg = 1;
        }
        else 
        {
            multiCondition.bit.qIsMinBat=1;
            MulCommOpenChg = 0;
        }
        if(otherMaxPackVol>MyBmsData.packVol-mycrv+Q_VOL_OFFER)
            multiCondition.bit.qIsMaxBat=0; /*不是最高电压包*/ 
        else 
            multiCondition.bit.qIsMaxBat=1;  

           
//        my_valid_vol = MyBmsData.packVol - mycrv;
//        if (((otherMinPackVol < (my_valid_vol  + VOL_OFFER))&&(otherMinPackVol > my_valid_vol))
//            ||(otherMinPackVol >= 60000))
//        {
//            multiCondition.bit.isMinBat = 1U; /* 是最低电压包 */
//        }
//        else
//        {
//            multiCondition.bit.isMinBat = 0U;
//        }
//        if ((otherMaxPackVol > (my_valid_vol  - VOL_OFFER))&&(otherMaxPackVol < my_valid_vol))
//        {
//            multiCondition.bit.isMaxBat = 1U; /* 是最高电压包 */
//        }
//        else
//        {
//            multiCondition.bit.isMaxBat = 0U;
//        }
//        /* 退出的判断按 Q_VOL_OFFER (800mV) */
//        if (otherMinPackVol + Q_VOL_OFFER < my_valid_vol)
//        {
//            multiCondition.bit.qIsMinBat = 0U; /* 不是最低电压包 */
//        }
//        else
//        {
//            multiCondition.bit.qIsMinBat = 1U;
//        }
//        if (otherMaxPackVol > my_valid_vol + Q_VOL_OFFER)
//        {
//            multiCondition.bit.qIsMaxBat = 0U; /* 不是最高电压包 */
//        }
//        else
//        {
//            multiCondition.bit.qIsMaxBat = 1U;
//        }
        MulToSigalDelay = MTOS_DELAY_CDON;
        
        /*识别出当前是否是高压包，且统计有多少个，用于休眠时判断如何补偿soc及进入休眠的电流条件*/
        MaxNum = 0;
        for(i=0;i<MAX_MT_NUM;i++)
        {
            if(MtBmsDataDelay[i])// 这里使用，递增并包数；
            {
                if(OtherBmsData[i].packVol+VOL_OFFER>otherMaxPackVol) 
                {
                    MaxNum ++;
                }
            }
        }
        if(multiCondition.bit.isMaxBat)
        {
            Maxmark = 0x5A; 
            MaxNum ++; // 本机计入，MaxNum++
        }
        else 
        {
            Maxmark = 0xa5;
        }
        TotalNum = multiPackNum+1;
        if(TotalNum>3&&TotalNum>=MaxNum*2)
            Dis_Sleep_Cur_V = DIS_SLEEP_CUR_MAX;
        else
            Dis_Sleep_Cur_V = DIS_SLEEP_CUR_MIN;
    }
    else 
    {
        multiCondition.bit.singleBat = 1;
        MulsingleMode  = 1;/*单包工作中*/
        Maxmark = 0;
        MaxNum = 0;
        TotalNum = 1;     
        Dis_Sleep_Cur_V = DIS_SLEEP_CUR_MIN;
         MulCommOpenChg = 0;
    }
        
}
#endif 

/****步骤 4：电流状态更新**************************************************************************************/  
#if 1
void UpdateOtherCurState(void)
{ 
    static u8 isDisOn,isChgOn;
    if(OtherMinCur<-DIS_UNLOAD_CUR/5||isDisOn) 
    {
        multiCondition.bit.otherIsDsging = 1;
        isDisOn = 1;
    }
    if(OtherMinCur>-Dis_Sleep_Cur_V/10)
    {
        isDisOn = 0;
        multiCondition.bit.otherIsDsging = 0;
    }
    if(ChgCurAvg > CHG_OUT_CUR||isChgOn)
    {   /*有充电电流*/
        multiCondition.bit.isChgCur = 1;
        isChgOn = 1;
    }
    if(ChgCurAvg < CHG_SLEEP_CUR)
    {
        multiCondition.bit.isChgCur = 0;
        isChgOn = 0;
    }
}   
#endif 
/****步骤 5：主要 MOS 控制逻辑（延迟计数器 + 条件判断）************************************************************************/ 
#if 1
void MainMosCtrlLogic(void)
{ 
  static u8 delayDison,delayDisOff,delayHaveLV_ToDison,delayChgOn,delayChgOff,delayHaveHV_ToChgOn;
    static u8 dmosOffToOnDelay;  /*dmos关闭后再开延迟加长*/
     uint8_t mosAllowRet = 0U;

    ZnyTest3 = dmosOffToOnDelay;
     if(MulBatStatus.Bits.KeyOn==0||MulBatStatus.Bits.DetIn==0|| MulBatStatus.Bits.Active==0)
     {
        MultiOkDelay=0;delayDison=0;delayDisOff=0;delayHaveLV_ToDison=0;delayChgOn=0;delayChgOff=0;delayHaveHV_ToChgOn=0;
     }
     if(MT_OkMark>=0x5a)
     { /*需要播报成功才进行mos控制判断*/
            if(MultiOkDelay++>=MUL_TI_CONTROL_DELAY)
            {
                MultiOkDelay = MUL_TI_CONTROL_DELAY;
// 5.1 规则 1：存在更低包且满足快速开 DMOS 条件
                mosAllowRet = 0U;
                if (multiCondition.bit.otherIsMinBat == 1U)
                {
                    /* 子条件 A：其他更低包没开Cmos且(更低包不允许充电或高压包无充电器) */
                    if ((multiCondition.bit.otherMinBatOffCmos != 0U) &&
                        ((multiCondition.bit.otherMinBatEnChg == 0U) ||(multiCondition.bit.maxBatChgPlugIn == 0U)))
                    {
                        mosAllowRet += 1U;
                    }
                    /* 子条件 B：其他更低包开了Cmos 且 本地>1A充电电流*/
                    if ((multiCondition.bit.otherMinBatOffCmos == 0U) && (mulBatData.cur > 1000))
                    {
                        mosAllowRet += 2U;
                    }
                }
                if (mosAllowRet != 0U)
                {   
                    delayDison = 0;
                    if(((OtherTotalCur < -100) || (BatOpaCurGet() > 1000)) 
                        && multiCondition.bit.otherMinBatOffCmos)
                    {/*外部有>1a放电或本地出现>1a充电，且关cmos，则快速打开本地dmos*/
                        dmosOffToOnDelay = 0;
                        delayHaveLV_ToDison  = DIS_ON_DELAY1;
                    }
                    if(dmosOffToOnDelay)
                        dmosOffToOnDelay--;
                    else 
                    {
                        if(delayHaveLV_ToDison++ >= DIS_ON_DELAY1)
                        {
                            delayHaveLV_ToDison  = DIS_ON_DELAY1;
                            MtBmsAllow.bit.DisMosAllow = 1;   
                            LjhTest1 = mosAllowRet;
                        }
                    }
                }
                else delayHaveLV_ToDison = 0;

// 5.1 规则 2：压差小于0.3V（或单包）时延迟开 DMOS
                if(multiCondition.bit.singleBat || multiCondition.bit.isMinBat)
                    //  || multiCondition.bit.isMaxBat)
                { /* 识别到当前包为最低或最低0.3v以内，或单包，延迟判断开DMOS */
                    if(MulToSigalDelay && multiCondition.bit.singleBat)
                    {/*从双包转单包，需要做延迟再判断是否立即开MOS*/
                        MulToSigalDelay--;
                        delayDison  = 0;
                    }
                    if(dmosOffToOnDelay)
                    {
                        dmosOffToOnDelay--;
                        delayDison  = 0;
                    }
                    if(delayDison++ >= DIS_ON_DELAY)
                    {
                        delayDison  = DIS_ON_DELAY;
                        MtBmsAllow.bit.DisMosAllow = 1; // 单包开启之处；
                        ZnyTest2 = 2;
                        LjhTest4 = 1;
                    }
                    if(MtBmsAllow.bit.DisMosAllow == 0)
                    {/*单机模式下，MOS 异常导通或无放电允许却有端口电压，且无充电电流，不开dmos*/
                        if(multiCondition.bit.singleBat != 0)
						{
                            if((mulBatData.VolPack > DIS_UNDER_VOL_TOTAL) && (ChgCurAvg < CHG_OUT_CUR))
                            {
                                delayDison = 0;
                            }
						}
                    }					
                }
                else 
                {
                    delayDison = 0;
                }

// 5.2 控制充电 MOS 允许（ChgMosAllow）
                // 规则 3：存在更高包且满足快速开 CMOS 条件
                mosAllowRet = 0U;
                if (multiCondition.bit.otherIsMaxBat == 1U)
                {
                    /* 其他包最高且关断 DMOS，且满足放电不允许 或 系统电流超过睡眠阈值 或 充电器在 */
                    if ((multiCondition.bit.otherMaxBatOffDmos != 0U) &&
                        ((multiCondition.bit.otherMaxBatEnDsg == 0U) ||(OtherTotalCur > (CHG_SLEEP_CUR / 10)) || (multiCondition.bit.maxBatChgPlugIn != 0U)))
                    {
                        mosAllowRet += 1U;
                    }
                    /* 其他包最高且开启DMOS，且放电电流 > 1A */
                    if ((multiCondition.bit.otherMaxBatOffDmos == 0U) && (mulBatData.cur < -100))
                    {
                        mosAllowRet += 2U;
                    }
                }
                if (mosAllowRet != 0U)
                {
                    delayChgOn = 0; 
                    if(multiCondition.bit.otherMaxBatOffDmos && OtherTotalCur>100)
                    {/*插入双包充电，高压包关闭放电mos，充电电流>1a，快速开启本地cmos*/
                        // cmosOffToOnDelay  = 0;
                        delayHaveHV_ToChgOn = CHG_ON_DELAY1;
                    }
                    // if(cmosOffToOnDelay)
                    //     delayHaveHV_ToChgOn = 0; /*在识别到高压包要开放电下，需要一直清除该标志*/
                    if(delayHaveHV_ToChgOn++ >= CHG_ON_DELAY1)
                    {
                        delayHaveHV_ToChgOn = CHG_ON_DELAY1;
                        if(MtBmsAllow.bit.ChgMosAllow==0)
                            delayChgOff = 0;
                        MtBmsAllow.bit.ChgMosAllow=1; 
                        LjhTest2 = mosAllowRet;                        
                    }
                    if(OtherTotalCur > CHG_SMALL_CUR/10)
                        delayChgOff = 0; /*本地不是最高电压 外部有充电电流，则关CMOS延迟计数器清零*/
                    if(MulBatStatus.Bits.DisSC || MulBatStatus.Bits.DisOC) /*短路或过流会一直能进来这里随时开cmos，造成恢复时可能低压包提前开了，所以需要清零*/
                        delayHaveHV_ToChgOn = 0;
                }
                else delayHaveHV_ToChgOn = 0;
/*步骤 6：充电过温特殊处理（规则 10）*/
                // 不知道什么作用，暂时去掉；20260515
                // /*在充电mos不允许情况下判断是不是充电过温引起，外部有放电电流且当前为最大包则延时几秒周期允许，保证并包时不会太大压差*/
                // static u16 delayismaxenchgable;
                // if(MulBatStatus.Bits.ChgAble==0)
                // {
                //     if( (MulBatStatus.Bits.ChgMOT||MulBatStatus.Bits.ChgOT||(MulBatStatus.Bits.ChgOV||MulBatStatus.Bits.ChgFC)) && MulBatStatus.Bits.ChgPlugin==0)
                //     {
                //         if(OtherTotalCur<CHG_SLEEP_CUR/10&&multiCondition.bit.isMaxBat)
                //         {/*外部没有充电电流*/
                //             if(OtherTotalCur<-DIS_UNLOAD_CUR/10)
                //             {
                //                 if(delayismaxenchgable>500&&delayismaxenchgable<1500)
                //                     delayismaxenchgable = 1500;
                //             }
                //             if(delayismaxenchgable++>1500)
                //             {
                //                 MulBatStatus.Bits.ChgAble = 1;
                //                 ChgCurLock = 0;
                //             }
                //             if(delayismaxenchgable>1800)
                //                 delayismaxenchgable = 0;
                //         }
                //         else delayismaxenchgable = 0;
                //     }
                //     else delayismaxenchgable = 0;
                // } 

                if(multiCondition.bit.singleBat||
                    (multiCondition.bit.isMaxBat  &&  MulBatStatus.Bits.ChgAble))
                    // (multiCondition.bit.isMinBat  &&  MulBatStatus.Bits.ChgAble))
                {  /* 识别到当前包为最高电压且电压0.3v内，或单包，延迟开CMOS */
// 5.2 控制充电 MOS 允许（ChgMosAllow）
// 规则 4：当前是最高包（或单包）时延迟开 CMOS                  
                    if(multiCondition.bit.isMaxBat && MulBatStatus.Bits.ChgAble)
                    {/*当前最高包，且有放电电流，则快速开cmos*/
                        if(BatOpaCurGet()<-1000)
                        {
                            MulToSigalDelay=0;
                            delayChgOn = CHG_ON_DELAY;
                        }
                    }
                    if(MulToSigalDelay && multiCondition.bit.singleBat)
                    {/*从双包转单包，需要做延迟再判断是否立即开MOS*/
                        MulToSigalDelay--;
                        delayChgOn  = 0;
                    }
                    // if(cmosOffToOnDelay)/*识别到充电器移除，需延迟再开允许*/
                    //     delayChgOn = 0;
                    if(delayChgOn++ >= CHG_ON_DELAY)
                    {
                        delayChgOn = CHG_ON_DELAY;
                        if(MtBmsAllow.bit.ChgMosAllow==0)
                            delayChgOff = 0;
                        MtBmsAllow.bit.ChgMosAllow=1; 				
                    }
                }
                else 
                {
                    delayChgOn = 0;  
                }    
                    

// 5.3 关断放电 MOS（DisMosAllow = 0）                
                if(((multiCondition.bit.isMinBat==0) \
                    && (multiCondition.bit.isChgCur  || multiCondition.bit.maxBatChgPlugIn)\
                    && (multiCondition.bit.otherMinBatEnChg) \
                    && (multiCondition.bit.otherIsDsging==0) \
                    && (multiCondition.bit.otherMinBatOffCmos))\
                    ||(MulBatStatus.Bits.DsgAble==0))            
                { /* 1、本包不是最低电压包 + 有充电电流 或 最高包有充电器 + 存在更低包允许充电 + 总线无放电电流 + 所有更低包 CMOS 关闭。 
                     2、本地不允许放电*/
                    if(delayDisOff++>=DIS_OFF_DELAY)
                    {
                        delayDisOff  = DIS_OFF_DELAY;
                        if(MtBmsAllow.bit.DisMosAllow)
                        {
                            delayDison = 0;
                            delayHaveLV_ToDison = 0;
                        }
                        dmosOffToOnDelay = MTOS_DELAY_CDON;  /*关闭dmos则非最低包再开需要有延迟*/
                        MtBmsAllow.bit.DisMosAllow = 0;
                         LjhTest4 = 6;
                    }
                }
                else delayDisOff = 0;
 // 5.4 关断充电 MOS（ChgMosAllow = 0）  
                mosAllowRet = 0 ;   
                if((multiCondition.bit.isMaxBat==0) \
                    && (multiCondition.bit.otherMaxBatEnDsg == 1)\
                    && (multiCondition.bit.otherMaxBatOffDmos ==1)\
                    && (OtherTotalCur < CHG_SLEEP_CUR/10)\
                    && (ChgCurAvg < CHG_SLEEP_CUR))
                { /**1.本包不是最高包 + 存在更高包允许放电 + 所有更高包 DMOS 关闭 + 总线无充电电流 + 本地无充电电流。* */
                        mosAllowRet += 1; 
                }
                if((MulBatStatus.Bits.ChgAble==0) && (multiCondition.bit.singleBat == 0))
                {
                        mosAllowRet += 2; /**2.	不允许充电 且非单包模式* */
                }
                if((mulBatData.cur>5000) && (OtherTotalCur < CHG_OFF_OTHER_DIS_CUR) && (multiCondition.bit.singleBat==0))
                { /**3.	本地充电电流 > 5A 且总线放电电流大于5A，且非单包。* */
                        mosAllowRet += 4; 
                }
                if((multiCondition.bit.qIsMinBat)\
                    && (multiCondition.bit.qIsMaxBat==0)\
                    && (ChgCurAvg>CHG_SMALL_CUR)\
                    && ((OtherTotalCur+(s16)(ChgCurAvg/10))<CHG_SMALL_CUR/10))
                {/**4.	退出并包条件 本包是最低包但不是最高包 + 本地充电电流 > 小电流 + 总线总电流很小* */
                        mosAllowRet += 8; 
                }
                    if((multiCondition.bit.qOtherMaxBatEndsg == 1)\
                        &&(multiCondition.bit.qOtherMaxBatOffDmos == 0)\
                        &&(MulBatStatus.Bits.ChgAble == 1)\
                        &&(DisCurAvg < DIS_UNLOAD_CUR)\
                        &&(ChgCurAvg < CHG_SLEEP_CUR))
                { /**5.	退出并包条件下，存在更高包在放电且其 DMOS 已开 + 本地允许充电 + 本地无放电电流 +无充电电流* */ 
                        mosAllowRet += 16; 
                }
                if(mosAllowRet > 0)
                {
                    if(delayChgOff++>=CHG_OFF_DELAY)
                    {
//                        if(mulBatData.cur<-5000)
//                        {/*识别到当前放电电流>5a，暂时不关充电mos*/
//                            delayChgOff -= CHG_OFF_DELAY/3;
//                        }
//                        else
                        {
                            delayChgOff = CHG_OFF_DELAY;
                            if(MtBmsAllow.bit.ChgMosAllow)
                            {
                                delayChgOn = 0;
                                delayHaveHV_ToChgOn = 0;
                            }
                            MtBmsAllow.bit.ChgMosAllow=0; 
                             LjhTest3 = mosAllowRet;
                        }
                    }
                }
                else delayChgOff = 0;
                
 // 5.5 异常恢复延迟               
            //     /*有充电器接入和移除，清除CMOS允许，且再开cmos需延迟*/ // 去掉，因为充电器检测本身需要延时；
            //    static u8 Chgplugmark;
            //    if(MulBatStatus.Bits.ChgPlugin)
            //    {
            //        Chgplugmark = 0x5a;
            //    }
            //    else if(Chgplugmark)
            //    {
            //        cmosOffToOnDelay=250;
            //        Chgplugmark = 0;
            //        MtBmsAllow.bit.ChgMosAllow = 0;
            //    }
            //    if(cmosOffToOnDelay)
            //    {
            //        cmosOffToOnDelay --; 
            //    } 
            }
     }
    else 
    {    
        MultiOkDelay = 0;
    }
}
#endif

/****步骤 8：det移除 / 通讯异常处理****************************************************************************************/  
#if 1

void NotFitMultConditionHandle(void)  
{
     static u8 lowPackVolDelay; 
    
     LjhTest4 = 2;
	 OtherMaxCur = 0;
        OtherMinCur = 0;
        OtherTotalCur = 0;
        MtBmsAllow.bit.DisMosAllow=0;
        MtBmsAllow.bit.ChgMosAllow=0;
        MultiOkDelay = 0;
        OtherDisOn = 0;

        if(MulBatStatus.Bits.CanErr
            && MulBatStatus.Bits.DetIn
            && MulBatStatus.Bits.Active
            && (Delay_check_pack_no_vol_power_on < 200))
        {/*1、上电2s内通讯不上，且端口电压低则主动开放电MOS 1s*/
            Delay_check_pack_no_vol_power_on++;
            if (mulBatData.VolPack < CELL_NUM * BAT_MIN_VALUE)   // 端口电压低于总欠压阈值
            {
                lowPackVolDelay++;
                if (Delay_check_pack_no_vol_power_on < 60 && lowPackVolDelay > 40)
                {
                    MtBmsAllow.bit.DisMosAllow = 1;          // 允许放电 MOS 开启
                    Delay_check_pack_no_vol_power_on = 300;  // 跳到第二阶段
                     LjhTest4 = 3;
                }
            }
            else lowPackVolDelay = 0;
        } 
        if (PowerOnDelay++ > 250)  
        {/*2、上电2.5s后禁止主动探测总线*/
            Delay_check_pack_no_vol_power_on = 500;
        }
        if (Delay_check_pack_no_vol_power_on >= 300 && Delay_check_pack_no_vol_power_on <= 400)
        {
            Delay_check_pack_no_vol_power_on++; 
            MtBmsAllow.bit.DisMosAllow = 1;          // 持续允许放电 MOS
             LjhTest4 = 5;
            if (MulBatStatus.Bits.CanErr == 0)       // 如果通讯恢复
                Delay_check_pack_no_vol_power_on = 500;
        }
}

#endif

/****步骤 9：按键断开与复位***************************************************************/    
#if 1
void NO_Det_ValueInit(void)
{
    static u8 keyoffmark;
    if(MulBatStatus.Bits.KeyOn==0||MulBatStatus.Bits.DetIn==0|| MulBatStatus.Bits.Active==0)
    { 
        MtBmsAllow.bit.DisMosAllow=0;
        MtBmsAllow.bit.ChgMosAllow=0;     
         LjhTest4 =4;
//        MultiOkDelay=0;delayDison=0;delayDisOff=0;delayHaveLV_ToDison=0;delayChgOn=0;delayChgOff=0;delayHaveHV_ToChgOn=0;
        keyoffmark = 0x5a;
    }
    else
    {   
        if(keyoffmark)
        {
            keyoffmark = 0;
            MyAddr = 0; 
            BroadcastMark=0; 
            NoMainTimer = 0;
            PowerOnDelay = 0;
            Delay_check_pack_no_vol_power_on = 0;
        }
    }
    
}
 /*充电器插入需要通知对方继续通讯,在MTCanCtrl中判断**/
void ChgPlugin_HoldComm(void)
{
    uint8_t outerCondition = 0U;
    if ((multiCondition.bit.otherBatChgWait != 0U) && (multiCondition.bit.maxBatChgPlugIn != 0U))
    {
        outerCondition += 1U;
    }
    uint8_t bCondition = 0U;
    if ((multiCondition.bit.otherMaxBatOV_andChgIn != 0U) ||
        (multiCondition.bit.isMaxBat != 0U) ||
        (multiCondition.bit.singleBat != 0U))
    {
        bCondition = 1U;
    }
    if ((bCondition != 0U) &&
        (MulBatStatus.Bits.ChgPlugin != 0U) &&
        (MyBmsData.MTBmsStatus.bits.chgErr == 15U))
    {
        outerCondition += 2U;
    }
    if (outerCondition != 0U)
    {
        if (MulBatStatus.Bits.CanErr == 0U)
        {
            NoMainTimer = 0U;
        }
    }
}
#endif
 /****步骤10 产测模式强制开 MOS***************************************************************/       
#if 1
 void TestModeEnable_Mos(void)
{ 
    /*主机通讯模式进行充放电MOS开关*/
    #define CAN_TEST_MOS_TIME 100   // 持续时间 100 × 10ms = 1 秒
    if (MulBatStatus.Bits.DetIn && MulBatStatus.Bits.Active)
        MtBmsAllow.bit.CanTestMark = 0;   // 正常并联状态时，清除强制开 MOS 标志
    if (MtBmsAllow.bit.CanTestMark)       
    {
        if (Delay_canTestmos++ > CAN_TEST_MOS_TIME)   
        {
            Delay_canTestmos = CAN_TEST_MOS_TIME;
            MtBmsAllow.bit.CanTestMark = 0;          
        }
        else
        {
            // 在 1 秒内，强制开启充放电 MOS 允许
            MtBmsAllow.bit.DisMosAllow = 1;
            MtBmsAllow.bit.ChgMosAllow = 1;
             LjhTest4 = 7;
        }
    }
}
#endif

  /****步骤11 外部 MOS 状态影响本地Mos***************************************************************/    
#if 1
void OtherMosStatusAffectMyMos(uint8_t dmosStatus)   
{
    OtherDmosOutput = 0;
    if(dmosStatus == 1)												// 有外部的包已经开启放电Mos 
    {
        if((MT_OkMark>=0x5a) && (multiCondition.bit.singleBat == 0))// 并包成功(非单包模式)
        {
            if(mulBatData.VolPack > DIS_UNDER_VOL_TOTAL)
            {
                OtherDmosOutput = 1;
            }
        }
    }
    
    OtherChgPlugin = 0;
    if((MT_OkMark>=0x5a) && (multiCondition.bit.singleBat == 0))	// 并包成功(非单包模式)
    {
        if(multiCondition.bit.maxBatChgPlugIn == 1)					
        {
            OtherChgPlugin = 1;										// 有外部的包也检测到了充电器 
        }
    }
    
}
#endif


/****步骤7 辅助函数调用****************************************************************************************************/      
#if 1
/*自动恢复的场景，如果canerr，且端口电压很低，放电异常或故障恢复，需要重新尝试连接*/
void CanErrReCheck(void) 
{  
    static u8 rewaitMark;
    if(MulBatStatus.Bits.CanErr && MulBatStatus.Bits.DetIn && MulBatStatus.Bits.Active)
    {     
        if(mulBatData.VolPack < CELL_NUM*BAT_MIN_VALUE)
        {
            if(rewaitMark==0x5A)
            {
                rewaitMark = 0;
                MyAddr = 0; 
                BroadcastMark=0; 
                NoMainTimer = 0;
                PowerOnDelay = 0;
                Delay_check_pack_no_vol_power_on = 0;
            }
            /*有放电异常或故障，恢复则允许重新尝试连接can*/
            if(MulBatStatus.Bytes.DisProt || MulBatStatus.Bytes.HardFault)
                rewaitMark = 0xa5;
            if(rewaitMark==0xa5)
            { 
                if(MulBatStatus.Bytes.DisProt==0 && MulBatStatus.Bytes.HardFault==0)
                    rewaitMark = 0x5A;
            }
        }
    }
//    if(BatStatus.Bits.CanErr&&BatStatus.Bits.Active==0)
//		{ 
//         PowerOnDelay = 0;
//         Delay_check_pack_no_vol_power_on = 0;
//		}
}
#endif

 // 步骤 六：异常状态处理（过流、短路、充电器插入、通讯处理）
 #if 1
 void ExceptionStateJudge()
{
       static u8 chgOutMark;
        static u16 noMainComDelay =NOMAINCOM_DELAY;  
    static u16 loadchangedelay;

 /*判断是否主板不在通讯，且无充放电电流，且未广播延时10s，置位无主板通讯标志*/
    NoMainTimer ++;
    if(DisCurAvg > Dis_Sleep_Cur_V||ChgCurAvg >CHG_SLEEP_CUR
        ||OtherMaxCur>CHG_SLEEP_CUR/10||OtherMinCur<-Dis_Sleep_Cur_V/10   /*并包的其他包电流*/
        ||((MulBatStatus.Bits.DisOC||MulBatStatus.Bits.DisSC||MulBatStatus.Bits.ChgOC)&&MulBatStatus.Bits.DisOCL==0) /*有过流短路，需要维持通讯*/
        ||(GetDetId() > 0))  /*有效ID信号，维持通讯*/
    { 
        NoMainTimer = 0; 
        if(DisCurAvg <= Dis_Sleep_Cur_V&&ChgCurAvg <=CHG_SLEEP_CUR&& \
            ((MulBatStatus.Bits.DisOC||MulBatStatus.Bits.DisSC||MulBatStatus.Bits.ChgOC)&&MulBatStatus.Bits.DisOCL==0))
            MultiComWaitMark = 0x5a;  /*置位表示本地无电流但有过流短路等待恢复，同时通过内阻改为1通知外部继续维持通讯*/
        else 
            MultiComWaitMark = 0;
    }
    else 
        MultiComWaitMark = 0;

    /*充电器重新插入需要播报0.5s的数字1通知其他包继续通讯*/
    if(MulBatStatus.Bits.ChgPlugin==0)
    {
        chgOutMark = 50;
    }
    else
    {
        if(chgOutMark)
        {
            chgOutMark --; 
            NoMainTimer = 0; 
            MultiComWaitMark = 0x5a;/*用于通知其他包刚有充电器插入*/
        }
    } 
    
    // 步骤 1：主板失联检测与动态掉线超时管理
    if(ChgCurAvg > 1000|| DisCurAvg >1000||OtherTotalCur>200||OtherTotalCur<-200)   
    {     
        if(loadchangedelay++>1000) /*持续负载或充电电流>1a/10s则退出并包延迟从10s变为120s*/
            noMainComDelay = NOMAINCOM_LOADDELAY;
    }
    else loadchangedelay = 0;
    if(noMainComDelay < NOMAINCOM_DELAY)
        noMainComDelay = NOMAINCOM_DELAY;
    if(NoMainTimer<noMainComDelay)
    {/*有主板通讯或有电流，或充电过温，或过流短路，不能休眠倒计时，有按键或充电器插入或广播，清零一次*/
        ComOverSleepTimer = 0;
        NoMainComMark = 0;  
    }
    else 
    {
        NoMainTimer = noMainComDelay;
        if(NoMainComMark<0x5a)
            NoMainComMark = 0x5a; // 这是NoMainTimer的目的地；决定主板是否掉线。
    }

}
 #endif
 
 u8 ReadMtWorkState(void)
{
	if((MT_OkMark>=0x5a) && (multiCondition.bit.singleBat == 0))	// 并包成功(非单包模式)
	{
		return 1;
	}
	return 0;
}

u8 ReadMtOutputState(void)
{
	return OtherDmosOutput;
}

u8 ReadMtChgPluginState(void)
{
	return OtherChgPlugin;
}
void MultiCanHold(void)
{
    NoMainTimer = 0;
}

u8 MultiCanAddr(void)  
{
    return (MyAddr);
}

#if 1
#ifdef ADCOMPUTERIR 
void SyncVIManage(void)
{ 
    #if 1
    static uint16_t mcuVoltage[5];
    static int32_t mcuCurrent[5];
    static u8 adcount;
    static u8 ircount; 
    u8 i;
    u16 resistance,checkresis;
	if(mulBatData.Valid == 0)
	{
		return;
	}     
    if(mulBatData.VolMin<IRCOMPUTERVMIN||mulBatData.VolMax>IRCOMPUTERVMAX)
    {
        adcount = 0;
        return;
    }
	mcuCurrent[adcount] = ADRead(ADC_CCR_AD)*OPA_CUR_GAIN;
	mcuVoltage[adcount] = ADRead(ADC_BAT_VOL)*BAT_VOL_GAIN;
    adcount++;
    if(adcount==2)
    {
        if(mcuCurrent[1]<mcuCurrent[0]+ICHANGEMIN&&mcuCurrent[1]+ICHANGEMIN>mcuCurrent[0])
        { 
        }
        else
        {
            adcount = 1; 
            mcuCurrent[0] = mcuCurrent[1];
            mcuVoltage[0] = mcuVoltage[1];
        }
    }
    else if(adcount == 3)
    { 
        if(mcuCurrent[2]<mcuCurrent[1]+IRCOMPUTERIMIN&&mcuCurrent[2]+IRCOMPUTERIMIN>mcuCurrent[1])
        {
            mcuCurrent[0] = mcuCurrent[2];
            mcuVoltage[0] = mcuVoltage[2];
            adcount = 1; 
        } 
    }
    else if(adcount == 4)
    {
        if(mcuCurrent[3]<mcuCurrent[2]+ICHANGEMIN&&mcuCurrent[3]+ICHANGEMIN>mcuCurrent[2])
        { 
            resistance = ((u32)abs(mcuVoltage[1]- mcuVoltage[2]))*1000/abs(mcuCurrent[1]-mcuCurrent[2]);
            resistance/=2;
            if(resistance < INTERNAL_RES_MAX&&resistance > INTERNAL_RES_MIN)
            {
                if(ircount>=CELL_NUM)
                    ircount = 0; 
                checkresis = DataFlashPowerDownSave.BATIR[CELL_NUM-1]; 
                if(ircount!=0)
                    checkresis = DataFlashPowerDownSave.BATIR[ircount-1]; 
                if(checkresis>=resistance+IRCHANGE)
                    resistance= checkresis-IRCHANGE;
                else if(checkresis+IRCHANGE<=resistance)
                    resistance = checkresis+IRCHANGE;
                DataFlashPowerDownSave.BATIR[ircount] = resistance; 
                ircount ++;
                computeriRAVE = 0;
                for(i=0;i<CELL_NUM;i++)
                    computeriRAVE += DataFlashPowerDownSave.BATIR[i];
                computeriRAVE /= CELL_NUM;
            }
            mcuCurrent[0] = mcuCurrent[3];
            mcuVoltage[0] = mcuVoltage[3];
            adcount = 1;
        } 
    }
    else if(adcount == 5)
    {
        if(mcuCurrent[4]<mcuCurrent[3]+ICHANGEMIN&&mcuCurrent[4]+ICHANGEMIN>mcuCurrent[3])
        { 
            resistance = ((u32)abs(mcuVoltage[1]- mcuVoltage[3]))*1000/abs(mcuCurrent[1]-mcuCurrent[3]);
            resistance/=2;
            if(resistance < INTERNAL_RES_MAX&&resistance > INTERNAL_RES_MIN)
            {
                if(ircount>=CELL_NUM)
                    ircount = 0;
                checkresis = DataFlashPowerDownSave.BATIR[CELL_NUM-1]; 
                if(ircount!=0)
                    checkresis = DataFlashPowerDownSave.BATIR[ircount-1];  
                if(checkresis>=resistance+IRCHANGE)
                    resistance= checkresis-IRCHANGE;
                else if(checkresis+IRCHANGE<=resistance)
                    resistance = checkresis+IRCHANGE;
                DataFlashPowerDownSave.BATIR[ircount] = resistance; 
                ircount ++;
                computeriRAVE = 0;
                for(i=0;i<CELL_NUM;i++)
                    computeriRAVE += DataFlashPowerDownSave.BATIR[i];
                computeriRAVE /= CELL_NUM;
            }
        } 
        mcuCurrent[0] = mcuCurrent[4];
        mcuVoltage[0] = mcuVoltage[4];
        adcount = 1;
    }
    #else
    static uint16_t mcuVoltage[2];
    static int32_t mcuCurrent[2];
	static int32_t currLast = 0; 
	static uint16_t mcuVolt = 0;
	static int32_t mcuCurr = 0;
	static uint8_t voltIndex = 10;
	static uint8_t storeIndex = 5;
	static uint16_t voltBuffer[5];
	static uint16_t pointVoltage[2];
	static int32_t pointCurrent[2];
    static u8 ircount; 
	int32_t current ;
	uint32_t voltage;
	int32_t delta;
    u8 i;

	if(mulBatData.Valid == 0)
	{
		return;
	}
    if(currLast==0)
    {
        currLast = ADRead(ADC_CCR_AD)*OPA_CUR_GAIN;
    }
	current = ADRead(ADC_CCR_AD)*OPA_CUR_GAIN;
	voltage = ADRead(ADC_BAT_VOL)*BAT_VOL_GAIN;
	delta = current - currLast;

	voltIndex += 1;
	if(voltIndex >= 5)
	{
		voltIndex = 0;
	}
	voltBuffer[voltIndex] = voltage;
	if(voltIndex == storeIndex)
	{
		storeIndex = 5;
		mcuVoltage[0] = pointVoltage[0];
		mcuCurrent[0] = pointCurrent[0];
		mcuVoltage[1] = voltage;
		mcuCurrent[1] = pointCurrent[1];
        if(mulBatData.VolMin>IRCOMPUTERVMIN&&mulBatData.VolMax<IRCOMPUTERVMAX)
        {
            u16 resistance = ((u32)abs(mcuVoltage[1]- mcuVoltage[0]))*1000/abs(mcuCurrent[1]-mcuCurrent[0]);
            resistance/=2;
            if(resistance < INTERNAL_RES_MAX&&resistance > INTERNAL_RES_MIN)
            {
                if(ircount>=CELL_NUM)
                    ircount = 0;
                DataFlashPowerDownSave.BATIR[ircount] = resistance;
                ircount ++;
                computeriRAVE = 0;
                for(i=0;i<CELL_NUM;i++)
                    computeriRAVE += DataFlashPowerDownSave.BATIR[i];
                computeriRAVE /= CELL_NUM;
            }
        }
	}

	if(delta > IRCOMPUTERIMIN || delta < -IRCOMPUTERIMIN)
	{ 
		storeIndex = (voltIndex + 2) % 5;
		pointVoltage[0] = mcuVolt;
		pointCurrent[0] = mcuCurr;
		pointVoltage[1] = voltage;
		pointCurrent[1] = current;
	}
	else
	{ 
		mcuVolt = voltBuffer[(voltIndex + (5-2)) % 5];
		mcuCurr = current;
	}

	currLast = current;
    #endif
    
}
void  BatIRInit(void)
{
    u8 i;
    computeriRAVE = 0;
    for(i=0;i<CELL_NUM;i++)
    {
        if(DataFlashPowerDownSave.BATIR[i]> INTERNAL_RES_MAX||DataFlashPowerDownSave.BATIR[i]<INTERNAL_RES_MIN)
            DataFlashPowerDownSave.BATIR[i] = INTERNAL_RES;
        computeriRAVE += DataFlashPowerDownSave.BATIR[i];
    }
    computeriRAVE /= CELL_NUM;    
}
#endif



/*开充电mos没开放电mos，但充电电流>2A，持续10s则报错*/
/*开放电mos没开充电mos，但放电电流>2A，持续10s则报错*/
void CheckCDmosAndCur(void)
{
    static u16 noDsgDelay,noChgDelay;    
    if(MulBatStatus.Bits.AfeChg&&(MtBmsAllow.bit.DisMosAllow == 0||MulBatStatus.Bits.AfeDsg==0))
    {
        if(ChgCurAvg>2000)
        {
            noDsgDelay++;
            if(noDsgDelay> 1000)
            {
                MulBatStatus.Bits.CMosErr = 1;
            }
        }
        else
            noDsgDelay = 0;
        noChgDelay = 0;
    }
    else if(MulBatStatus.Bits.AfeDsg&&(MtBmsAllow.bit.ChgMosAllow == 0||MulBatStatus.Bits.AfeChg==0))
    {
        if(DisCurAvg>2000)
        {
            noChgDelay++;
            if(noChgDelay> 1000)
            {
                MulBatStatus.Bits.DMosErr = 1;
            }
        }
        else
            noChgDelay = 0;
        noDsgDelay = 0;
    }
    else
    {
        noDsgDelay = 0;
        noChgDelay = 0;
    }
}

#if 1  
/*增加比较器和电流判断用于并包放电或充电移除高压包或低压包的快速切换*/
void HwCompInit(void) 
{  
    /*比较器配置过滤和中断*/
    COMP_InitType COMP_Initial;    /*Initial comp*/
     NVIC_InitType NVIC_InitStructure;
    COMP_StructInit(&COMP_Initial);  

    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_COMP| RCC_APB1_PERIPH_COMP_FILT, ENABLE);
    COMP_SetRefScl(32, true,  3, false);		
    COMP_Initial.InpSel     = COMP2_CTRL_INPSEL_PA6;  
    COMP_Initial.InmSel     = COMP2_CTRL_INMSEL_VREF_VC2;    
    COMP_Initial.SampWindow = 20;  /*SampW>Thresh SampW<2*Thresh*/   
    COMP_Initial.Thresh     = 19;  
    COMP_Initial.Hyst     = COMP_CTRL_HYST_MID; 
    COMP_Initial.ClkPsc = 1919;   /*64M---1919->33k*/
    COMP_Initial.FilterEn = true;  
    COMP_Init(COMP2, &COMP_Initial); 

    // COMP_SetIntEn(COMP_INTEN_CMP2IEN);  
	EXTI_InitType EXTI_InitStructure;
	EXTI_ClrITPendBit(EXTI_LINE22);
	EXTI_InitStructure.EXTI_Line = EXTI_LINE22;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising; // EXTI_Trigger_Rising
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_InitPeripheral(&EXTI_InitStructure);   
    
    /* Configure and enable comp interrupt */
    NVIC_InitStructure.NVIC_IRQChannel                   = COMP_1_2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    NVIC_EnableIRQ(COMP_1_2_IRQn);  // 额外加一道保险：直接操作寄存器使能

    COMP_Enable(COMP2, ENABLE);
    Delay1ms(1);  /*和滤波窗口有关系,需>滤波窗口600us*/ 
      
    COMP->INTSTS=0;  
    EXTI_ClrITPendBit(EXTI_LINE22);

}
void CompVolSet(bool up1low0) /*up1low0 =1超上限判断 =0 进行超下限判断*/
{/*250mv压差100us过滤，在电子负载带2a接入会引起触发*/
    u32 ab = 0;
    ab = CalibGetCurBias();
    if(up1low0)
    {
        ab += 8*25*4096/3300;     //   电阻端8mV压差， 放电16A*0.5mR=8mV
        COMP->Cmp2.CTRL &= (~COMP_POL_MASK);
    }
    else
    { 
        ab -= 6*25*4096/3300;     //电阻端6mV压差， 充电12A*0.5mR=6mV
        COMP->Cmp2.CTRL |= COMP_POL_MASK;
    }
    //将当前 ADC 计数值除以 64，换算成 6位 DAC 计数值
    ab *=3300;
    ab /=4096;
    ab *=64;
    ab /= 3300;
    COMP_SetRefScl(ab, true,  3, false);		
    Delay10us(120);  /*和滤波窗口有关系,需>滤波窗口*/ 
    COMP->INTSTS=0;        
} 
void CompEn(bool en) /*比较器中断使能*/
{    
    if(en)
    {   
        COMP_SetIntEn(2);		// IT enable comp2 
    }
    else
    {
        COMP_SetIntEn(0);		// IT enable comp2   
    }
}
static u8 CompDisCase,CompChgCase;
void CompIntCallBack(void)
{    
    extern volatile uint8_t TimerAfeFlag;          // tick 10 ms
    if(CompDisCase)
    {
        CompDisCase ++; 
        if(CompDisCase==2)
        {
            MtBmsAllow.bit.QUICKChgMos = 1;  
            TimerAfeFlag = 1;  
            AfeSetMosfet(ON_CHG);
        }
    //    else if(CompDisCase==4)
    //    {
    //         MtBmsAllow.bit.QUICKChgMos = 0;  
    //         TimerAfeFlag = 1; 
    //        if(BatOpaCurGet() >1000)
    //        {
    //             AfeSetMosfet(OFF_CHG);
    //        }
    //    }
    }
    if(MulBatStatus.Bits.DisSC)
    { 
        MtBmsAllow.bit.QUICKChgMos=0; 
    }
    if(CompChgCase)
    {
        if(CompChgCase==2)
        {
            if(MulBatStatus.Bits.DisSC==0)
            MtBmsAllow.bit.QUICKDisMos = 1;            
            AfeSetMosfet(ON_DSG);		
        }
//        else if(CompChgCase == 4)
//        {
//            MtBmsAllow.bit.QUICKDisMos = 0;
//            AfeSetMosfet(OFF_DSG);
//        }
        CompChgCase ++;
    }
    CompEn(0);
}
/*在并包放电情况下，低压包只开放电mos，识别到大电流放电快速打开cmos，延时5s或识别到慢速开启清除快速标志
  在并包充电情况下，高压包只开充电mos，识别到大电流充电快速打开dmos，延时5s或识别到慢速开启清除快速标志*/
void HandleCompCur(UmultiCondition  *pmultiCondition)
{   
#if 1      
    static u8 delayReadyQuickCmos,delayClrQuickCmos;
    static u8 delayCurQuickCmos;
    static u16 delayTimeClrQuickCmos;
    extern int32_t Ac_BatOpaCurrent_i32;

    if(pmultiCondition->bit.singleBat==0&&pmultiCondition->bit.isMaxBat==0&&MulBatStatus.Bits.AfeDsg
        &&MulBatStatus.Bits.AfeChg==0&&CompDisCase==0)
    {/*放电下识别到并包且不是高压包,充电mos没开，则需要时刻准备快速切换*/
        if(OtherTotalCur<-1000)
            delayReadyQuickCmos+=5;
        if(delayReadyQuickCmos++>250)/*需要有足够长时间识别到处于多包状态，且本地没开充电mos*/
        {
            delayReadyQuickCmos = 250; 
            CompDisCase = 1; 
            
            CompChgCase = 0;
            MtBmsAllow.bit.QUICKDisMos = 0;
        }
    }
    else
    {  /* 判断充电电流 切断CMOS*/
        delayReadyQuickCmos=0; 
        if(pmultiCondition->bit.singleBat==0&&pmultiCondition->bit.isMaxBat==0&&MulBatStatus.Bits.AfeDsg
         &&MulBatStatus.Bits.AfeChg==1 && CompDisCase==0&&(MulBatStatus.Bits.ChgPlugin ==0))
         {
            if(Ac_BatOpaCurrent_i32 > 1500) //  if(BatOpaCurGet()>2000)
            {
                 AfeSetMosfet(OFF_CHG);
            }
         }
    }
    if(CompDisCase)
    {
        if((MtBmsAllow.bit.ChgMosAllow&&MulBatStatus.Bits.ChgAble)
            ||MulBatStatus.Bits.AfeDsg==0)   
        {/*触发了快开，则等待慢开启动或放电mos关闭了，则关闭快开，或 触发充电电流结束(中断处理) */ 
            if(delayClrQuickCmos++>200)
            {
                if(CompDisCase == 2) // 等待触发中断
                {
                    delayClrQuickCmos = 0;
                }
                else
                {
                    delayClrQuickCmos = 200;
                }
                if(MtBmsAllow.bit.QUICKChgMos)
                {
                    MtBmsAllow.bit.QUICKChgMos = 0;
                } 
                CompDisCase  = 0;
            }
        }
        else  delayClrQuickCmos = 0;   
        if(MtBmsAllow.bit.QUICKChgMos)
        {/*快开5s后延时退出快开*/
            if(delayTimeClrQuickCmos++>500)
            {
                MtBmsAllow.bit.QUICKChgMos = 0;
                CompDisCase  = 0;
            }
        }
        else
        {
            delayTimeClrQuickCmos = 0;
        }
    }
    else
    {
        delayTimeClrQuickCmos = 0;
        delayClrQuickCmos = 0;
    }
    if(CompDisCase == 2||CompDisCase == 4)
    {/*没触发比较器的，则进行电流判断的*/
        if(BatOpaCurGet()<-1000)
        {
            if(delayCurQuickCmos++>2)
            {
                delayCurQuickCmos = 100;
                MtBmsAllow.bit.QUICKChgMos = 1;
            }
        }
        else delayCurQuickCmos= 0;
        if(BatOpaCurGet()>1000&&MtBmsAllow.bit.QUICKChgMos)
        {
            MtBmsAllow.bit.QUICKChgMos = 0;
        }
    }
    switch(CompDisCase)
    {
        case 0:
            if(CompChgCase==0)
            CompEn(0); 
            break;
        case 1:/*放电下开充电电流触发*/
            CompEn(0); 
            CompVolSet(1);
            CompEn(1);
            CompDisCase ++;
            break;
        case 2:
            break;
        case 3:  /*触发成功，立即开启cmos，设置有充电电流则快关cmos*/
            MtBmsAllow.bit.QUICKChgMos=1;  
        //     CompEn(0);  
        //     CompVolSet(0);
        //     CompEn(1);
            CompDisCase ++;
            break;
        case 4: 
            MtBmsAllow.bit.QUICKChgMos=1; 
            break;
        case 5: /*触发了充电电流，立即取消允许cmos*/
            CompEn(0); 
            MtBmsAllow.bit.QUICKChgMos=0; 
            CompDisCase  = 0;
            break;
        default:
            CompEn(0); 
            MtBmsAllow.bit.QUICKChgMos=0; 
            CompDisCase  = 0;
            break;
    }
    
    
    
    
    
#if 1    
    static u8 delayReadyQuickDmos,delayClrQuickDmos;
    static u8 delayCurQuickDmos;
    static u16 delayTimeClrQuickDmos;
    if(pmultiCondition->bit.singleBat==0&&pmultiCondition->bit.isMinBat==0&&MulBatStatus.Bits.AfeChg
        &&MulBatStatus.Bits.AfeDsg==0&&CompChgCase==0)
    {/*充电下 识别到 并包且不是最低包,放电mos没开，则需要时刻准备快速切换*/        
        if(OtherTotalCur>1000)
            delayReadyQuickCmos+=5;
        if(delayReadyQuickDmos++>250)/*需要有足够长时间识别到处于多包状态，且本地没开放电mos*/
        {
            delayReadyQuickDmos = 250; 
            CompChgCase = 1;
            CompDisCase = 0;
            MtBmsAllow.bit.QUICKChgMos = 0;
        }
    }
    else
    {  /*判断放电电流 切断DMOS*/
        delayReadyQuickDmos=0; 
        if(pmultiCondition->bit.singleBat==0&&pmultiCondition->bit.isMinBat==0&&MulBatStatus.Bits.AfeChg
            &&MulBatStatus.Bits.AfeDsg==1&&CompChgCase==0&&(MulBatStatus.Bits.ChgPlugin ==1))
         {
            if(BatOpaCurGet()< -1000)
            {
                 AfeSetMosfet(OFF_DSG);
            }
         }
    }
    if(CompChgCase)
    {
        if((MtBmsAllow.bit.DisMosAllow&&MulBatStatus.Bits.DsgAble)
            ||MulBatStatus.Bits.AfeChg==0)   
        {/*触发了快开，则等待慢开启动或充电mos关闭,则关闭快开，或 触发放电电流结束(中断处理) */
            if(delayClrQuickDmos++>100)
            {
                if(CompChgCase == 2) // 等待触发中断
                {
                    delayClrQuickDmos = 0;
                }
                else
                {
                    delayClrQuickDmos = 100;
                }
                if(MtBmsAllow.bit.QUICKDisMos)
                {
                    MtBmsAllow.bit.QUICKDisMos = 0;
                } 
                CompChgCase  = 0;
            }
        }
        else  delayClrQuickDmos = 0; 
        if(MtBmsAllow.bit.QUICKDisMos)
        {/*快开5s后延时退出快开*/
            if(delayTimeClrQuickDmos++>500)
            {
                MtBmsAllow.bit.QUICKDisMos = 0;
                CompChgCase  = 0;
            }
        }
        else
        {
            delayTimeClrQuickDmos = 0;
        }  
    }
    else
    {
        delayTimeClrQuickDmos = 0;
        delayClrQuickDmos = 0;
    }
    if(CompChgCase == 2||CompChgCase == 4)
    {/*没触发比较器的，则进行电流判断的*/
        if(BatOpaCurGet()>1000)
        {
            if(delayCurQuickDmos++>2)
            {
                delayCurQuickDmos = 100;
                MtBmsAllow.bit.QUICKDisMos = 1;
            }
        }
        else delayCurQuickDmos= 0;
        if(BatOpaCurGet()<-1000&&MtBmsAllow.bit.QUICKDisMos)
        {
            MtBmsAllow.bit.QUICKDisMos = 0;
        }
    }
    switch(CompChgCase)
    {
        case 0:
            if(CompDisCase==0)
            CompEn(0); 
            break;
        case 1:/*充电下开放电电流触发*/
            CompEn(0); 
            CompVolSet(0);
            CompEn(1);
            CompChgCase ++;
            break;
        case 2:
            break;
        case 3:  /*触发成功，立即开启dmos，设置有放电电流则快关dmos*/
            MtBmsAllow.bit.QUICKDisMos=1; 
            // CompEn(0);   
            // CompVolSet(1);
            // CompEn(1);
            CompChgCase ++;
            break;
        case 4: 
            MtBmsAllow.bit.QUICKDisMos=1; 
            break;
        case 5: /*触发了放电电流，立即取消允许dmos*/
            CompEn(0); 
            MtBmsAllow.bit.QUICKDisMos=0; 
            CompChgCase  = 0;
            break;
        default:
            CompEn(0); 
            MtBmsAllow.bit.QUICKDisMos=0; 
            CompChgCase  = 0;
            break;
    }
    
#endif
    if(MulBatStatus.Bits.DisSC)
    {
        MtBmsAllow.bit.QUICKDisMos=0; 
        MtBmsAllow.bit.QUICKChgMos=0; 
    }
#endif  
}
#endif



#if 0
/*增加针对单包且mos开启，休眠后再唤醒，置位一个标志SingleMosOnMark，当canerr置位不影响正常工作，直到id移除或单机标志解除或有电流*/
/*当前单包且休眠前dmos处于开启,则自主唤醒不识别canerr  SingleMosOnMark缓冲在Batstatusbakcheck[3];*/
u8 SingleAndMosOnCheck(void)
{
    if(MulBatStatus.Bits.AfeDsg&&multiCondition.bit.singleBat&&MulBatStatus.Bits.DetIn)
    {
        return 0x5a;
    }
    return 0;
}
/*移除或有电流或非单包或放电mos关闭则清除该标志*/
void CheckSingleMosOnMarkToClr(void)
{
    static u8 delayClr;
    if(MulBatStatus.Bits.DetIn==0
        ||DisCurAvg>DIS_UNLOAD_CUR
        ||ChgCurAvg>CHG_OUT_CUR
        ||multiCondition.bit.singleBat==0
        ||MulBatStatus.Bits.AfeDsg==0)
    {
        if(delayClr++>150)
            SingleMosOnMark = 0;
    }
    else delayClr=0;
}


void SetSingleMosOnState(void)
{
		SingleMosOnMark=0x5a;
}
#endif

#endif


#if 1
/*识别到mos变化，立即更新mos状态，并主动发送出去，加速对方响应*/
void FetChangeFlushStatus(u8 fet)
{
    CanTxMessage TxMsg;
    static u8 fetBack;
    u8 i;
    uint8_t rev_mos_status = 0U;
    if(fetBack!=fet)
    { 
        for(i=0;i<20;i++)
        {
            rev_mos_status = MosStatusFlush();
            MulBatStatus.Bits.AfeDsg =  (rev_mos_status& 0x10)>0?1:0;
            MulBatStatus.Bits.AfeChg =  (rev_mos_status& 0x20)>0?1:0;
            if((fet&3)==3 && MulBatStatus.Bits.AfeChg && MulBatStatus.Bits.AfeDsg)
                break;
            if((fet&3)==2 && MulBatStatus.Bits.AfeChg && MulBatStatus.Bits.AfeDsg==0)
                break;
            if((fet&3)==1 && MulBatStatus.Bits.AfeChg==0 && MulBatStatus.Bits.AfeDsg)
                break;
            if((fet&3)==0 && MulBatStatus.Bits.AfeChg==0 && MulBatStatus.Bits.AfeDsg==0)
                break;
            Delay10us(20);
        }
        fetBack = fet;
        MyBmsData.MTBmsStatus.bits.cmosStatus = MulBatStatus.Bits.AfeChg;
        MyBmsData.MTBmsStatus.bits.dmosStatus = MulBatStatus.Bits.AfeDsg;  
        if(MT_OkMark>=0x5a)
        {
            MTCanTxMessageInit(&TxMsg);  
            memcpy(TxMsg.Data,(u8*)&MyBmsData,8); 
            TxMsg.DLC = 8;
        	queue_push_front(AndTxQueue, &TxMsg); 
			//queue_push_back(AndTxQueue, &TxMsg);
        	queue_push_front(AndTxQueue, &TxMsg); 
        	//queue_push_back(AndTxQueue, &TxMsg);
        }
    }
}
#endif

#if 1
void MTCanCtrl(void)
{                    
    // 步骤 一：CAN 总线检查与通讯总开关判断
    CheckCanOffLine();
    if( NoMainComMark<0x5E  && false == BmsIsShutdown() )/*主板不通讯延时30s后该标志置位，则并包通讯停止*/
    {  
        // 步骤 二：地址分配阶段（广播模式）   
        //  步骤 三：正常通讯阶段（周期发送并包数据）
        MulCommStepControl();  
        // 步骤 四：分布式节点生命周期管理
        NodeLifeCycleManage();    
    }
    else /*NoMainComMark>=0x5E不主动发送*/
    { 
    }
    // 步骤 五：并包逻辑处理
    MtBmsControlJudge(); 
    // 步骤 六：异常状态处理（过流、短路、充电器插入、通讯离线处理）
    ExceptionStateJudge();   
}
#endif


