/******************************************************************************

                  版权所有 (C), 2001-2016, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : mutican.c
  版 本 号   : 初稿
  作    者   : William
  生成日期   : 2025年1月6日
  最近修改   :
  功能描述   : 多包并联.h文件
  函数列表   :
  修改历史   :
  1.日    期   : 2025年1月6日
    作    者   : William
    修改内容   : 创建文件

******************************************************************************/
#include "SystemDefs.h"
#include <string.h>

#ifndef __MULTICAN_H__
#define __MULTICAN_H__
#define MULTIPLE_PARALLEL /*打开则进行并包*/


#define SAME_ADDR_RESET                  /*打开则检测到有重复地址延迟重新广播*/ 
#define MAX_MT_NUM  		2			/*最大并包数量*/
#define BROAD_CAST_MAX_NUM  (MAX_MT_NUM*2) /*接收到的最大广播地址数量*/
#define MT_CAN_BASE_ID 		0x700		/*参见MTCAN_ID定义 0x1a0*/ 
#define MT_CAN_TEST_ID 		0X2a0		/*测试控制ID*/
#define UC_ID_ADDR    (u8 *)0x1ffff7c0ul  /*128位ucid所在的地址  STM32F4/F7/H7 */
#define UID_ADDR     (u8 *)0x1ffff7f0ul  /*96位uid所在的地址 */
#define BROAD_CAST_TIME         20        /*广播延迟时间 200ms*/
#define SET_ADDR_TIME           10        /*广播停止后延迟设置地址时间 100ms*/
#define MT_SEND_TIME            5         /*50ms周期进行并报信息播报*/ 
#define SAME_ADD_CHECK_RESET_DELAY ((500/10)/MT_SEND_TIME)  /*地址一致重启延迟*/
#define BROAD_FF_TIMES          5         /*广播ff同步次数*/
#define CRC_GROUP_NUM           4         /*4组唯一码用于地址排队*/
#define MT_BMS_DATA_DELAY        100       /*数据接收有效延时，1s*/


#if 1
// #define ADCOMPUTERIR        /*打开是AD采样来计算总内阻 */
#ifndef ADCOMPUTERIR
#define AFECOMPUTERIR /*打开是afe采样来计算单节内阻*/
#endif
#endif
#ifdef ADCOMPUTERIR
#define INTERNAL_RES 50 /*电池包总内阻 =*2毫欧  50表示100毫欧 */ // GS2410-8S1P交流内阻20mR
#define INTERNAL_RES_MAX 247
#define INTERNAL_RES_MIN 26
#define IRCHANGE 1
#endif
#ifdef AFECOMPUTERIR
#define INTERNAL_RES 100 /*电池包单内阻 =*0.2毫欧 100表示20毫欧  */ // GS2410-8S1P交流内阻20mR
#define INTERNAL_RES_MAX 190
#define INTERNAL_RES_MIN 20
#define IRCHANGE 1
#endif
#define ICHANGEMIN 200 /*计算前的电流变化<0.1A*/
#define IRCOMPUTERVMIN 3300
#define IRCOMPUTERVMAX 4050
#define IRCOMPUTERIMIN 1800
// 这里搬过来，逻辑可能不匹配，不影响并机

#define CHG_SMALL_CUR CHG_PLIN_CUR                   // 200
#define CHG_OUT_CUR (CHG_SMALL_CUR / 2)              /*充电移除电流*/
#define CHG_SLEEP_CUR (CHG_SMALL_CUR / 3)            /*充电退出通讯休眠电流*/
#define DIS_SLEEP_CUR_MIN (DIS_UNLOAD_CUR / 30 * 10) /*放电退出通讯休眠电流*/
#define DIS_SLEEP_CUR_MAX (DIS_UNLOAD_CUR / 15 * 10)
#define NOMAINCOM_DELAY (10000 / TIMEBASE_LOOP)      /*无主板通讯无电流10s停止并包通讯*/
#define NOMAINCOM_LOADDELAY (120000 / TIMEBASE_LOOP) /*无主板通讯无电流曾经大电流过则120s停止并包通讯*/


#define MUL_TI_CONTROL_DELAY 10  /*100ms后进行并包控制*/
#define VOL_OFFER          30  /*300mv偏差*/
#define Q_VOL_OFFER         80  /*退出并包的800mv偏差*/
#define DIS_ON_DELAY        20  /*放电MOS开延时*/
#define DIS_ON_DELAY1       50  /*总线有更低的包，更低的包cmos没开时的放电MOS开延时*/
#define CHG_ON_DELAY        50  /*充电MOS开延时*/
#define CHG_ON_DELAY1       150 /*总线有更高的包，更高的包dmos没开时的充电MOS开延时*/
#define MTOS_DELAY_CDON     200 /*双包转单包的充放电MOS开延时需加长*/
#define DIS_OFF_DELAY       150  /*放电MOS关延时*/
#define CHG_OFF_DELAY       150 /*充电MOS关延时保证电流识别，所以这个地方需要>1s延迟*/
#define CHG_OFF_OTHER_DIS_CUR -500 /*本地有充电电流但外部其他包是放电电流,达到一定值则关充电MOS，建议按最大允许充电电流设置，10mA*/ 

typedef struct
{
    u8 DisMosAllow : 1; /*根据并联状态进行放电mos开关允许*/
    u8 ChgMosAllow : 1; /*根据并联状态进行充电mos开关允许*/

    u8 QUICKDisMos : 1; /*根据并联状态进行快速放电mos开允许*/
    u8 QUICKChgMos : 1; /*根据并联状态进行快速充电mos开允许*/

    u8 CanTestMark : 1; /*can测试指令 =1 允许主动开mos，倒计时1s清零*/
} MtBmsAllowStr;
typedef union
{
    u8 byte;
    MtBmsAllowStr bit;
} MtBmsAllowUnion;
MainDef u16 computeriRAVE;
MainDef MtBmsAllowUnion MtBmsAllow;
//MainDef int32_t OpaCurrent;             /* 其他包当前电流（有符号） */

typedef struct
{
    u8 chgPlugIn : 1;  /*充电器在 */
    u8 chg : 1;        /*准备充电标志 */
    u8 cmosStatus : 1; /*充电mos状态 */
    u8 chgOv : 1;      /*过充 */
    u8 chgErr : 4;     /*充电异常 1-15充电类型异常*/

    u8 key : 1;        /*按键*/
    u8 dis : 1;        /*准备放电标志 */
    u8 dmosStatus : 1; /*放电mos状态 */
    u8 disUV : 1;      /*过放 */
    u8 disErr : 4;     /*放电异常 1-15放电类型异常 */

    u8 id : 1;     /*识别信号状态*/
    u8 powerDown : 1;     /*nc*/
    u8 nc02 : 1;     /*nc*/
    u8 nc03 : 1;     /*nc*/
    u8 bmsErr : 4; /*1-15bms故障类型 */
} MTbmsstatus;
typedef union
{
    u8 byte[3];
    MTbmsstatus bits;
} MTBmsStatusUnion;


typedef struct
{
    u8 singleBat:           1;  /*单包模式*/
    u8 isMinBat:            1;  /*=1当前是最低包或和最低包压差在0.3v内；=0不是最低的包*/
    u8 isMaxBat:            1;  /*=1当前最高电压包或和最高电压包电压差0.3v内；=0不是最高的包*/
    u8 isChgCur:            1;  /*处于充电中>CHGOUTCUR  ,小于CHGSLEEPCUR退出*/
    u8 otherMinBatOffCmos:  1;  /*其他更低电压包未开CMOS*/
    u8 otherMaxBatOffDmos:  1;  /*其他更高电压包没开dmos*/ 
    u8 otherMinBatEnChg:    1;  /*其他更低包允许充电中*/ 
    u8 otherMaxBatEnDsg:    1;  /*其他高压包允许放电中*/
    
    u8 otherIsDsging          :1;  /*其他包放电中>LOADCUR/2,小于DISSLEEPCUR退出*/
    u8 otherIsMaxBat       :1;  /*其他还有更高的包,0.3~0.8V */
    u8 otherIsMinBat       :1;  /*其他还有更低的包0.3~0.8V */
    u8 otherBatChgWait     :1;  /*外部有包处于充电等待*/
    u8 otherMaxBatOV_andChgIn:1; /*外部最高包过充且有充电器在(不一定比自己高)*/  
    u8 maxBatChgPlugIn        :1;  /*最高包有充电器标志*/
    u8                     :2;
    
    u8 qIsMinBat:           1;  /*q**是用于退出并包判断的标志*/
    u8 qIsMaxBat:           1;
    u8 qOtherMinBatOffCmos: 1; // no used
    u8 qOtherMaxBatOffDmos: 1;
    u8 qOtherMinBatEnChg:   1;  /*其他更低包允许充电中*/  // no used
    u8 qOtherMaxBatEndsg:   1;  /*其他高压包允许放电中*/
    u8 qOtherIsMaxBat:      1; // no used
    u8 qOtherIsMinBat:      1; // no used
    
    u8                     :8;
}strmultiCondition;
typedef union
{
    u32 condition;
    strmultiCondition bit;
}UmultiCondition; 
//static 
extern UmultiCondition  multiCondition;


typedef struct __attribute__((packed)) 
{
    MTBmsStatusUnion MTBmsStatus;
    u16 packVol; /*10mv*/
    s16 cur;     /*10ma*/
    u8 iR;       /*内阻毫欧*/
} MtBmsDataStr;
extern MtBmsDataStr OtherBmsData[MAX_MT_NUM];

extern uint8_t MulCommOpenChg;  /* 通信开充电判断，压差过大且自身低时，使用*/
extern uint8_t MulsingleMode;  /* 单包模式*/

u8 MTCanReceiveProcess(CanRxMessage RxMsg, CanTxMessage *TxMsg);
extern void MTCanCtrl(void);
extern u8 MultiCanAddr(void);
/*多包并联逻辑下需要调用如下代码，有mos控制变化，则需要尽快更新状态*/
extern void FetChangeFlushStatus(u8 fet);
extern void HwCompInit(void);

extern u8 ReadMtWorkState(void);
extern u8 ReadMtOutputState(void);
extern u8 ReadMtChgPluginState(void);
/*当前单包且休眠前dmos处于开启,则自主唤醒不识别canerr*/
extern u8 SingleAndMosOnCheck(void);
extern void SetSingleMosOnState(void);
extern void Delay10us(u32 uldelay);
void ChgMultClrSmall(void);/*多包并联情况下，检测到其他包处于充电中，需调用该函数清除小电流判断*/
void ChgPlugin_HoldComm(void);
void CanErrReCheck(void);
void CheckCDmosAndCur(void);
void HandleCompCur(UmultiCondition  *pmultiCondition);
void UpdateOtherCurState(void);
void CheckSingleMosOnMarkToClr(void);
void NodeLifeCycleManage(void);
void MulCommStepControl(void);
void ExceptionStateJudge(void);
void TestModeEnable_Mos(void);
void OtherMosStatusAffectMyMos(uint8_t dmosStatus);  
void MainMosCtrlLogic(void);
void MTCanTxMessageInit(CanTxMessage *TxMsg);
void CheckCanOffLine(void);
void  MtBmsControlJudge(void);
void NO_Det_ValueInit(void);
 void  LookUpValidBagNum(void);
 void NotFitMultConditionHandle(void) ;
 void MtBmsControlValueUpdate(void);
#endif
