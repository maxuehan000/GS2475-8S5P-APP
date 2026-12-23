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

#ifndef __CALIB_H__
#define __CALIB_H__
#include "SystemDefs.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


#define CUR_K_DEFAULT  		10000
#define CUR_K_MAX   		12000
#define CUR_K_MIN   		8000

#define CUR_ZERO_MAX 		300
#define CUR_ZERO_DEFAULT  	0

#define CELL_VOL_K_MIN 		9000
#define CELL_VOL_K_MAX 		11000
#define CELL_VOL_K_DEFAULT 	11000

#define VOL_K_MIN			8000
#define VOL_K_MAX			12000
#define VOL_K_DEFAULT		10000

#ifdef OPA_COC_EN
/*----------------Charge Current----------------*/
#define CHG_CUR_ZERO_DEFAULT    1969               						// 充电零飘范围默认值 3300/52 *25 / 3300*4095
#define CHG_CUR_ZERO_MAX        (CHG_CUR_ZERO_DEFAULT+620)             // 充电零飘范围最大值 20mV*25 / 3300*4095 = 620
#define CHG_CUR_ZERO_MIN        (CHG_CUR_ZERO_DEFAULT-620)             // 充电零飘范围最小值
extern u16 OpaCurBias;
#endif

u16 CalibGetCurBias(void);
uint8_t CalibInit(volatile _CALIB_INFO_T *calibinfo);
extern void CalibZeroCurRun(s32 cur);           //在采样电流处调用，用于0电流求平均
extern uint8_t CalibZeroCurrent(_CALIB_INFO_T *calibinfo); 
extern void CalibInfoDefault(_CALIB_INFO_T *calibinfo);
extern uint8_t CalibTotalVol(u8 *uartbuf);         // 电芯总电压校准(B+/B-)
extern uint8_t CalibPackVol(u8 *uartbuf);          // PACK电压(P+/P-)校准



#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif
