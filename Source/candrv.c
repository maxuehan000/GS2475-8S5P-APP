/******************************************************************************

                  版权所有 (C), 2001-2016, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : candrv.c
  版 本 号   : 初稿
  作    者   : William
  生成日期   : 2025年1月6日 
  最近修改   :
  功能描述   : can通讯底层C源文件
  函数列表   :
  修改历史   :
  1.日    期   : 2025年1月6日  
    作    者   : William
    修改内容   : 创建文件

******************************************************************************/


#include "board.h"
#include "multican.h"
#include "CanApp.h"
#include "kc61304h.h"
#include "DataFlash.h"
#include "candrv.h"

#if(MUL_BAG_ENABLE == 1)
//volatile uint32_t ChgCurAvg;

//void CanTimerCallBack(u8 ticks)
//{
//	static u8 Div10ms = 0;
//	
//	TimerCan1msFlag ++;

//	Div10ms += ticks;
//	if (Div10ms < 10)
//		return;
//	Div10ms -= 10; 
//    TimerCan10msFlag=1;
//}

void MulBag_dataTransfer(void)
{
    extern t_KC61304H_CHIP qcgChip;
//     MulBatStatus.Bytes.DisProt =  // BatStatus.Byte.B1Dis; // 已经赋值
//     MulBatStatus.Bytes.ChgProt =  // BatStatus.Byte.B0Chg; // 已经赋值
//     MulBatStatus.Bytes.HardFault = 0; //TODO: 需要赋值
//     MulBatStatus.Bytes.BmsState = 0;// 双包没用到
//     MulBatStatus.Bytes.InputState = 0;// 双包没用到
//     MulBatStatus.Bytes.FunSafety = 0;// 双包没用到
//     MulBatStatus.Bytes.ExtState = 0;// 双包没用到

   MulBatStatus.Bits.DisUV =  BatStatus.Bit.DisUnderVol;
   MulBatStatus.Bits.DisDUV = BatStatus.Bit.DisDeepUV;
   MulBatStatus.Bits.DisOC =  BatStatus.Bit.DisOverCur;
   MulBatStatus.Bits.DisOCL = BatStatus.Bit.DisOCLock;
   MulBatStatus.Bits.DisSC =  BatStatus.Bit.DisShort;
   MulBatStatus.Bits.DisOT =  BatStatus.Bit.DisOverNtc0;
   MulBatStatus.Bits.DisUL =  0;// 双包没用到
   MulBatStatus.Bits.DisMOT = BatStatus.Bit.MosOverNtc;
    
   MulBatStatus.Bits.ChgOV = BatStatus.Bit.ChgOverVol;
   MulBatStatus.Bits.ChgOC = BatStatus.Bit.ChgOverCur;
   MulBatStatus.Bits.ChgTO = 0;
   MulBatStatus.Bits.ChgER = 0;
   MulBatStatus.Bits.ChgOT = BatStatus.Bit.DisOverNtc;
   MulBatStatus.Bits.ChgMOT = BatStatus.Bit.MosOverNtc;
   MulBatStatus.Bits.ChgStop = 0;
   MulBatStatus.Bits.ChgFC = BatStatus.Bit.ChgFull;
   
   MulBatStatus.Bits.CellNtcErr =  BatStatus.Bit.NtcFail;
   MulBatStatus.Bits.MosNtcErr =  BatStatus.Bit.MosNtcFail;
   MulBatStatus.Bits.CMosErr = BatStatus.Bit.ChgMosErr;
   MulBatStatus.Bits.VddErr = 0;// 双包没用到
   MulBatStatus.Bits.BatErr =  0;// 双包没用到
   MulBatStatus.Bits.DMosErr = BatStatus.Bit.DisMosErr;
   MulBatStatus.Bits.FetExErr = 0;// 双包没用到
   MulBatStatus.Bits.Dis =  BatStatus.Bit.Dis;
   
   MulBatStatus.Bits.Chg = BatStatus.Bit.Chg;
//   MulBatStatus.Bits.DsgAble = 0; // 已经赋值
//   MulBatStatus.Bits.ChgAble = 0; // 已经赋值
   MulBatStatus.Bits.AfeDsg =  AfeDmos;///BatStatus.Bit.Dmos;
   MulBatStatus.Bits.AfeChg =  AfeCmos;///BatStatus.Bit.Cmos;
//   MulBatStatus.Bits.Dmos = 0;// 双包没用到
//   MulBatStatus.Bits.PDmos = 0;// 双包没用到
   MulBatStatus.Bits.PowerOff =  BatStatus.Bit.shutdown;
   
   MulBatStatus.Bits.ShutDown = BatStatus.Bit.shutdown;
//   MulBatStatus.Bits.Sleep = 0;// 双包没用到
//   MulBatStatus.Bits.ChgOV2 = 0;// 无此功能
    MulBatStatus.Bits.Cmos = BatStatus.Bit.Cmos;// 协议中发送对方
    MulBatStatus.Bits.Dmos = BatStatus.Bit.Dmos;// 协议中发送对方
    //   MulBatStatus.Bits.ChgCurWarn = 0;// 双包没用到
//   MulBatStatus.Bits.CanTO = 0;// 双包没用到
//   MulBatStatus.Bits.Rcv1 = 0;// 双包没用到
   MulBatStatus.Bits.KeyOn = 1; //BatStatus.Bit.KeyOn; 不判断按键 20260325
   
   MulBatStatus.Bits.DetIn =  BatStatus.Bit.DetIn; 
   MulBatStatus.Bits.ChgPlugin = BatStatus.Bit.ChgIN;
   MulBatStatus.Bits.Active = 1;// BatStatus.Bit.Active;
//   MulBatStatus.Bits.LoadOn = 0;// 双包没用到
//   MulBatStatus.Bits.LoadOff = 0;// 双包没用到
   MulBatStatus.Bits.DetIn_Test =  BatStatus.Bit.DetIn_Test;
   MulBatStatus.Bits.CanErr = MulBatStatus.Bits.CanErr;
   
//   MulBatStatus.Bits.FuseBlow = 0;// 双包没用到
//   MulBatStatus.Bits.Rcv2 =  0;// 双包没用到
//   MulBatStatus.Bits.ExFLFail =  0;// 双包没用到
//   MulBatStatus.Bits.Rcv3 =  0;// 双包没用到
//   MulBatStatus.Bits.Rcv4 =  0;// 双包没用到
//   MulBatStatus.Bits.CanAlone = 0;// 双包没用到

   mulBatData.VolStack = BmsData.StakVoltage;
   mulBatData.VolPack = BmsData.PackVoltage;
   mulBatData.cur = BmsData.Current;
   mulBatData.cadc = BmsData.Current;// TODO: 两个不一样，暂且认为一样
 #if (INSERT_ENABLE == 1)  
  extern uint8_t AcCanAPP_insertMode;
  extern MtBmsDataStr MyBmsDataInset;

  if(AcCanAPP_insertMode & 0x06) 
    {
     MulBatStatus.Bits.ChgPlugin = MyBmsDataInset.MTBmsStatus.byte[0] & 0x01;
//        MulBatStatus.Bits.Chg = (MyBmsDataInset.MTBmsStatus.byte[0] & 0x02)>0 ? 1:0;
//      MulBatStatus.Bits.AfeChg = (MyBmsDataInset.MTBmsStatus.byte[0] & 0x04)>0 ? 1:0;
      MulBatStatus.Bits.ChgOV = (MyBmsDataInset.MTBmsStatus.byte[0] & 0x08)>0 ? 1:0;

        
        MulBatStatus.Bits.DetIn = MyBmsDataInset.MTBmsStatus.byte[2] & 0x01;
//         MulBatStatus.Bits.Dis = (MyBmsDataInset.MTBmsStatus.byte[1] & 0x02)>0 ? 1:0;
//         MulBatStatus.Bits.AfeDsg = (MyBmsDataInset.MTBmsStatus.byte[1] & 0x04)>0 ? 1:0;
         MulBatStatus.Bits.DisUV = (MyBmsDataInset.MTBmsStatus.byte[1] & 0x08)>0 ? 1:0;
        
    }
 #endif
 
 


}
void CanCtrl(void)
{   extern volatile uint8_t TimerCan10msFlag;
    if(TimerCan10msFlag)
    {
        TimerCan10msFlag = 0;
 ///	Delaycannorece ++;
//        ChgCurAvg =  BmsData.ChargeCurrent;
//        DisCurAvg =  BmsData.DisChargeCurrent;
//        MulBag_dataTransfer();
       	 MTCanCtrl();
    }
}
#endif

