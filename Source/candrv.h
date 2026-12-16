/******************************************************************************

                  版权所有 (C), 2001-2016, 惠州市蓝微电子有限公司

 ******************************************************************************
  文 件 名   : candrv.c
  版 本 号   : 初稿
  作    者   : William
  生成日期   : 2025年1月6日 
  最近修改   :
  功能描述   : can驱动.h文件
  函数列表   :
  修改历史   :
  1.日    期   : 2025年1月6日  
    作    者   : William
    修改内容   : 创建文件

******************************************************************************/


#ifndef __CAN_DRV_H
#define __CAN_DRV_H

#include "SystemDefs.h"

#if(MUL_BAG_ENABLE == 1)
#define IS_FACTORY_TEST_MODE()		(BmsIsFactoryTest())
#define ENTER_FACTORY_TEST_MODE()	{BmsSetFactoryTest(true)}
#define EXIT_FACTORY_TEST_MODE()	{BmsSetFactoryTest(false)}

extern void CanTimerCallBack(u8 ticks);  
extern void CanInit(void);
extern void CanCtrl(void);
extern void MulBag_dataTransfer(void);
#endif
#endif


