/******************************************************************************

                  版权所有 (C), 2001-2016, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : Charge.h
  版 本 号   : 初稿
  作    者   : HuangBingQuan
  生成日期   : 2017年1月6日 星期五
  最近修改   :
  功能描述   : 充电检测、执行H头文件
  函数列表   :
  修改历史   :
  1.日    期   : 2017年1月6日 星期五
    作    者   : HuangBingQuan
    修改内容   : 创建文件

******************************************************************************/

#ifndef __CHARGE__H__
#define __CHARGE__H__

#define CHG_MOS_IDLE		0
#define CHG_MOS_PRE			1
#define CHG_MOS_NOR			2

extern void ChgProtcetCheck(void);
extern void CFET_MOS_Ctrl(uint8_t onoff);
extern int16_t CaChg_MaxChgI_is; // 最大允许充电电流；
extern int16_t CaChg_MaxDsgI_is; // 最大允许放电电流；
#endif
