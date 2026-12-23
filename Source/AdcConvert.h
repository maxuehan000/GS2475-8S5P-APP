/******************************************************************************

  Copyright (C), 2017-2018, Blueway Electronics Co., Ltd.

 ******************************************************************************
  File Name     : AdcConvert.h
  Version       : Initial Draft
  Author        : Robert Shi (63507)
  Created       : 2022/9/22
  Last Modified :
  Description   : AdcConvert.c header file
  Function List :
  History       :
  1.Date        : 2022/9/22
    Author      : Robert Shi (63507)
    Modification: Created file

******************************************************************************/


#ifndef __ADCCONVERT_H__
#define __ADCCONVERT_H__
#include "SystemDefs.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */
/*******************************************************************************/
typedef enum
{
   ADC_INDEX_V1_CELL_NTC = 0,
  ADC_INDEX_V2_CELL_NTC,
  ADC_INDEX_V3_CELL_NTC,
	ADC_INDEX_V1_MOS_NTC,  //放电mos(PA0)
	ADC_INDEX_V2_MOS_NTC,  //充电mos(PA1)
  ADC_INDEX_V3_MOS_NTC,    //预放mos(PA2)
	ADC_INDEX_OPA_CUR,
	ADC_INDEX_V5_ID_PWR,
	ADC_INDEX_V6_PACK,
	ADC_INDEX_NUM
} _ADC_INDEX_T;

#define OPA_CUR_GAIN				129/2	// =AD/4095*3300/25/0.5mO*1000	
extern volatile uint16_t AdcConvertedValue[ADC_INDEX_NUM];

extern void AdcConvertStart(void);
extern void AdcConvertStop(void);
extern void AdcGetConvertedValue(void);
extern void AdcInit(void);

extern uint16_t AdcGetPackTemperature(uint16_t adcValue);
extern  uint16_t AdcGetMosTemperature(uint16_t adcValue);
extern void AdcTemperatureGet(void);
extern void AdcGetPackVol(void);
extern void AdcGetOpaCur(void);
extern u8 AdcGetIdNum(void);

#if(MUL_BAG_ENABLE == 1)
extern uint16_t BatNtcTempMax;
extern uint16_t BatNtcTempMin;
#endif
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __ADCCONVERT_H__ */

